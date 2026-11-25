-- SPDX-License-Identifier: CERN-OHL-S-2.0
--
-- log2_lut - 64-segment piecewise-linear log2 compressor to uint8.
--
--   code = 255 + ((log2(m) - log2(ref)) * slope + 2**15) >> 16
--
-- with the slope held in Q16 exactly as host/ref_fixed.py log_compress_u8:
-- 410 for 0.235 dB/LSB and 205 for the 0.47 dB/LSB debug mode. The result is
-- clamped to 0..255. 0 dB is the reference peak, which is why code 255 is the
-- brightest pixel and the +255 offset is part of the contract, not a nicety.
--
-- Decomposed as exponent + mantissa so only a 6-bit LUT index is needed:
--
--   e     = position of the leading one of m          (0 .. 17)
--   f     = mantissa, normalised to [1, 2) in UQ0.12
--   seg   = f[11:6]                                    (6-bit segment)
--   base  = C_LOG2_LUT(seg)                            Q3.12 log2(1 + f)
--   frac  = f[5:0] * (C_LOG2_LUT(seg+1) - base) >> 6   linear interpolation
--   log2m = (e << 12) + base + frac                    UQ4.12
--
-- The LUT is the measured breakpoint table from host/ref_fixed.py
-- (log2_lut_q12), including the 4096 terminator that makes the interpolation
-- continuous across octaves. The front-end is bit-exact with the host's
-- log2_q12 over every 18-bit magnitude (262,143 values, checked in Python when
-- the sim was written and again through the RTL by sim/hilbert_log).
--
-- Reference port (two generics). cpcw_core instantiates the production values
-- C_REF_BITS => 18, C_REF_IS_RAW => true; the defaults are the legacy port
-- shape for older harnesses.
--
--   C_REF_BITS    port width. The CSR map carries 18 bits today
--                        (US_PEAK_ENV_BITS / US_PEAK_ENV_MASK 0x3FFFF).
--   C_REF_IS_RAW  false: ref_log2 is UQ4.12 of log2(peak). true: the port is
--                        the raw envelope peak in Q0 and this entity runs the
--                        log2 front-end on it, which is what ADR-0003 §6 and
--                        the driver specify: the driver copies FRAME_PEAK_ENV
--                        (an 18-bit envelope magnitude) into LOG_REF_PEAK, and
--                        the host model takes `peak`, not log2(peak).
--
-- An 18-bit raw peak needs C_REF_BITS >= 18 (a UQ4.12 reference does not fit
-- 16 bits above 2**16 either: log2(70,313) = 65,951). The CSR, cpcw_core and
-- cpcw_top were widened to 18 bits in Milestone B (journal 2026-11-24 §2);
-- sim/hilbert_log still instantiates the same 18-bit raw port and proves the
-- golden uint8 frame bit-exact.
--
-- Latency: 6 registers, LAG = 5 clocks (the first stage captures `valid_in`).
-- The reference is sampled with the magnitude and carried to stage 4, so a
-- per-frame CSR write can never race the stream. The scaler and the clamp are
-- separate stages because `diff -> *2895 -> +2048 -> >>12 -> clamp` was 9.41 ns
-- in one clock (the clk_100 critical path of the pre-RTL fit gate); the split
-- leaves ~2 ns and ~1 ns. The partial-product register exists because six adds
-- plus the log2m add in one 100 MHz clock measured 12.66 ns.
--
-- No DSP blocks: the 13 x 6 interpolation is six partial products and the
-- scale is five shift-adds (205 = 128 + 64 + 8 + 4 + 1).
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

library work;
use work.cpcw_pkg.all;

entity log2_lut is
    generic (
        C_REF_BITS   : positive := 16;   -- reference port width; cpcw_core uses 18
        C_REF_IS_RAW : boolean  := false -- true: raw Q0 peak, log2 computed here
    );
    port (
        clk       : in  std_logic;
        rst_n     : in  std_logic;

        mag       : in  unsigned(C_ENV_MAG_BITS-1 downto 0);
        valid_in  : in  std_logic;

        -- UQ4.12 of log2(peak) when C_REF_IS_RAW = false, raw Q0 peak when true.
        ref_log2  : in  unsigned(C_REF_BITS-1 downto 0);
        debug_x2  : in  std_logic;               -- '1' = 0.47 dB/LSB

        pixel     : out unsigned(C_PIXEL_BITS-1 downto 0);
        pix_valid : out std_logic
    );
end entity log2_lut;

architecture rtl of log2_lut is

    ---------------------------------------------------------------------------
    -- Leading-one detector and mantissa normaliser.
    ---------------------------------------------------------------------------
    function lead_one (v : unsigned) return natural is
    begin
        for i in v'high downto 0 loop
            if v(i) = '1' then
                return i;
            end if;
        end loop;
        return 0;
    end function lead_one;

    -- UQ4.12 log2 fits 18 octaves (log2(2**18) = 18.0 -> 73,728) in 17 bits;
    -- 20 bits also covers the widest UQ4.12 reference the port can present.
    constant C_LOG2_BITS : natural := 20;

    signal e_reg    : unsigned(4 downto 0) := (others => '0');
    signal f_reg    : unsigned(11 downto 0) := (others => '0');
    signal re_reg   : unsigned(4 downto 0) := (others => '0');
    signal rf_reg   : unsigned(11 downto 0) := (others => '0');
    -- One bit per stage: v(k) is high in the cycle stage k holds real data,
    -- i.e. valid_in delayed k+1 clocks.
    signal v        : std_logic_vector(0 to 5) := (others => '0');

    signal lut_lo   : unsigned(12 downto 0);
    signal lut_hi   : unsigned(12 downto 0);
    signal rlut_lo  : unsigned(12 downto 0);
    signal rlut_hi  : unsigned(12 downto 0);
    signal d_r      : unsigned(12 downto 0) := (others => '0');   -- lut_hi - lut_lo
    signal rd_r     : unsigned(12 downto 0) := (others => '0');   -- ref segment
    signal f_d      : unsigned(5 downto 0) := (others => '0');    -- delayed f[5:0]
    signal rf_d     : unsigned(5 downto 0) := (others => '0');
    signal base_r   : unsigned(C_LOG2_BITS-1 downto 0) := (others => '0');
    signal rbase_r  : unsigned(C_LOG2_BITS-1 downto 0) := (others => '0');
    signal log2m    : unsigned(C_LOG2_BITS-1 downto 0) := (others => '0');
    signal reflog2m : unsigned(C_LOG2_BITS-1 downto 0) := (others => '0');
    signal ref_q    : unsigned(C_LOG2_BITS-1 downto 0) := (others => '0');
    signal diff     : signed(C_LOG2_BITS downto 0) := (others => '0');
    signal scaled   : signed(35 downto 0) := (others => '0');
    signal code     : unsigned(C_PIXEL_BITS-1 downto 0) := (others => '0');

begin

    -- synthesis translate_off
    assert C_REF_BITS <= C_LOG2_BITS
        report "log2_lut: C_REF_BITS exceeds the internal UQ4.12 path"
        severity failure;
    -- synthesis translate_on

    ---------------------------------------------------------------------------
    -- Stage 1: normalise both the magnitude and (raw mode) the reference.
    ---------------------------------------------------------------------------
    process (clk)
        variable e     : natural;
        variable mnt   : unsigned(17 downto 0);
        variable er    : natural;
        variable mntr  : unsigned(17 downto 0);
    begin
        if rising_edge(clk) then
            if rst_n = '0' then
                e_reg  <= (others => '0');
                f_reg  <= (others => '0');
                re_reg <= (others => '0');
                rf_reg <= (others => '0');
                ref_q  <= (others => '0');
                v      <= (others => '0');
            else
                e := lead_one(mag);
                mnt := shift_left(resize(mag, 18), 17 - e);   -- [1,2) in Q0.17
                f_reg <= mnt(16 downto 5);                    -- Q0.12 mantissa
                e_reg <= to_unsigned(e, 5);

                if C_REF_IS_RAW then
                    er   := lead_one(ref_log2);
                    mntr := shift_left(resize(ref_log2, 18), 17 - er);
                    rf_reg <= mntr(16 downto 5);
                    re_reg <= to_unsigned(er, 5);
                    ref_q  <= (others => '0');
                else
                    rf_reg <= (others => '0');
                    re_reg <= (others => '0');
                    ref_q  <= resize(ref_log2, C_LOG2_BITS);
                end if;

                v(0)      <= valid_in;
                v(1 to 5) <= v(0 to 4);
            end if;
        end if;
    end process;

    ---------------------------------------------------------------------------
    -- Stage 2: LUT read, plus the two values that must ride to stage 3.
    --
    -- The 13 x 6 interpolation product is six partial products (f_reg has six
    -- significant bits), so the compressor costs zero DSP blocks. `multstyle`
    -- would be the one-line spelling, but the fitter ignored it; a literal
    -- shift-add cannot be inferred as a DSP block. Doing the ROM, the six adds
    -- and the log2m add in one clock measured 12.66 ns (WNS -2.84), and the
    -- adds were chained rather than treed, so the product gets its own stage
    -- with a balanced tree: one extra clock of latency, `v` one bit longer.
    ---------------------------------------------------------------------------
    lut_lo  <= C_LOG2_LUT(to_integer(f_reg(11 downto 6)));
    lut_hi  <= C_LOG2_LUT(to_integer(f_reg(11 downto 6)) + 1);
    rlut_lo <= C_LOG2_LUT(to_integer(rf_reg(11 downto 6)));
    rlut_hi <= C_LOG2_LUT(to_integer(rf_reg(11 downto 6)) + 1);

    process (clk)
    begin
        if rising_edge(clk) then
            if rst_n = '0' then
                d_r     <= (others => '0');
                rd_r    <= (others => '0');
                f_d     <= (others => '0');
                rf_d    <= (others => '0');
                base_r  <= (others => '0');
                rbase_r <= (others => '0');
            else
                d_r     <= lut_hi - lut_lo;
                f_d     <= f_reg(5 downto 0);
                base_r  <= shift_left(resize(e_reg, C_LOG2_BITS), 12) +  -- e << 12
                           resize(lut_lo, C_LOG2_BITS);
                rd_r    <= rlut_hi - rlut_lo;
                rf_d    <= rf_reg(5 downto 0);
                rbase_r <= shift_left(resize(re_reg, C_LOG2_BITS), 12) +
                           resize(rlut_lo, C_LOG2_BITS);
            end if;
        end if;
    end process;

    ---------------------------------------------------------------------------
    -- Stage 3: balanced 6-term partial-product tree, then the log2m add.
    --   frac = d_r * f_d, tree of depth 3: (p0+p1)+(p2+p3) + (p4+p5)
    -- The reference path is the same tree over rd_r/rf_d.
    ---------------------------------------------------------------------------
    process (clk)
        type t_pp is array (0 to 5) of unsigned(18 downto 0);
        type t_pp3 is array (0 to 2) of unsigned(18 downto 0);
        variable pp  : t_pp;
        variable rpp : t_pp;
        variable t1  : t_pp3;
        variable rt1 : t_pp3;
        variable s   : unsigned(18 downto 0);
        variable rs  : unsigned(18 downto 0);
    begin
        if rising_edge(clk) then
            if rst_n = '0' then
                log2m    <= (others => '0');
                reflog2m <= (others => '0');
            else
                for i in 0 to 5 loop
                    if f_d(i) = '1' then
                        pp(i) := shift_left(resize(d_r, 19), i);
                    else
                        pp(i) := (others => '0');
                    end if;
                    if rf_d(i) = '1' then
                        rpp(i) := shift_left(resize(rd_r, 19), i);
                    else
                        rpp(i) := (others => '0');
                    end if;
                end loop;
                t1(0) := pp(0) + pp(1);
                t1(1) := pp(2) + pp(3);
                t1(2) := pp(4) + pp(5);
                s     := t1(0) + t1(1);
                s     := s + t1(2);
                log2m <= base_r + resize(s(17 downto 6), C_LOG2_BITS);

                rt1(0) := rpp(0) + rpp(1);
                rt1(1) := rpp(2) + rpp(3);
                rt1(2) := rpp(4) + rpp(5);
                rs     := rt1(0) + rt1(1);
                rs     := rs + rt1(2);
                reflog2m <= rbase_r + resize(rs(17 downto 6), C_LOG2_BITS);
            end if;
        end if;
    end process;

    ---------------------------------------------------------------------------
    -- Stage 4: relative to the reference peak. One subtract, registered.
    ---------------------------------------------------------------------------
    process (clk)
    begin
        if rising_edge(clk) then
            if rst_n = '0' then
                diff <= (others => '0');
            elsif C_REF_IS_RAW then
                diff <= signed('0' & log2m) - signed('0' & reflog2m);
            else
                diff <= signed('0' & log2m) - signed('0' & ref_q);
            end if;
        end if;
    end process;

    ---------------------------------------------------------------------------
    -- Stage 5: scale.
    --
    -- 205 = 128 + 64 + 8 + 4 + 1, so the Q16 slope is five adders instead of a
    -- multiplier; 410 = 2 * 205 is one more shift. Bit-exact against the
    -- 5790/2895-era multiplier form and, unlike that form, against
    -- host/ref_fixed.py log_compress_u8.
    ---------------------------------------------------------------------------
    process (clk)
        variable e36  : signed(35 downto 0);
        variable m205 : signed(35 downto 0);
    begin
        if rising_edge(clk) then
            if rst_n = '0' then
                scaled <= (others => '0');
            else
                e36  := resize(diff, 36);
                m205 := shift_left(e36, 7) + shift_left(e36, 6) +
                        shift_left(e36, 3) + shift_left(e36, 2) + e36;   -- *205
                if debug_x2 = '0' then
                    m205 := shift_left(m205, 1);                            -- *410
                end if;
                scaled <= m205;
            end if;
        end if;
    end process;

    ---------------------------------------------------------------------------
    -- Stage 6: round (ties toward +infinity), add the 0 dB code and saturate.
    ---------------------------------------------------------------------------
    process (clk)
        variable s : signed(35 downto 0);
        variable t : signed(35 downto 0);
    begin
        if rising_edge(clk) then
            if rst_n = '0' then
                code <= (others => '0');
            else
                s := shift_right(scaled + 32768, 16);
                t := s + 255;
                if t < 0 then
                    code <= (others => '0');
                elsif t > 255 then
                    code <= to_unsigned(255, C_PIXEL_BITS);
                else
                    code <= unsigned(t(C_PIXEL_BITS-1 downto 0));
                end if;
            end if;
        end if;
    end process;

    pixel     <= code;
    pix_valid <= v(5);

end architecture rtl;

-- SPDX-License-Identifier: CERN-OHL-S-2.0
--
-- log2_lut - 64-segment piecewise-linear log2 compressor to uint8.
--
--   code = (log2(m) - log2(ref)) * dB_per_lsb_inverse
--
-- Decomposed as exponent + mantissa so only a 6-bit LUT index is needed:
--
--   e     = position of the leading one of m          (0 .. 17)
--   f     = mantissa, normalised to [1, 2) in Q0.12
--   seg   = f[11:6]                                    (6-bit segment)
--   base  = C_LOG2_LUT(seg)                            Q3.12 log2(1 + f)
--   frac  = f[5:0] * (C_LOG2_LUT(seg+1) - base) >> 6   linear interpolation
--   log2m = (e << 12) + base + frac                    Q3.12
--
-- The LUT is the measured breakpoint table from host/ref_fixed.py
-- (log2_lut_q12), including the 4096 terminator that makes the interpolation
-- continuous across octaves.
--
-- Then log2(m / ref) = log2m - log2ref, scaled by 1/0.235 dB/LSB in Q? by a
-- CSR-programmed multiplier-free shift, and saturated to 0..255. The 0.47
-- dB/LSB debug mode halves the scale (Plan 2.6).
--
-- Latency: 6 clocks (normalise, LUT read, partial-product sum + log2m, diff,
-- scale, round/clamp), zero DSP blocks. The scaler and the clamp are separate
-- stages because `diff -> *2895 -> +2048 -> >>12 -> clamp` was 9.41 ns in one
-- clock (the clk_100 critical path of the pre-RTL fit gate); the split leaves
-- ~2 ns and ~1 ns. The partial-product register exists because six adds plus
-- the log2m add in one 100 MHz clock measured 12.66 ns.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

library work;
use work.cpcw_pkg.all;

entity log2_lut is
    port (
        clk       : in  std_logic;
        rst_n     : in  std_logic;

        mag       : in  unsigned(C_ENV_MAG_BITS-1 downto 0);
        valid_in  : in  std_logic;

        ref_log2  : in  unsigned(15 downto 0);   -- LOG_REF_PEAK, Q3.12 of log2(m)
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

    signal e_reg    : unsigned(4 downto 0) := (others => '0');
    signal f_reg    : unsigned(11 downto 0) := (others => '0');
    -- One bit per stage: v(k) is high in the cycle stage k holds real data,
    -- i.e. valid_in delayed k+1 clocks.
    signal v        : std_logic_vector(0 to 5) := (others => '0');

    signal lut_lo   : unsigned(12 downto 0);
    signal lut_hi   : unsigned(12 downto 0);
    signal d_r      : unsigned(12 downto 0) := (others => '0');   -- lut_hi - lut_lo
    signal f_d      : unsigned(5 downto 0) := (others => '0');    -- delayed f[5:0]
    signal base_r   : unsigned(19 downto 0) := (others => '0');   -- (e<<12) + lut_lo
    signal log2m    : unsigned(19 downto 0) := (others => '0');
    signal diff     : signed(20 downto 0) := (others => '0');
    signal scaled   : signed(35 downto 0) := (others => '0');
    signal code     : unsigned(C_PIXEL_BITS-1 downto 0) := (others => '0');

begin

    ---------------------------------------------------------------------------
    -- Stage 1: normalise.
    ---------------------------------------------------------------------------
    process (clk)
        variable e     : natural;
        variable mnt   : unsigned(17 downto 0);
        variable shift : natural;
    begin
        if rising_edge(clk) then
            if rst_n = '0' then
                e_reg <= (others => '0');
                f_reg <= (others => '0');
                v     <= (others => '0');
            else
                e := lead_one(mag);
                mnt := shift_left(resize(mag, 18), 17 - e);   -- [1,2) in Q0.17
                f_reg <= mnt(16 downto 5);                    -- Q0.12 mantissa
                e_reg <= to_unsigned(e, 5);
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
    lut_lo <= C_LOG2_LUT(to_integer(f_reg(11 downto 6)));
    lut_hi <= C_LOG2_LUT(to_integer(f_reg(11 downto 6)) + 1);

    process (clk)
    begin
        if rising_edge(clk) then
            if rst_n = '0' then
                d_r    <= (others => '0');
                f_d    <= (others => '0');
                base_r <= (others => '0');
            else
                d_r    <= lut_hi - lut_lo;
                f_d    <= f_reg(5 downto 0);
                base_r <= shift_left(resize(e_reg, 20), 12) +     -- e << 12
                          resize(lut_lo, 20);
            end if;
        end if;
    end process;

    ---------------------------------------------------------------------------
    -- Stage 3: balanced 6-term partial-product tree, then the log2m add.
    --   frac = d_r * f_d, tree of depth 3: (p0+p1)+(p2+p3) + (p4+p5)
    ---------------------------------------------------------------------------
    process (clk)
        type t_pp is array (0 to 5) of unsigned(18 downto 0);
        type t_pp3 is array (0 to 2) of unsigned(18 downto 0);
        variable pp : t_pp;
        variable t1 : t_pp3;
        variable s  : unsigned(18 downto 0);
    begin
        if rising_edge(clk) then
            if rst_n = '0' then
                log2m <= (others => '0');
            else
                for i in 0 to 5 loop
                    if f_d(i) = '1' then
                        pp(i) := shift_left(resize(d_r, 19), i);
                    else
                        pp(i) := (others => '0');
                    end if;
                end loop;
                t1(0) := pp(0) + pp(1);
                t1(1) := pp(2) + pp(3);
                t1(2) := pp(4) + pp(5);
                s     := t1(0) + t1(1);
                s     := s + t1(2);
                log2m <= base_r + resize(s(17 downto 6), 20);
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
            else
                diff <= signed('0' & log2m) - signed('0' & ref_log2);
            end if;
        end if;
    end process;

    ---------------------------------------------------------------------------
    -- Stage 5: scale.
    --
    -- 0.235 dB/LSB -> 4.2553 LSB/dB; log2 in Q3.12 is 4096/octave and one
    -- octave is 3.0103 dB, so 1 LSB of Q3.12 = 3.0103/4096 dB and the scale is
    -- 4.2553 * 4096 / 3.0103 = 5790 in Q12 (0.235 dB/LSB), 2895 for 0.47.
    --
    -- 5790 = 2 * 2895 = 2 * 15 * 193 and 193 = 128 + 64 + 1, so the scale is
    -- three adders instead of a multiplier:  d*193 = (d<<7) + (d<<6) + d,
    -- d*2895 = (d*193)*16 - (d*193), normal mode shifts once more. Bit-exact
    -- against the 5790/2895 multipliers, and no DSP block.
    --
    -- NOTE: the 5790/2895 slope and the absent +255 offset are carried over
    -- unchanged from the previous revision; they do not match
    -- host/ref_fixed.py log_compress_u8 (which uses 6.0206 dB/octave, slope
    -- 410 in Q16, and code = 255 + delta). Tracked separately -- changing the
    -- pixel mapping is not a fit-gate change.
    ---------------------------------------------------------------------------
    process (clk)
        variable e36  : signed(35 downto 0);
        variable m193 : signed(35 downto 0);
        variable s    : signed(35 downto 0);
    begin
        if rising_edge(clk) then
            if rst_n = '0' then
                scaled <= (others => '0');
            else
                e36  := resize(diff, 36);
                m193 := shift_left(e36, 7) + shift_left(e36, 6) + e36;   -- *193
                s    := shift_left(m193, 4) - m193;                      -- *2895
                if debug_x2 = '0' then
                    s := shift_left(s, 1);                               -- *5790
                end if;
                scaled <= s;
            end if;
        end if;
    end process;

    ---------------------------------------------------------------------------
    -- Stage 6: round (ties toward +infinity) and saturate to 0..255.
    ---------------------------------------------------------------------------
    process (clk)
        variable s : signed(35 downto 0);
    begin
        if rising_edge(clk) then
            if rst_n = '0' then
                code <= (others => '0');
            else
                s := shift_right(scaled + 2048, 12);
                if s < 0 then
                    code <= (others => '0');
                elsif s > 255 then
                    code <= to_unsigned(255, C_PIXEL_BITS);
                else
                    code <= unsigned(s(C_PIXEL_BITS-1 downto 0));
                end if;
            end if;
        end if;
    end process;

    pixel     <= code;
    pix_valid <= v(5);

end architecture rtl;

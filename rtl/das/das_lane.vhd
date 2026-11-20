-- SPDX-License-Identifier: CERN-OHL-S-2.0
--
-- das_lane - one delay-and-sum lane: 8 channels, one contribution per clock.
--
-- Sixteen of these collaborate on one output pixel over 8 clocks, summing
-- through a 16-to-1 tree, so the array emits one beamformed pixel every 8
-- clocks (AGENTS.md invariant 4). Each lane therefore produces exactly one
-- channel contribution per clock and holds no state between pixels.
--
-- Pipeline, one result per clock, no stalls (t = edge):
--
--   t0   dx_0 = xp - x_e                   17-bit Q10.6 register
--   t1   u_1 = (|dx_0| * 2F#) >> 6         16x14 DSP, 18-bit
--        dx2_1 = dx_0^2                    17x17 DSP, 34-bit
--        ndx_1/ins_1 = (u_1 * inv_z)>>16   18x18 DSP, 7-bit index + inside
--        radix_2 = dx2_1 + z^2             33-bit UQ21.12 register
--   t2   dx^2 (DSP) + z^2 (row constant) -> radicand, 33-bit UQ21.12
--   t3   sqrt_pipe 33 -> 17, 18 clocks, LATENCY = 18 (LAG = 17)
--   t21  s = r + tx                        signed sample index at 1/64
--   t22  tap = s >> 6, frac = s[5:0]       ring read (a, b), Even/Odd pair
--   t23  (a, b) out of the ring
--   t24  rf_i = interp(a, b, frac)         19-bit Q15.3 (18x7 DSP)
--   t25  rf_i * row_apod                   32-bit Q26.6 (19x17 DSP)
--
-- The dx register is the Plan 3.4 fix for the 100 MHz fit: in the old form
-- `ch_pitch -> x_e -> dx -> |dx| -> |dx|*2F#` was one combinational cloud and
-- measured 13.3 ns (WNS -3.584 ns). With dx_0 registered the two halves are
-- `x_e add + dx sub` and `|dx| + multiply`, and the metadata that rides beside
-- the sqrt result is one clock older (`c_delay_len = C_LANE_DELAY`).
--
-- tx_q6, apod, ch and `inside` travel in the same pipeline through two 32-word
-- **MLAB** delay lines (Plan 3.4) instead of 19-deep flip-flop chains: tx_q6
-- (18 bit) in one block and {apod[15:0], ch[2:0], inside} (20 bit) in a second,
-- so 2 MLABs per lane and 32 for the array. A shift register of that length
-- cannot be reset element by element -- the synchronous clear is what stopped
-- Quartus inferring an MLAB at all (Warning 11000, 0 MLAB bits) -- so the data
-- array has no reset and only the 5-bit write pointer is cleared. Nothing reads
-- a delay-line word before the valid pipeline says it belongs to a real pixel.
-- Same reasoning for the datapath/product registers: `rst_n` is kept on the
-- valid pipeline only, which lets Quartus use the DSP block's own input and
-- output registers (MREG/PREG) instead of an `~SCLR_LUT` in front of them.
--
-- Inactive-tap gating (Plan 3.2): `inside` comes from the same geometry
-- product that produces the apodisation index and it forces the ring data, the
-- apodisation weight and the accumulated product to zero *before* the
-- multipliers. A VHDL `0 * 'X'` is 'X', so gating after the multiply would
-- still poison the tree in simulation; gating the operands does not.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

library work;
use work.cpcw_pkg.all;

entity das_lane is
    generic (
        -- Metadata delay from the push to the s_20 adder: c_delay_len clocks.
        -- One longer than the sqrt latency because dx_0 is now registered.
        c_delay_len : natural := C_LANE_DELAY
    );
    port (
        clk        : in  std_logic;                       -- 100 MHz fabric clock
        rst_n      : in  std_logic;                       -- synchronous, active-low

        -- Geometry for the pixel currently presented. z^2 is a row constant
        -- computed once in das_array, not 16 times per lane.
        xp_q6      : in  t_x_q6;                          -- Q9.6 pixel lateral
        x_e_q6     : in  t_x_q6;                          -- Q9.6 element lateral
        z2_q12     : in  t_radicand;                      -- UQ21.12 z^2
        inv_z      : in  t_inv_z;                         -- 2^22 / z_q6
        two_fnum   : in  t_two_fnum;                      -- 2*F#, 1/64 sample units
        tx_q6      : in  t_tx_q6;                         -- Q11.6 transmit leg
        ch_in      : in  unsigned(C_CH_AW-1 downto 0);    -- channel in lane, 0..7

        -- RF ring: the lane owns 8 channels, addressed by {row, ch}.
        rd_tap     : out unsigned(8 downto 0);            -- signed index, UQ12.6
        rd_ch      : out unsigned(C_CH_AW-1 downto 0);
        rd_a       : in  t_rf;                            -- tap n
        rd_b       : in  t_rf;                            -- tap n+1

        -- Apodisation shadow LUT (one 128x16 block RAM per lane).
        apod_ndx   : out unsigned(C_APOD_AW-1 downto 0);
        apod_data  : in  t_apod;                          -- Q1.15

        -- Accumulator contribution, Q26.6.
        acc        : out t_acc;
        acc_valid  : out std_logic
    );
end entity das_lane;

architecture rtl of das_lane is

    ---------------------------------------------------------------------------
    -- MLAB alignment delay lines: 32 words each, one write + one read.
    ---------------------------------------------------------------------------
    type t_dly_tx_arr   is array (0 to C_LANE_DLY_DEPTH-1) of std_logic_vector(17 downto 0);
    type t_dly_misc_arr is array (0 to C_LANE_DLY_DEPTH-1) of std_logic_vector(19 downto 0);

    signal dly_tx   : t_dly_tx_arr   := (others => (others => '0'));
    signal dly_misc : t_dly_misc_arr := (others => (others => '0'));

    attribute ramstyle : string;
    attribute ramstyle of dly_tx   : signal is "MLAB";
    attribute ramstyle of dly_misc : signal is "MLAB";

    -- The MLAB read is synchronous, so a total delay of D clocks needs the read
    -- address D-1 behind the write pointer (the value presented this cycle is
    -- registered on the next edge).
    constant C_RD_OFFSET : natural := c_delay_len - 1;

    signal wr_ptr : unsigned(4 downto 0) := (others => '0');

    signal tx_d   : t_tx_q6 := (others => '0');
    signal misc_d : unsigned(19 downto 0) := (others => '0');

    ---------------------------------------------------------------------------
    -- t0/t1: geometry, then the two products that leave it.
    ---------------------------------------------------------------------------
    signal dx_0     : t_dx_q6 := (others => '0');
    signal absdx_0  : t_absdx;
    signal u_0      : unsigned(17 downto 0);
    signal ndx_0    : unsigned(C_APOD_AW-1 downto 0);
    signal inside_0 : std_logic;

    signal dx2_1   : unsigned(33 downto 0) := (others => '0');
    signal u_1     : unsigned(17 downto 0) := (others => '0');
    signal ndx_1   : unsigned(C_APOD_AW-1 downto 0) := (others => '0');
    signal ins_1   : std_logic := '0';
    signal ch_1    : unsigned(C_CH_AW-1 downto 0) := (others => '0');
    signal tx_1    : t_tx_q6 := (others => '0');
    signal apod_1  : t_apod := (others => '0');

    signal radix_2 : t_radicand := (others => '0');   -- presented to the sqrt

    ---------------------------------------------------------------------------
    -- sqrt and its output register
    ---------------------------------------------------------------------------
    signal sqrt_v : std_logic;
    signal sqrt_y : std_logic_vector(C_ROOT_BITS-1 downto 0);

    ---------------------------------------------------------------------------
    -- t21..t25
    ---------------------------------------------------------------------------
    signal s_20     : t_s_q6 := (others => '0');
    signal tap_21   : unsigned(8 downto 0) := (others => '0');
    signal frac_21  : unsigned(5 downto 0) := (others => '0');   -- UQ0.6
    signal a_22     : t_rf := (others => '0');
    signal b_22     : t_rf := (others => '0');
    signal apod_22  : t_apod := (others => '0');
    signal ins_22   : std_logic := '0';
    signal ch_22    : unsigned(C_CH_AW-1 downto 0) := (others => '0');

    signal a_g      : t_rf := (others => '0');
    signal b_g      : t_rf := (others => '0');
    signal d_ab     : signed(17 downto 0) := (others => '0');
    signal prod_i   : signed(24 downto 0) := (others => '0');   -- 18 x 7
    signal rf_i_23  : t_rf_i := (others => '0');
    signal rf_i_g   : t_rf_i := (others => '0');
    signal prod_a   : signed(35 downto 0) := (others => '0');
    signal acc_24   : t_acc := (others => '0');

    signal v_21, v_22, v_23, v_24 : std_logic := '0';

    attribute preserve : boolean;
    attribute preserve of acc_24, rf_i_23 : signal is true;

begin

    ---------------------------------------------------------------------------
    -- t0: dx only. This is the Plan 3.4 split -- the ch_pitch -> x_e -> dx
    -- adders end on a register, and the multiplier sees registered data.
    ---------------------------------------------------------------------------
    process (clk)
    begin
        if rising_edge(clk) then
            dx_0 <= resize(xp_q6, 17) - resize(x_e_q6, 17);
        end if;
    end process;

    ---------------------------------------------------------------------------
    -- |dx|, u = |dx|*2F#, apod index and the aperture test.
    ---------------------------------------------------------------------------
    process (all)
        variable nd : signed(16 downto 0);
        variable ad : unsigned(15 downto 0);
        variable p1 : unsigned(29 downto 0);
        variable pr : unsigned(35 downto 0);
        variable nf : unsigned(19 downto 0);
    begin
        if dx_0(16) = '1' then
            nd := -dx_0;
        else
            nd := dx_0;
        end if;
        ad := unsigned(nd(15 downto 0));      -- |dx| <= 773 samples = 49,472
        absdx_0 <= ad;

        p1 := ad * two_fnum;                  -- 16 x 14 unsigned
        u_0 <= p1(23 downto 6);

        pr := u_1 * inv_z;                    -- 18 x 18 unsigned
        nf := pr(35 downto 16);

        if nf < C_APOD_ENTRIES then           -- index = 64*|dx| / (z / 2F#)
            ndx_0    <= nf(C_APOD_AW-1 downto 0);
            inside_0 <= '1';
        else
            ndx_0    <= (others => '0');
            inside_0 <= '0';
        end if;
    end process;

    ---------------------------------------------------------------------------
    -- t1: the two products and the radicand. `radix_2` reads the *previous*
    -- dx2_1, so the sqrt is fed two clocks behind dx_0; together with the
    -- registered dx_0 that is what c_delay_len compensates.
    ---------------------------------------------------------------------------
    process (clk)
    begin
        if rising_edge(clk) then
            dx2_1   <= unsigned(dx_0 * dx_0);        -- 17 x 17 signed
            u_1     <= u_0;
            ndx_1   <= ndx_0;
            ins_1   <= inside_0;
            ch_1    <= ch_in;
            tx_1    <= tx_q6;
            radix_2 <= resize(dx2_1(32 downto 0), 33) + z2_q12;
        end if;
    end process;

    apod_ndx <= ndx_1;

    -- Apodisation shadow LUT output register (the LUT itself lives in the array).
    process (clk)
    begin
        if rising_edge(clk) then
            apod_1 <= apod_data;
        end if;
    end process;

    ---------------------------------------------------------------------------
    -- Alignment delay lines: pushed in the same cycle the sqrt is fed, so the
    -- pair that leaves the line belongs to the sqrt result leaving the pipe.
    ---------------------------------------------------------------------------
    process (clk)
        variable ra : unsigned(4 downto 0);
    begin
        if rising_edge(clk) then
            if rst_n = '0' then
                wr_ptr <= (others => '0');
            else
                ra := wr_ptr - to_unsigned(C_RD_OFFSET, 5);
                dly_tx(to_integer(wr_ptr))   <= std_logic_vector(tx_1);
                dly_misc(to_integer(wr_ptr)) <= std_logic_vector(apod_1) &
                                                std_logic_vector(ch_1) & ins_1;
                tx_d   <= signed(dly_tx(to_integer(ra)));
                misc_d <= unsigned(dly_misc(to_integer(ra)));
                wr_ptr <= wr_ptr + 1;
            end if;
        end if;
    end process;

    ---------------------------------------------------------------------------
    -- sqrt 33 -> 17, LATENCY = ROOT_BITS + 1 = 18 clocks, no stalls.
    ---------------------------------------------------------------------------
    u_sqrt : entity work.sqrt_pipe
        generic map (
            ROOT_BITS        => C_ROOT_BITS,
            RADICAND_BITS    => 33,
            ROUND_TO_NEAREST => true
        )
        port map (
            clk       => clk,
            rst_n     => rst_n,
            valid_in  => '1',
            x         => std_logic_vector(radix_2),
            valid_out => sqrt_v,
            y_floor   => open,
            y         => sqrt_y
        );

    ---------------------------------------------------------------------------
    -- t21: delay index = r + tx, then tap/frac. The ring is circular, so the
    -- 9-bit tap wraps mod 512 by construction (Plan 3.1); there is no clamp.
    ---------------------------------------------------------------------------
    process (clk)
    begin
        if rising_edge(clk) then
            if rst_n = '0' then
                v_21 <= '0';
            else
                s_20    <= resize(signed('0' & sqrt_y), 19) + tx_d;
                tap_21  <= unsigned(s_20(14 downto 6));
                frac_21 <= unsigned(s_20(5 downto 0));
                apod_22 <= misc_d(19 downto 4);
                ch_22   <= misc_d(3 downto 1);
                ins_22  <= misc_d(0);
                v_21    <= sqrt_v;
            end if;
        end if;
    end process;

    rd_tap <= tap_21;
    rd_ch  <= ch_22;

    ---------------------------------------------------------------------------
    -- t22/t23: factored 2-tap interpolation.
    --   rf_i = (a << 3) + round((b - a) * frac / 2^2)
    -- `frac` is the 6-bit UQ0.6 fraction, so the product is 18 x 6 and one
    -- 18x18 half-block covers the whole 1/64 delay lattice. Bit-exact against
    -- the previous 18 x 17 form: (X*1024 + 2048) >> 12 == (X + 2) >> 2.
    ---------------------------------------------------------------------------
    process (clk)
    begin
        if rising_edge(clk) then
            if rst_n = '0' then
                v_22 <= '0';
                v_23 <= '0';
            else
                a_22 <= rd_a;
                b_22 <= rd_b;

                -- Plan 3.2: zero the operands, not the product.
                if ins_22 = '1' then
                    a_g <= a_22;
                    b_g <= b_22;
                else
                    a_g <= (others => '0');
                    b_g <= (others => '0');
                end if;

                d_ab    <= resize(b_g, 18) - resize(a_g, 18);
                prod_i  <= d_ab * signed('0' & frac_21);       -- 18 x 6 DSP
                rf_i_23 <= saturate(shift_left(resize(a_g, 19), 3) +
                                    resize(round_shift(prod_i, 2), 19), 19);
                v_22 <= v_21;
                v_23 <= v_22;
            end if;
        end if;
    end process;

    ---------------------------------------------------------------------------
    -- t24: rf_i * row_apod in 19x17 DSP mode.
    -- Q15.3 x Q1.15 = Q16.18, >>15 -> Q16.3, <<3 -> Q16.6, sign-extend to Q26.6.
    ---------------------------------------------------------------------------
    process (clk)
    begin
        if rising_edge(clk) then
            if rst_n = '0' then
                v_24 <= '0';
            else
                if ins_22 = '1' then
                    rf_i_g <= rf_i_23;
                else
                    rf_i_g <= (others => '0');
                end if;
                prod_a <= rf_i_g * signed('0' & apod_22);
                acc_24 <= resize(shift_left(round_shift(prod_a, 15), 3), 32);
                v_24   <= v_23;
            end if;
        end if;
    end process;

    acc       <= acc_24;
    acc_valid <= v_24;

end architecture rtl;

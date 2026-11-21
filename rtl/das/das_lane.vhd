-- SPDX-License-Identifier: CERN-OHL-S-2.0
--
-- das_lane - one delay-and-sum lane: 8 channels, one contribution per clock.
--
-- Sixteen of these collaborate on one output pixel over 8 clocks, summing
-- through a 16-to-1 tree, so the array emits one beamformed pixel every 8
-- clocks (AGENTS.md invariant 4). Each lane therefore produces exactly one
-- channel contribution per clock and holds no state between pixels.
--
-- One latency map for the whole lane. `n` is the cycle in which every input
-- port (xp, x_e, z2, inv_z, two_fnum, tx, ch_in) describes the *same*
-- contribution P -- that is the port contract, and `das_array` is what keeps
-- it true for `tx` (see C_TX_STEER_LAT there). Registers only:
--
--   n+1   dx_0 = xp - x_e                      17-bit Q10.6
--         u_0 = (|dx_0| * 2F#) >> 6            16x14 DSP, comb
--   n+2   radix_2 = dx_0^2 + z^2               17x17 DSP + 33-bit add
--         u_1                                   u_0 register
--         ndx_0, inside_0                      comb from u_1, so one clock
--                                             behind dx_0 and two behind the port
--         tx_1, ch_1                           input registers
--   n+3   ndx_1                                apod_ndx output
--   n+4   row_apod_lut output
--   n+5   apod_1                               pushed into the apod MLAB here
--   n+20  sqrt_y = r                            sqrt LATENCY = 18 from n+2
--   n+21  s_20 = r + tx_d
--   n+22  tap_21, frac_21, ch_22                ring address; rd_tap/rd_ch out
--   n+23  rd_a/rd_b                             even/odd pair out of the ring
--   n+24  a_g, b_g, frac_23                     zeroed when inside = 0
--   n+25  prod_i = (b-a) * frac                6-bit shift-add, no DSP
--   n+26  rf_i_23 = a_gd << 3 + round(prod, 3) 19-bit Q15.3; apod_d lands here
--   n+27  prod_a = rf_i * row_apod             19x17 DSP
--   n+28  acc_24 = round(prod_a, 12), acc_valid = v(9)
--
-- The cycle numbers are the ones `sim/das_lane` measures for every stage of
-- all 128 channels (the golden das_lane.npz, bit-exact); it is also C_PIPE_LAT
-- in cpcw_pkg. Keep the two in step. `acc_valid` deliberately starts the valid
-- chain at sqrt_v and adds two stages for dx_0/radix_2, so after a reset it
-- rises in the same cycle as the first valid acc_24 rather than two clocks
-- early. Because valid_in is tied high it is a warm-up marker, not a
-- per-contribution strobe.
--
-- The three alignment delay lines are 32-word **MLAB** memories, one write and
-- one read each, so each stream reaches the interpolator in the cycle that
-- belongs to its own pixel:
--
--   word  width  pushed with           total delay  comes out
--   tx     18    tx_1            (n+1)      19        n+20  (s_20 operand)
--   misc    4    ch_1, inside_0  (n+1)      20        n+21  (misc_d; ch_22 at n+22)
--   apod   16    apod_1          (n+5)      21        n+26  (apod operand)
--
-- The read offset is one less than the total delay because the MLAB read is
-- synchronous. tx comes out a cycle before ch because `s_20` is registered
-- while `rd_ch` is sampled by the ring bank. The misc word carries ch_1 and
-- inside_0 from the same push event, but they are *not* from the same
-- contribution: inside_0 is combinational from u_1, so it is one contribution
-- behind ch_1. That is intentional -- the gate at the a_g register needs the
-- aperture bit one clock after rd_ch, and the 20-clock delay plus the two
-- post-push registers line the two up. The apodisation word rides four cycles
-- later still because it is the deepest stream:
-- `dx_0 -> u_1 -> ndx_0 -> ndx_1 -> LUT read -> apod_1`.
-- All three streams are now provably from the same contribution; an off-by-one
-- on any of them shows up immediately as a bad a_g/rf_i/acc in `sim/das_lane`.
--
-- A shift register of that length cannot be reset element by element -- the
-- synchronous clear is what stopped Quartus inferring an MLAB at all
-- (Warning 11000, 0 MLAB bits) -- so the data arrays have no reset and only
-- the 5-bit write pointer is cleared. Nothing reads a delay-line word before
-- the valid pipeline says it belongs to a real pixel. Same reasoning for the
-- datapath/product registers: `rst_n` is kept on the valid pipeline only,
-- which lets Quartus use the DSP block's own input and output registers
-- (MREG/PREG) instead of an `~SCLR_LUT` in front of them.
--
-- Inactive-tap gating (Plan 3.2): `inside` comes from the same geometry
-- product that produces the apodisation index and it forces the ring data, the
-- apodisation weight and the accumulated product to zero *before* the
-- multipliers. A VHDL `0 * 'X'` is 'X', so gating after the multiply would
-- still poison the tree in simulation; gating the operands does not. The
-- apodisation multiply needs no gate of its own: `rf_i` is already exactly 0
-- outside the aperture, so the product is 0.
--
-- The dx register is the Plan 3.4 fix for the 100 MHz fit: in the old form
-- `ch_pitch -> x_e -> dx -> |dx| -> |dx|*2F#` was one combinational cloud and
-- measured 13.3 ns (WNS -3.584 ns). With dx_0 registered the two halves are
-- `x_e add + dx sub` and `|dx| + multiply`.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

library work;
use work.cpcw_pkg.all;

entity das_lane is
    generic (
        -- Delay from the `n+1` push to the `s_20` adder, in clocks.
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
    -- Alignment delay lines: 32 words each, one write + one read.
    ---------------------------------------------------------------------------
    type t_dly_tx_arr   is array (0 to C_LANE_DLY_DEPTH-1) of std_logic_vector(17 downto 0);
    type t_dly_misc_arr is array (0 to C_LANE_DLY_DEPTH-1) of std_logic_vector(3 downto 0);
    type t_dly_apod_arr is array (0 to C_LANE_DLY_DEPTH-1) of std_logic_vector(15 downto 0);

    signal dly_tx   : t_dly_tx_arr   := (others => (others => '0'));
    signal dly_misc : t_dly_misc_arr := (others => (others => '0'));
    signal dly_apod : t_dly_apod_arr := (others => (others => '0'));

    attribute ramstyle : string;
    attribute ramstyle of dly_tx   : signal is "MLAB";
    attribute ramstyle of dly_misc : signal is "MLAB";
    attribute ramstyle of dly_apod : signal is "MLAB";

    -- The MLAB read is synchronous, so a total delay of D clocks needs the read
    -- address D-1 behind the write pointer (the value presented this cycle is
    -- registered on the next edge).
    constant C_RD_TX   : natural := c_delay_len - 2;      -- push n+1 -> n+20
    constant C_RD_MISC : natural := c_delay_len - 1;      -- push n+1 -> n+21
    constant C_RD_APOD : natural := c_delay_len;          -- push n+4 -> n+25

    signal wr_ptr : unsigned(4 downto 0) := (others => '0');

    signal tx_d   : t_tx_q6 := (others => '0');
    signal misc_d : unsigned(3 downto 0) := (others => '0');
    signal apod_d : t_apod := (others => '0');

    -- The shadow memory is 128 entries deep, but the Hann window the host
    -- writes is 64 entries wide (host/ref_fixed.py N_APOD_LUT) and the
    -- aperture edge |dx|*2F# = z lands on index 64. Entries 64..127 are never
    -- written, so they must never be selected by an active tap.
    constant C_APOD_EDGE : natural := C_APOD_ENTRIES / 2;

    ---------------------------------------------------------------------------
    -- Pipe valid, one bit per stage. v(0) is the sqrt output cycle; v(1..7)
    -- ride the eight post-sqrt stages (s_20 .. acc_24), and v(8)/v(9) account
    -- for the two stages before the sqrt (dx_0, radix_2), which the sqrt's own
    -- valid_out cannot see. valid_in is tied '1' here (one contribution every
    -- clock), so `acc_valid` is the port cycle delayed 28 -- the same 28 clocks
    -- the datapath takes, not the 26 a chain started at sqrt_v would give.
    ---------------------------------------------------------------------------
    signal v : std_logic_vector(0 to 9) := (others => '0');

    ---------------------------------------------------------------------------
    -- t0/t1: geometry, then the two products that leave it.
    ---------------------------------------------------------------------------
    signal dx_0     : t_dx_q6 := (others => '0');
    signal absdx_0  : t_absdx;
    signal u_0      : unsigned(17 downto 0);
    signal ndx_0    : unsigned(C_APOD_AW-1 downto 0);
    signal inside_0 : std_logic;

    signal u_1     : unsigned(17 downto 0) := (others => '0');
    signal ndx_1   : unsigned(C_APOD_AW-1 downto 0) := (others => '0');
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
    -- n+21..n+28
    ---------------------------------------------------------------------------
    signal s_20     : t_s_q6 := (others => '0');
    signal tap_21   : unsigned(8 downto 0) := (others => '0');
    signal frac_21  : unsigned(5 downto 0) := (others => '0');   -- UQ0.6
    signal frac_22  : unsigned(5 downto 0) := (others => '0');   -- rides with rd_a
    signal frac_23  : unsigned(5 downto 0) := (others => '0');
    signal ch_22    : unsigned(C_CH_AW-1 downto 0) := (others => '0');
    signal ins_g    : std_logic := '0';

    signal a_g      : t_rf := (others => '0');
    signal b_g      : t_rf := (others => '0');
    signal a_gd     : signed(18 downto 0) := (others => '0');
    signal prod_i   : signed(23 downto 0) := (others => '0');   -- 18 x 6 shift-add
    signal rf_i_23  : t_rf_i := (others => '0');
    signal prod_a   : signed(35 downto 0) := (others => '0');
    signal acc_24   : t_acc := (others => '0');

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
    -- |dx|, u = |dx|*2F#, apod index and the aperture test. `inside_0` and
    -- `ndx_0` are combinations from dx_0, i.e. they describe the same
    -- contribution as dx_0 itself.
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

        if nf < C_APOD_EDGE then              -- index = 64*|dx| / (z / 2F#)
            ndx_0    <= nf(C_APOD_AW-1 downto 0);
            inside_0 <= '1';
        else
            ndx_0    <= (others => '0');
            inside_0 <= '0';
        end if;
    end process;

    ---------------------------------------------------------------------------
    -- t1: radicand and the products. `radix_2` is fed with the square of the
    -- *current* dx_0, i.e. it is the geometry of the same contribution that
    -- ndx_1 and u_1 describe -- no extra lag between the delay path and the
    -- apodisation path.
    ---------------------------------------------------------------------------
    process (clk)
    begin
        if rising_edge(clk) then
            radix_2 <= resize(unsigned(dx_0 * dx_0), 33) + z2_q12;  -- 17 x 17 DSP
            u_1     <= u_0;
            ndx_1   <= ndx_0;
            ch_1    <= ch_in;
            tx_1    <= tx_q6;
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
    -- Alignment delay lines. tx/ch/inside are pushed in the cycle they are
    -- valid for this pixel; apod_1 is already four clocks deeper (its index
    -- comes from the multiply tree), so it gets its own read offset rather
    -- than four extra register stages.
    ---------------------------------------------------------------------------
    process (clk)
        variable ra_tx : unsigned(4 downto 0);
        variable ra_mi : unsigned(4 downto 0);
        variable ra_ap : unsigned(4 downto 0);
    begin
        if rising_edge(clk) then
            if rst_n = '0' then
                wr_ptr <= (others => '0');
            else
                ra_tx := wr_ptr - to_unsigned(C_RD_TX, 5);
                ra_mi := wr_ptr - to_unsigned(C_RD_MISC, 5);
                ra_ap := wr_ptr - to_unsigned(C_RD_APOD, 5);
                dly_tx(to_integer(wr_ptr))   <= std_logic_vector(tx_1);
                dly_misc(to_integer(wr_ptr)) <= std_logic_vector(ch_1) & inside_0;
                dly_apod(to_integer(wr_ptr)) <= std_logic_vector(apod_1);
                tx_d   <= signed(dly_tx(to_integer(ra_tx)));
                misc_d <= unsigned(dly_misc(to_integer(ra_mi)));
                apod_d <= unsigned(dly_apod(to_integer(ra_ap)));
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
    -- n+21/n+22: delay index = r + tx, then tap/frac. The ring is circular, so the
    -- 9-bit tap wraps mod 512 by construction (Plan 3.1); there is no clamp.
    ---------------------------------------------------------------------------
    process (clk)
    begin
        if rising_edge(clk) then
            if rst_n = '0' then
                v <= (others => '0');
            else
                v(0)      <= sqrt_v;
                v(1 to 9) <= v(0 to 8);
            end if;

            s_20    <= resize(signed('0' & sqrt_y), 19) + tx_d;
            tap_21  <= unsigned(s_20(14 downto 6));
            frac_21 <= unsigned(s_20(5 downto 0));
            -- The ring data needs two more clocks (bank read register, a_g)
            -- than the address does, so the fraction rides with the data.
            frac_22 <= frac_21;
            frac_23 <= frac_22;
            ch_22   <= misc_d(3 downto 1);
            ins_g   <= misc_d(0);
        end if;
    end process;

    rd_tap <= tap_21;
    rd_ch  <= ch_22;

    ---------------------------------------------------------------------------
    -- n+24..n+28: factored 2-tap interpolation, apodisation and the acc.
    --   rf_i = (a << 3) + round((b - a) * frac, 3)
    -- with `frac` the 6-bit UQ0.6 fraction of a sample, so `frac/64` of the
    -- sample difference -- exactly `round((b-a)*(frac<<9), 12)`, the Q1.15
    -- weight form, with rounding folded to `>>3` because
    --   (X*512 + 2048) >> 12 == (X + 4) >> 3 == round_shift(X, 3).
    --
    -- The product is a six-term partial-product tree, not a multiplier: an
    -- 18x7 DSP block is 2 % of the device per lane and the fitter will not pack
    -- it two-per-block, so it is cheaper in ALMs (Plan 3.4, quartus/README.md).
    -- No `*` operator on this path means no DSP inference in the first place.
    ---------------------------------------------------------------------------
    process (clk)
        type t_pp  is array (0 to 5) of signed(23 downto 0);
        type t_pp3 is array (0 to 2) of signed(23 downto 0);
        variable d   : signed(17 downto 0);
        variable pp  : t_pp;
        variable t1  : t_pp3;
        variable sum : signed(23 downto 0);
    begin
        if rising_edge(clk) then
            -- n+24: Plan 3.2 gate on the operand, not on the product.
            if ins_g = '1' then
                a_g <= rd_a;
                b_g <= rd_b;
            else
                a_g <= (others => '0');
                b_g <= (others => '0');
            end if;
            a_gd <= resize(a_g, 19);

            -- n+25: d_ab and its six partial products in one stage.
            d := resize(b_g, 18) - resize(a_g, 18);
            for i in 0 to 5 loop
                if frac_23(i) = '1' then
                    pp(i) := shift_left(resize(d, 24), i);
                else
                    pp(i) := (others => '0');
                end if;
            end loop;
            t1(0) := pp(0) + pp(1);
            t1(1) := pp(2) + pp(3);
            t1(2) := pp(4) + pp(5);
            sum := t1(0) + t1(1);
            sum := sum + t1(2);
            prod_i <= sum;

            -- n+26: two guard bits, then the clamp. The true interpolation never
            -- leaves [min(a,b)*8, max(a,b)*8], so the sum cannot overflow 21
            -- bits; the clamp is there for a mis-driven input, not for the law.
            rf_i_23 <= saturate(shift_left(resize(a_gd, 21), 3) +
                                resize(round_shift(prod_i, 3), 21), 19);

            -- n+27: rf_i * row_apod in 19x17 DSP mode.
            -- Q15.3 x Q1.15 = Q16.18; the accumulator is Q26.6, so the product
            -- needs >>12, rounded at bit 12 (ties toward +infinity). Rounding
            -- at bit 15 and shifting left by 3 would quantise the accumulator
            -- to multiples of 8 (Q26.3), which the host model does not do.
            prod_a <= rf_i_23 * signed('0' & apod_d);
            -- n+28
            acc_24 <= resize(round_shift(prod_a, 12), 32);
        end if;
    end process;

    acc       <= acc_24;
    acc_valid <= v(9);

end architecture rtl;

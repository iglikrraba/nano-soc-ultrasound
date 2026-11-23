-- SPDX-License-Identifier: CERN-OHL-S-2.0
--
-- hilbert_fir - 15-tap axial Type-III Hilbert FIR, four multipliers.
--
-- The tap set comes from host/ref_fixed.py (hilbert_taps_q15, the adopted
-- [0.14, 0.43] least-squares fit). It is antisymmetric, zero at the centre, and
-- zero at every odd offset, so exactly eight taps are non-zero -- at offsets
-- 0, 2, 4, 6, 8, 10, 12, 14 with four unique magnitudes.
--
-- Antisymmetry is used twice. First, four of the eight taps are the negatives
-- of the other four, so the kernel is exactly four *pair* differences:
--
--   q = -634(d0-d14) - 2103(d2-d12) - 5530(d4-d10) - 20445(d6-d8)
--     =  634(d14-d0) + 2103(d12-d2) + 5530(d10-d4) + 20445(d8-d6)
--
-- which is the same integer sum with four 33 x 16 multiplies instead of eight
-- 32 x 16 ones. The input stays the full 32-bit Q28.4 compounded accumulator:
-- the pairs are subtracted *before* the multiplier, never after a shift, so
-- there is no parity loss. A pair difference needs 33 bits because each input
-- is a legal int32 (|d| < 2^31, so |d-a| < 2^32), and the 51-bit accumulator
-- holds 4 x 20445 x 2^32 without truncation.
--
-- Latency: 2 clocks in the multiplier (the pair difference is captured by the
-- DSP input register, then the product register), + 3 adder-tree levels + 1
-- rounding register = C_LAT = 6 registers. The first of those registers
-- captures `din`, so the port-to-port LAG is C_LAT-1 = 5 clocks: q_out,
-- i_out and q_valid present sample n five clocks after din presented it.
--
-- The in-phase leg is the centre sample: tap 7 is zero by construction, so a
-- Type-III response is purely imaginary and I is a pure delay of the
-- compounded image. The delay line is C_LAT-1 entries and i_r is its last
-- stage, so I lands on the same clock as Q and q_valid; an extra register
-- would pair I[n] with Q[n-1] and cost ~6 dB at axial edges.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

library work;
use work.cpcw_pkg.all;

entity hilbert_fir is
    port (
        clk      : in  std_logic;
        rst_n    : in  std_logic;

        -- 16 row samples of one column, newest first: din(j) = x[n+7-j], so
        -- din(0) is x[n+7] (the write-cycle bypass) and din(7) is x[n], Q28.4.
        din      : in  t_hilb_arr;
        valid    : in  std_logic;

        -- Compounded in-phase and quadrature outputs, both Q28.4.
        i_out    : out t_hilb;
        q_out    : out t_hilb;
        q_valid  : out std_logic
    );
end entity hilbert_fir;

architecture rtl of hilbert_fir is

    constant C_NZ     : natural := 4;             -- antisymmetric tap pairs
    constant C_LAT    : natural := 6;             -- register stages; LAG = C_LAT-1
    subtype t_diff is signed(32 downto 0);        -- int32 - int32
    subtype t_prod is signed(48 downto 0);        -- 33 x 16 = 48 bits + sign
    subtype t_sum  is signed(50 downto 0);        -- 4 products, no truncation

    type t_diff_arr is array (0 to C_NZ-1) of t_diff;
    type t_prod_arr is array (0 to C_NZ-1) of t_prod;
    type t_sum4 is array (0 to 1) of t_sum;
    -- C_LAT-1 entries: q_out is at register C_LAT-1 and I must land on the same
    -- clock, so the centre sample goes through one register fewer than the Q
    -- path's C_LAT stages.
    type t_hilb_arr_delay is array (0 to C_LAT-2) of t_hilb;

    -- Each pair is (positive-side tap index, negative-side tap index, |coef|);
    -- C_HILB_COEF(a) = -C_HILB_COEF(b) = +coef.
    type t_pair is record
        a    : natural;
        b    : natural;
        coef : integer;
    end record;
    type t_pair_arr is array (0 to C_NZ-1) of t_pair;
    constant C_PAIR : t_pair_arr := (
        (a => 14, b =>  0, coef =>   634),
        (a => 12, b =>  2, coef =>  2103),
        (a => 10, b =>  4, coef =>  5530),
        (a =>  8, b =>  6, coef => 20445)
    );

    signal diff   : t_diff_arr;
    signal prod   : t_prod_arr;
    signal s4     : t_sum4 := (others => (others => '0'));
    signal s2     : t_sum := (others => '0');
    signal acc    : t_sum := (others => '0');

    signal i_pipe : t_hilb_arr_delay := (others => (others => '0'));
    signal v_pipe : std_logic_vector(0 to C_LAT-1) := (others => '0');

    signal q_r : t_hilb := (others => '0');
    signal i_r : t_hilb := (others => '0');

begin

    ---------------------------------------------------------------------------
    -- Four pair differences (combinational, captured by the DSP input
    -- register) and four multipliers, one per antisymmetric pair.
    ---------------------------------------------------------------------------
    gen_mul : for k in 0 to C_NZ-1 generate
    begin
        diff(k) <= resize(din(C_PAIR(k).a), 33) - resize(din(C_PAIR(k).b), 33);

        u_mul : entity work.signed_mul_pipe
            generic map (
                c_a_bits => 33,
                c_b_bits => 16,
                c_p_bits => 49
            )
            port map (
                clk => clk,
                a   => diff(k),
                b   => to_signed(C_PAIR(k).coef, 16),
                p   => prod(k)
            );
    end generate gen_mul;

    ---------------------------------------------------------------------------
    -- Adder tree: 4 -> 2 -> 1, one register per level.
    ---------------------------------------------------------------------------
    process (clk)
    begin
        if rising_edge(clk) then
            if rst_n = '0' then
                s4    <= (others => (others => '0'));
                s2    <= (others => '0');
                acc   <= (others => '0');
                q_r   <= (others => '0');
                i_r   <= (others => '0');
                i_pipe <= (others => (others => '0'));
                v_pipe <= (others => '0');
            else
                for k in 0 to 1 loop
                    s4(k) <= resize(prod(2*k), t_sum'length) +
                             resize(prod(2*k+1), t_sum'length);
                end loop;
                s2  <= s4(0) + s4(1);
                acc <= s2;

                -- Q28.4 x Q1.15 = Q28.19, >>15 restores Q28.4.
                q_r <= saturate(round_shift(acc, 15), 32);

                -- In-phase leg: the centre sample, aligned with q_out. The
                -- line has C_LAT-1 stages and i_r is the last, so both outputs
                -- (and q_valid) describe the same input window.
                i_pipe <= din(7) & i_pipe(0 to C_LAT-3);
                i_r    <= i_pipe(C_LAT-2);

                v_pipe <= valid & v_pipe(0 to C_LAT-2);
            end if;
        end if;
    end process;

    i_out   <= i_r;
    q_out   <= q_r;
    q_valid <= v_pipe(C_LAT-1);

end architecture rtl;

-- SPDX-License-Identifier: CERN-OHL-S-2.0
--
-- tb_das_lane - cocotb harness for the whole receive beamforming front end.
--
-- One copy of every block the receive path owns, wired as the array wires
-- them, plus a switch that lets cocotb address the ring directly:
--
--   u_steer  tx_steer        two shared transmit-leg multipliers
--   u_ring   rf_ring         16 lanes x 8 channels, Even/Odd int16
--   u_lut    row_apod_lut    16 shadow LUTs, 128 x 16
--   u_lane0..15 das_lane     8 channels each, one contribution per clock
--   u_tree   adder_tree16    16-to-1 tree + 8-contribution pixel accumulator
--
-- `ref_force` swaps the ring's read address from the lanes' rd_tap/rd_ch to
-- the cocotb-driven ref_tap/ref_ch, so the circular k[8:0] addressing and the
-- (j+1) mod 256 wrap can be checked without a lane in the loop. The ring data
-- still lands on the lane inputs, which is harmless while ref_force is high.
--
-- The lanes use sixteen separate instances rather than a generate: GHDL's VPI
-- does not expose generated instances to cocotb in this toolchain, and the
-- stage-by-stage scoreboard reads dx_0, inside_0, tap_21, frac_21, a_g, rf_i_23
-- and acc_24 inside every lane.
--
-- Ports are flattened where cocotb has to pack a per-lane vector (x_e, tx,
-- ref_tap, ref_ch); the three arrays that are pure observability (rd_a/rd_b,
-- pixel_acc) are flattened too, so the Python scoreboard never has to iterate
-- a VHDL array.
--
-- clk and rst_n are driven by cocotb. Dialog with the DUT is one port per
-- field, no records: the harness must stay readable in a waveform.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

library work;
use work.cpcw_pkg.all;

entity tb_das_lane is
    port (
        clk         : in  std_logic := '0';
        rst_n       : in  std_logic := '0';

        -- Per-contribution geometry, shared by the array.
        xp_q6       : in  t_x_q6 := (others => '0');
        z2_q12      : in  t_radicand := (others => '0');
        inv_z       : in  t_inv_z := (others => '0');
        two_fnum    : in  t_two_fnum := (others => '0');
        ch_in       : in  unsigned(C_CH_AW-1 downto 0) := (others => '0');

        -- One element lateral per lane, flattened {lane15..lane0}.
        x_e_flat    : in  std_logic_vector(C_LANES*16-1 downto 0) := (others => '0');

        -- Transmit leg: 0 = cocotb (per lane), 1 = tx_steer output.
        tx_sel      : in  std_logic := '0';
        tx_flat     : in  std_logic_vector(C_LANES*18-1 downto 0) := (others => '0');
        steer_tx    : out t_tx_q6;
        steer_z     : in  t_z_q6 := (others => '0');
        steer_xp    : in  t_x_q6 := (others => '0');
        steer_xc    : in  t_x_q6 := (others => '0');
        cos_q21     : in  signed(23 downto 0) := (others => '0');
        sin_q21     : in  signed(23 downto 0) := (others => '0');

        -- RF ring fill: one int16 sample per clock, channel-major.
        wr_en       : in  std_logic := '0';
        wr_k        : in  std_logic_vector(8 downto 0) := (others => '0');
        wr_ch       : in  std_logic_vector(6 downto 0) := (others => '0');
        wr_data     : in  std_logic_vector(15 downto 0) := (others => '0');

        -- Ring address override (standalone ring test).
        ref_force   : in  std_logic := '0';
        ref_tap_flat : in std_logic_vector(C_LANES*9-1 downto 0) := (others => '0');
        ref_ch_flat : in  std_logic_vector(C_LANES*3-1 downto 0) := (others => '0');
        ref_a_flat  : out std_logic_vector(C_LANES*16-1 downto 0);
        ref_b_flat  : out std_logic_vector(C_LANES*16-1 downto 0);

        -- Apodisation shadow write port.
        lut_we      : in  std_logic := '0';
        lut_lane    : in  std_logic_vector(3 downto 0) := (others => '0');
        lut_addr    : in  std_logic_vector(6 downto 0) := (others => '0');
        lut_data    : in  std_logic_vector(15 downto 0) := (others => '0');

        -- Pixel accumulator side.
        ch_last     : in  std_logic := '0';
        pix_acc     : out t_acc;
        pix_valid   : out std_logic
    );
end entity tb_das_lane;

architecture harness of tb_das_lane is

    type t_tx_arr is array (0 to C_LANES-1) of t_tx_q6;

    signal x_e       : t_x_arr := (others => (others => '0'));
    signal lane_tx   : t_tx_arr := (others => (others => '0'));
    signal lane_tap  : t_tap_arr := (others => (others => '0'));
    signal lane_ch   : t_charr := (others => (others => '0'));
    signal lane_ndx  : t_ndx_arr := (others => (others => '0'));
    signal lane_apod : t_apod_arr := (others => (others => '0'));
    signal lane_acc  : t_acc_arr := (others => (others => '0'));
    signal lane_valid : std_logic_vector(C_LANES-1 downto 0) := (others => '0');

    signal ring_tap  : t_tap_arr := (others => (others => '0'));
    signal ring_ch   : t_charr := (others => (others => '0'));
    signal ring_a    : t_rf_arr := (others => (others => '0'));
    signal ring_b    : t_rf_arr := (others => (others => '0'));

    signal steer_r   : t_tx_q6;

begin

    ---------------------------------------------------------------------------
    -- Shared transmit leg and the source select for the lanes.
    ---------------------------------------------------------------------------
    u_steer : entity work.tx_steer
        port map (
            clk     => clk,
            rst_n   => rst_n,
            z_q6    => steer_z,
            xp_q6   => steer_xp,
            xc_q6   => steer_xc,
            cos_q21 => cos_q21,
            sin_q21 => sin_q21,
            tx_q6   => steer_r
        );

    steer_tx <= steer_r;

    gen_fanout : for l in 0 to C_LANES-1 generate
        x_e(l) <= signed(x_e_flat(16*l+15 downto 16*l));

        ring_tap(l) <= unsigned(ref_tap_flat(9*l+8 downto 9*l)) when ref_force = '1'
                       else lane_tap(l);
        ring_ch(l)  <= unsigned(ref_ch_flat(3*l+2 downto 3*l)) when ref_force = '1'
                       else lane_ch(l);

        lane_tx(l) <= signed(tx_flat(18*l+17 downto 18*l)) when tx_sel = '0'
                      else steer_r;

        ref_a_flat(16*l+15 downto 16*l) <= std_logic_vector(ring_a(l));
        ref_b_flat(16*l+15 downto 16*l) <= std_logic_vector(ring_b(l));
    end generate gen_fanout;

    ---------------------------------------------------------------------------
    -- RF ring, 16 x (4 Even + 4 Odd) M10K.
    ---------------------------------------------------------------------------
    u_ring : entity work.rf_ring
        port map (
            clk     => clk,
            wr_en   => wr_en,
            wr_k    => unsigned(wr_k),
            wr_ch   => unsigned(wr_ch),
            wr_data => signed(wr_data),
            rd_tap  => ring_tap,
            rd_ch   => ring_ch,
            rd_a    => ring_a,
            rd_b    => ring_b
        );

    ---------------------------------------------------------------------------
    -- Per-lane apodisation shadow LUT.
    ---------------------------------------------------------------------------
    u_lut : entity work.row_apod_lut
        port map (
            clk     => clk,
            wr_en   => lut_we,
            wr_all  => '0',
            wr_lane => unsigned(lut_lane),
            wr_addr => unsigned(lut_addr),
            wr_data => unsigned(lut_data),
            rd_addr => lane_ndx,
            rd_data => lane_apod
        );

    ---------------------------------------------------------------------------
    -- 16 lanes. Explicit instances so cocotb can reach the internals.
    ---------------------------------------------------------------------------
    u_lane0 : entity work.das_lane
        port map (
            clk => clk, rst_n => rst_n,
            xp_q6 => xp_q6, x_e_q6 => x_e(0), z2_q12 => z2_q12,
            inv_z => inv_z, two_fnum => two_fnum, tx_q6 => lane_tx(0),
            ch_in => ch_in,
            rd_tap => lane_tap(0), rd_ch => lane_ch(0),
            rd_a => ring_a(0), rd_b => ring_b(0),
            apod_ndx => lane_ndx(0), apod_data => lane_apod(0),
            acc => lane_acc(0), acc_valid => lane_valid(0)
        );
    u_lane1 : entity work.das_lane
        port map (
            clk => clk, rst_n => rst_n,
            xp_q6 => xp_q6, x_e_q6 => x_e(1), z2_q12 => z2_q12,
            inv_z => inv_z, two_fnum => two_fnum, tx_q6 => lane_tx(1),
            ch_in => ch_in,
            rd_tap => lane_tap(1), rd_ch => lane_ch(1),
            rd_a => ring_a(1), rd_b => ring_b(1),
            apod_ndx => lane_ndx(1), apod_data => lane_apod(1),
            acc => lane_acc(1), acc_valid => lane_valid(1)
        );
    u_lane2 : entity work.das_lane
        port map (
            clk => clk, rst_n => rst_n,
            xp_q6 => xp_q6, x_e_q6 => x_e(2), z2_q12 => z2_q12,
            inv_z => inv_z, two_fnum => two_fnum, tx_q6 => lane_tx(2),
            ch_in => ch_in,
            rd_tap => lane_tap(2), rd_ch => lane_ch(2),
            rd_a => ring_a(2), rd_b => ring_b(2),
            apod_ndx => lane_ndx(2), apod_data => lane_apod(2),
            acc => lane_acc(2), acc_valid => lane_valid(2)
        );
    u_lane3 : entity work.das_lane
        port map (
            clk => clk, rst_n => rst_n,
            xp_q6 => xp_q6, x_e_q6 => x_e(3), z2_q12 => z2_q12,
            inv_z => inv_z, two_fnum => two_fnum, tx_q6 => lane_tx(3),
            ch_in => ch_in,
            rd_tap => lane_tap(3), rd_ch => lane_ch(3),
            rd_a => ring_a(3), rd_b => ring_b(3),
            apod_ndx => lane_ndx(3), apod_data => lane_apod(3),
            acc => lane_acc(3), acc_valid => lane_valid(3)
        );
    u_lane4 : entity work.das_lane
        port map (
            clk => clk, rst_n => rst_n,
            xp_q6 => xp_q6, x_e_q6 => x_e(4), z2_q12 => z2_q12,
            inv_z => inv_z, two_fnum => two_fnum, tx_q6 => lane_tx(4),
            ch_in => ch_in,
            rd_tap => lane_tap(4), rd_ch => lane_ch(4),
            rd_a => ring_a(4), rd_b => ring_b(4),
            apod_ndx => lane_ndx(4), apod_data => lane_apod(4),
            acc => lane_acc(4), acc_valid => lane_valid(4)
        );
    u_lane5 : entity work.das_lane
        port map (
            clk => clk, rst_n => rst_n,
            xp_q6 => xp_q6, x_e_q6 => x_e(5), z2_q12 => z2_q12,
            inv_z => inv_z, two_fnum => two_fnum, tx_q6 => lane_tx(5),
            ch_in => ch_in,
            rd_tap => lane_tap(5), rd_ch => lane_ch(5),
            rd_a => ring_a(5), rd_b => ring_b(5),
            apod_ndx => lane_ndx(5), apod_data => lane_apod(5),
            acc => lane_acc(5), acc_valid => lane_valid(5)
        );
    u_lane6 : entity work.das_lane
        port map (
            clk => clk, rst_n => rst_n,
            xp_q6 => xp_q6, x_e_q6 => x_e(6), z2_q12 => z2_q12,
            inv_z => inv_z, two_fnum => two_fnum, tx_q6 => lane_tx(6),
            ch_in => ch_in,
            rd_tap => lane_tap(6), rd_ch => lane_ch(6),
            rd_a => ring_a(6), rd_b => ring_b(6),
            apod_ndx => lane_ndx(6), apod_data => lane_apod(6),
            acc => lane_acc(6), acc_valid => lane_valid(6)
        );
    u_lane7 : entity work.das_lane
        port map (
            clk => clk, rst_n => rst_n,
            xp_q6 => xp_q6, x_e_q6 => x_e(7), z2_q12 => z2_q12,
            inv_z => inv_z, two_fnum => two_fnum, tx_q6 => lane_tx(7),
            ch_in => ch_in,
            rd_tap => lane_tap(7), rd_ch => lane_ch(7),
            rd_a => ring_a(7), rd_b => ring_b(7),
            apod_ndx => lane_ndx(7), apod_data => lane_apod(7),
            acc => lane_acc(7), acc_valid => lane_valid(7)
        );
    u_lane8 : entity work.das_lane
        port map (
            clk => clk, rst_n => rst_n,
            xp_q6 => xp_q6, x_e_q6 => x_e(8), z2_q12 => z2_q12,
            inv_z => inv_z, two_fnum => two_fnum, tx_q6 => lane_tx(8),
            ch_in => ch_in,
            rd_tap => lane_tap(8), rd_ch => lane_ch(8),
            rd_a => ring_a(8), rd_b => ring_b(8),
            apod_ndx => lane_ndx(8), apod_data => lane_apod(8),
            acc => lane_acc(8), acc_valid => lane_valid(8)
        );
    u_lane9 : entity work.das_lane
        port map (
            clk => clk, rst_n => rst_n,
            xp_q6 => xp_q6, x_e_q6 => x_e(9), z2_q12 => z2_q12,
            inv_z => inv_z, two_fnum => two_fnum, tx_q6 => lane_tx(9),
            ch_in => ch_in,
            rd_tap => lane_tap(9), rd_ch => lane_ch(9),
            rd_a => ring_a(9), rd_b => ring_b(9),
            apod_ndx => lane_ndx(9), apod_data => lane_apod(9),
            acc => lane_acc(9), acc_valid => lane_valid(9)
        );
    u_lane10 : entity work.das_lane
        port map (
            clk => clk, rst_n => rst_n,
            xp_q6 => xp_q6, x_e_q6 => x_e(10), z2_q12 => z2_q12,
            inv_z => inv_z, two_fnum => two_fnum, tx_q6 => lane_tx(10),
            ch_in => ch_in,
            rd_tap => lane_tap(10), rd_ch => lane_ch(10),
            rd_a => ring_a(10), rd_b => ring_b(10),
            apod_ndx => lane_ndx(10), apod_data => lane_apod(10),
            acc => lane_acc(10), acc_valid => lane_valid(10)
        );
    u_lane11 : entity work.das_lane
        port map (
            clk => clk, rst_n => rst_n,
            xp_q6 => xp_q6, x_e_q6 => x_e(11), z2_q12 => z2_q12,
            inv_z => inv_z, two_fnum => two_fnum, tx_q6 => lane_tx(11),
            ch_in => ch_in,
            rd_tap => lane_tap(11), rd_ch => lane_ch(11),
            rd_a => ring_a(11), rd_b => ring_b(11),
            apod_ndx => lane_ndx(11), apod_data => lane_apod(11),
            acc => lane_acc(11), acc_valid => lane_valid(11)
        );
    u_lane12 : entity work.das_lane
        port map (
            clk => clk, rst_n => rst_n,
            xp_q6 => xp_q6, x_e_q6 => x_e(12), z2_q12 => z2_q12,
            inv_z => inv_z, two_fnum => two_fnum, tx_q6 => lane_tx(12),
            ch_in => ch_in,
            rd_tap => lane_tap(12), rd_ch => lane_ch(12),
            rd_a => ring_a(12), rd_b => ring_b(12),
            apod_ndx => lane_ndx(12), apod_data => lane_apod(12),
            acc => lane_acc(12), acc_valid => lane_valid(12)
        );
    u_lane13 : entity work.das_lane
        port map (
            clk => clk, rst_n => rst_n,
            xp_q6 => xp_q6, x_e_q6 => x_e(13), z2_q12 => z2_q12,
            inv_z => inv_z, two_fnum => two_fnum, tx_q6 => lane_tx(13),
            ch_in => ch_in,
            rd_tap => lane_tap(13), rd_ch => lane_ch(13),
            rd_a => ring_a(13), rd_b => ring_b(13),
            apod_ndx => lane_ndx(13), apod_data => lane_apod(13),
            acc => lane_acc(13), acc_valid => lane_valid(13)
        );
    u_lane14 : entity work.das_lane
        port map (
            clk => clk, rst_n => rst_n,
            xp_q6 => xp_q6, x_e_q6 => x_e(14), z2_q12 => z2_q12,
            inv_z => inv_z, two_fnum => two_fnum, tx_q6 => lane_tx(14),
            ch_in => ch_in,
            rd_tap => lane_tap(14), rd_ch => lane_ch(14),
            rd_a => ring_a(14), rd_b => ring_b(14),
            apod_ndx => lane_ndx(14), apod_data => lane_apod(14),
            acc => lane_acc(14), acc_valid => lane_valid(14)
        );
    u_lane15 : entity work.das_lane
        port map (
            clk => clk, rst_n => rst_n,
            xp_q6 => xp_q6, x_e_q6 => x_e(15), z2_q12 => z2_q12,
            inv_z => inv_z, two_fnum => two_fnum, tx_q6 => lane_tx(15),
            ch_in => ch_in,
            rd_tap => lane_tap(15), rd_ch => lane_ch(15),
            rd_a => ring_a(15), rd_b => ring_b(15),
            apod_ndx => lane_ndx(15), apod_data => lane_apod(15),
            acc => lane_acc(15), acc_valid => lane_valid(15)
        );

    ---------------------------------------------------------------------------
    -- 16-to-1 tree plus the 8-contribution pixel accumulator.
    ---------------------------------------------------------------------------
    u_tree : entity work.adder_tree16
        port map (
            clk     => clk,
            rst_n   => rst_n,
            d       => lane_acc,
            ch_last => ch_last,
            y       => pix_acc,
            y_valid => pix_valid
        );

end architecture harness;

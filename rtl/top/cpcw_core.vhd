-- SPDX-License-Identifier: CERN-OHL-S-2.0
--
-- cpcw_core - the CPWC system without the HPS hard macro.
--
-- This is the synthesised fabric: one 100 MHz domain, the LWH2F CSR file, the
-- autonomous cpcw_sequencer, the three production AXI3 F2S masters, the
-- 16-lane array, the RF ring, the row geometry/Hann tables and the post-DAS
-- Hilbert/envelope/log chain.  `cpcw_top` is only the Qsys/HPS wrapper around
-- it, which is what lets `sim/cpcw_top` drive the same RTL with BFMs instead
-- of the HPS hard macro.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

library work;
use work.cpcw_pkg.all;
use work.cpcw_defaults_pkg.all;

entity cpcw_core is
    port (
        clk_100 : in  std_logic;
        rst_n   : in  std_logic;          -- synchronised, active low

        -----------------------------------------------------------------------
        -- F2S_0: RF reader (read channel used, write channel idle)
        -----------------------------------------------------------------------
        f2s_0_araddr  : out std_logic_vector(31 downto 0);
        f2s_0_arlen   : out std_logic_vector(3 downto 0);
        f2s_0_arid    : out std_logic_vector(7 downto 0);
        f2s_0_arsize  : out std_logic_vector(2 downto 0);
        f2s_0_arburst : out std_logic_vector(1 downto 0);
        f2s_0_arlock  : out std_logic_vector(1 downto 0);
        f2s_0_arcache : out std_logic_vector(3 downto 0);
        f2s_0_arprot  : out std_logic_vector(2 downto 0);
        f2s_0_arvalid : out std_logic;
        f2s_0_arready : in  std_logic;
        f2s_0_rdata   : in  std_logic_vector(63 downto 0);
        f2s_0_rresp   : in  std_logic_vector(1 downto 0);
        f2s_0_rlast   : in  std_logic;
        f2s_0_rid     : in  std_logic_vector(7 downto 0);
        f2s_0_rvalid  : in  std_logic;
        f2s_0_rready  : out std_logic;
        f2s_0_awaddr  : out std_logic_vector(31 downto 0);
        f2s_0_awlen   : out std_logic_vector(3 downto 0);
        f2s_0_awid    : out std_logic_vector(7 downto 0);
        f2s_0_awsize  : out std_logic_vector(2 downto 0);
        f2s_0_awburst : out std_logic_vector(1 downto 0);
        f2s_0_awlock  : out std_logic_vector(1 downto 0);
        f2s_0_awcache : out std_logic_vector(3 downto 0);
        f2s_0_awprot  : out std_logic_vector(2 downto 0);
        f2s_0_awvalid : out std_logic;
        f2s_0_awready : in  std_logic;
        f2s_0_wdata   : out std_logic_vector(63 downto 0);
        f2s_0_wstrb   : out std_logic_vector(7 downto 0);
        f2s_0_wlast   : out std_logic;
        f2s_0_wvalid  : out std_logic;
        f2s_0_wready  : in  std_logic;
        f2s_0_wid     : out std_logic_vector(7 downto 0);
        f2s_0_bresp   : in  std_logic_vector(1 downto 0);
        f2s_0_bid     : in  std_logic_vector(7 downto 0);
        f2s_0_bvalid  : in  std_logic;
        f2s_0_bready  : out std_logic;

        -----------------------------------------------------------------------
        -- F2S_1: int32 accumulator reader
        -----------------------------------------------------------------------
        f2s_1_araddr  : out std_logic_vector(31 downto 0);
        f2s_1_arlen   : out std_logic_vector(3 downto 0);
        f2s_1_arid    : out std_logic_vector(7 downto 0);
        f2s_1_arsize  : out std_logic_vector(2 downto 0);
        f2s_1_arburst : out std_logic_vector(1 downto 0);
        f2s_1_arlock  : out std_logic_vector(1 downto 0);
        f2s_1_arcache : out std_logic_vector(3 downto 0);
        f2s_1_arprot  : out std_logic_vector(2 downto 0);
        f2s_1_arvalid : out std_logic;
        f2s_1_arready : in  std_logic;
        f2s_1_rdata   : in  std_logic_vector(63 downto 0);
        f2s_1_rresp   : in  std_logic_vector(1 downto 0);
        f2s_1_rlast   : in  std_logic;
        f2s_1_rid     : in  std_logic_vector(7 downto 0);
        f2s_1_rvalid  : in  std_logic;
        f2s_1_rready  : out std_logic;
        f2s_1_awaddr  : out std_logic_vector(31 downto 0);
        f2s_1_awlen   : out std_logic_vector(3 downto 0);
        f2s_1_awid    : out std_logic_vector(7 downto 0);
        f2s_1_awsize  : out std_logic_vector(2 downto 0);
        f2s_1_awburst : out std_logic_vector(1 downto 0);
        f2s_1_awlock  : out std_logic_vector(1 downto 0);
        f2s_1_awcache : out std_logic_vector(3 downto 0);
        f2s_1_awprot  : out std_logic_vector(2 downto 0);
        f2s_1_awvalid : out std_logic;
        f2s_1_awready : in  std_logic;
        f2s_1_wdata   : out std_logic_vector(63 downto 0);
        f2s_1_wstrb   : out std_logic_vector(7 downto 0);
        f2s_1_wlast   : out std_logic;
        f2s_1_wvalid  : out std_logic;
        f2s_1_wready  : in  std_logic;
        f2s_1_wid     : out std_logic_vector(7 downto 0);
        f2s_1_bresp   : in  std_logic_vector(1 downto 0);
        f2s_1_bid     : in  std_logic_vector(7 downto 0);
        f2s_1_bvalid  : in  std_logic;
        f2s_1_bready  : out std_logic;

        -----------------------------------------------------------------------
        -- F2S_2: dual-stream accumulator / pixel writer
        -----------------------------------------------------------------------
        f2s_2_araddr  : out std_logic_vector(31 downto 0);
        f2s_2_arlen   : out std_logic_vector(3 downto 0);
        f2s_2_arid    : out std_logic_vector(7 downto 0);
        f2s_2_arsize  : out std_logic_vector(2 downto 0);
        f2s_2_arburst : out std_logic_vector(1 downto 0);
        f2s_2_arlock  : out std_logic_vector(1 downto 0);
        f2s_2_arcache : out std_logic_vector(3 downto 0);
        f2s_2_arprot  : out std_logic_vector(2 downto 0);
        f2s_2_arvalid : out std_logic;
        f2s_2_arready : in  std_logic;
        f2s_2_rdata   : in  std_logic_vector(63 downto 0);
        f2s_2_rresp   : in  std_logic_vector(1 downto 0);
        f2s_2_rlast   : in  std_logic;
        f2s_2_rid     : in  std_logic_vector(7 downto 0);
        f2s_2_rvalid  : in  std_logic;
        f2s_2_rready  : out std_logic;
        f2s_2_awaddr  : out std_logic_vector(31 downto 0);
        f2s_2_awlen   : out std_logic_vector(3 downto 0);
        f2s_2_awid    : out std_logic_vector(7 downto 0);
        f2s_2_awsize  : out std_logic_vector(2 downto 0);
        f2s_2_awburst : out std_logic_vector(1 downto 0);
        f2s_2_awlock  : out std_logic_vector(1 downto 0);
        f2s_2_awcache : out std_logic_vector(3 downto 0);
        f2s_2_awprot  : out std_logic_vector(2 downto 0);
        f2s_2_awvalid : out std_logic;
        f2s_2_awready : in  std_logic;
        f2s_2_wdata   : out std_logic_vector(63 downto 0);
        f2s_2_wstrb   : out std_logic_vector(7 downto 0);
        f2s_2_wlast   : out std_logic;
        f2s_2_wvalid  : out std_logic;
        f2s_2_wready  : in  std_logic;
        f2s_2_wid     : out std_logic_vector(7 downto 0);
        f2s_2_bresp   : in  std_logic_vector(1 downto 0);
        f2s_2_bid     : in  std_logic_vector(7 downto 0);
        f2s_2_bvalid  : in  std_logic;
        f2s_2_bready  : out std_logic;

        -----------------------------------------------------------------------
        -- LWH2F AXI3 slave
        -----------------------------------------------------------------------
        lwh2f_awid    : in  std_logic_vector(11 downto 0);
        lwh2f_awaddr  : in  std_logic_vector(20 downto 0);
        lwh2f_awlen   : in  std_logic_vector(3 downto 0);
        lwh2f_awsize  : in  std_logic_vector(2 downto 0);
        lwh2f_awburst : in  std_logic_vector(1 downto 0);
        lwh2f_awlock  : in  std_logic_vector(1 downto 0);
        lwh2f_awcache : in  std_logic_vector(3 downto 0);
        lwh2f_awprot  : in  std_logic_vector(2 downto 0);
        lwh2f_awvalid : in  std_logic;
        lwh2f_awready : out std_logic;
        lwh2f_wid     : in  std_logic_vector(11 downto 0);
        lwh2f_wdata   : in  std_logic_vector(31 downto 0);
        lwh2f_wstrb   : in  std_logic_vector(3 downto 0);
        lwh2f_wlast   : in  std_logic;
        lwh2f_wvalid  : in  std_logic;
        lwh2f_wready  : out std_logic;
        lwh2f_bid     : out std_logic_vector(11 downto 0);
        lwh2f_bresp   : out std_logic_vector(1 downto 0);
        lwh2f_bvalid  : out std_logic;
        lwh2f_bready  : in  std_logic;
        lwh2f_arid    : in  std_logic_vector(11 downto 0);
        lwh2f_araddr  : in  std_logic_vector(20 downto 0);
        lwh2f_arlen   : in  std_logic_vector(3 downto 0);
        lwh2f_arsize  : in  std_logic_vector(2 downto 0);
        lwh2f_arburst : in  std_logic_vector(1 downto 0);
        lwh2f_arlock  : in  std_logic_vector(1 downto 0);
        lwh2f_arcache : in  std_logic_vector(3 downto 0);
        lwh2f_arprot  : in  std_logic_vector(2 downto 0);
        lwh2f_arvalid : in  std_logic;
        lwh2f_arready : out std_logic;
        lwh2f_rid     : out std_logic_vector(11 downto 0);
        lwh2f_rdata   : out std_logic_vector(31 downto 0);
        lwh2f_rresp   : out std_logic_vector(1 downto 0);
        lwh2f_rlast   : out std_logic;
        lwh2f_rvalid  : out std_logic;
        lwh2f_rready  : in  std_logic;

        -- f2h_irq0[0] -> GIC 72 (Core 1), f2h_irq0[1] -> GIC 73 (Core 0)
        irq0 : out std_logic;
        irq1 : out std_logic;

        -- Number of output rows (768 in production; a scaled cocotb run
        -- drives fewer).  Defaulted so cpcw_top need not mention it.
        cfg_rows : in unsigned(10 downto 0) := to_unsigned(C_ROW_DEPTH, 11);
        cfg_cols : in unsigned(8 downto 0) := to_unsigned(C_COL_WIDTH, 9);

        -- Observability for simulation and the board LEDs
        dbg_frame_seq  : out unsigned(15 downto 0);
        dbg_angle_seq  : out unsigned(2 downto 0);
        dbg_busy       : out std_logic;
        dbg_err        : out std_logic;
        dbg_seq_state  : out unsigned(4 downto 0);
        dbg_pix_l      : out unsigned(31 downto 0);
        dbg_pix_base   : out unsigned(31 downto 0);
        dbg_pix_en     : out std_logic;
        dbg_pix_row    : out unsigned(9 downto 0);
        dbg_pbuf_n     : out unsigned(5 downto 0);
        dbg_f2s0_busy  : out std_logic;
        dbg_f2s0_done  : out std_logic;
        dbg_f2s0_rows  : out unsigned(11 downto 0);
        dbg_fill_act   : out std_logic;
        dbg_fill_k     : out unsigned(8 downto 0);
        dbg_pix_all_done : out std_logic;
        dbg_pw_state   : out unsigned(1 downto 0);
        dbg_pix_fed    : out unsigned(5 downto 0);
        dbg_px_beats   : out unsigned(9 downto 0);
        dbg_env_pulses : out unsigned(15 downto 0);
        dbg_frame_peak : out unsigned(17 downto 0);
        dbg_override   : out std_logic;
        dbg_pcol       : out unsigned(7 downto 0);
        dbg_pacc       : out t_acc;
        dbg_rf_l       : out unsigned(31 downto 0);
        dbg_f2s0_base  : out unsigned(31 downto 0);
        dbg_pacc_min   : out signed(31 downto 0);
        dbg_pacc_max   : out signed(31 downto 0);
        dbg_init_done  : out std_logic
    );
end entity cpcw_core;

architecture rtl of cpcw_core is

    ---------------------------------------------------------------------------
    -- CSR outputs / inputs
    ---------------------------------------------------------------------------
    signal csr_enable, csr_start : std_logic;
    signal csr_soft_reset : std_logic;
    signal csr_npw    : unsigned(2 downto 0);
    signal csr_gain   : unsigned(4 downto 0);
    signal csr_debug  : std_logic;
    signal csr_pitch  : t_x_q6;
    signal csr_fnum   : t_two_fnum;
    signal csr_xp     : t_x_q6;
    signal csr_z      : t_z_q6;
    signal csr_invz   : t_inv_z;
    signal csr_tx     : t_tx_q6;
    signal dbg_ovr    : std_logic;
    signal csr_cos    : signed(23 downto 0);
    signal csr_sin    : signed(23 downto 0);
    signal csr_cos_all, csr_sin_all : t_q21_arr;
    -- Frame-start shadow of ANGLE_COS_SIN + LOG_MODE (ADR-0003 A4): 5 x 2 x
    -- 24 bits + 1 = 241 FFs.  A CSR write during a frame takes effect at the
    -- next frame_start, exactly like the pool registers.
    signal cos_sh, sin_sh : t_q21_arr := (others => (others => '0'));
    signal log_mode_sh    : std_logic := '0';
    signal cos_dp, sin_dp : signed(23 downto 0);
    signal csr_xfirst : t_x_arr;
    signal csr_logref : unsigned(17 downto 0);
    signal angle_sel  : unsigned(2 downto 0);

    signal csr_apod_we   : std_logic;
    signal csr_apod_lane : unsigned(3 downto 0);
    signal csr_apod_addr : unsigned(6 downto 0);
    signal csr_apod_data : t_apod;
    signal csr_geom_we   : std_logic;
    signal csr_geom_row  : unsigned(9 downto 0);
    signal csr_geom_sel  : unsigned(1 downto 0);
    signal csr_geom_data : std_logic_vector(31 downto 0);

    ---------------------------------------------------------------------------
    -- Sequencer
    ---------------------------------------------------------------------------
    signal seq_gain                  : unsigned(4 downto 0);
    signal seq_logref                : unsigned(17 downto 0);
    signal seq_xfirst                : t_x_arr;
    signal seq_pitch                 : t_x_q6;
    signal seq_fnum                  : t_two_fnum;
    signal post_fir_d                : std_logic := '0';
    signal seq_geom_row               : unsigned(9 downto 0);
    signal seq_geom                   : t_geom;
    signal seq_apod_we, seq_apod_all  : std_logic;
    signal seq_apod_addr              : unsigned(6 downto 0);
    signal seq_apod_data              : t_apod;
    signal seq_row_start              : std_logic;
    signal seq_xp_tx, seq_xp_das      : t_x_q6;
    signal seq_z_tx, seq_z_row        : t_z_q6;
    signal seq_invz                   : t_inv_z;
    signal seq_f2s0_start             : std_logic;
    signal seq_f2s0_base              : unsigned(31 downto 0);
    signal seq_f2s0_rows              : unsigned(11 downto 0);
    signal seq_f2s0_rmin, seq_f2s0_rmax : unsigned(16 downto 0);
    signal seq_fill_rst               : std_logic;
    signal seq_f2s1_start             : std_logic;
    signal seq_f2s1_base              : unsigned(31 downto 0);
    signal seq_f2s2_start             : std_logic;
    signal seq_f2s2_is_pixel          : std_logic;
    signal seq_f2s2_base              : unsigned(31 downto 0);
    signal seq_f2s2_bytes             : unsigned(19 downto 0);
    signal seq_f2s2_din               : std_logic_vector(63 downto 0);
    signal seq_f2s2_dbytes            : unsigned(3 downto 0);
    signal seq_f2s2_dvalid            : std_logic;
    signal seq_post_we, seq_post_fir : std_logic;
    signal seq_post_col               : unsigned(7 downto 0);
    signal seq_post_row               : unsigned(3 downto 0);
    signal seq_post_data              : t_hilb;
    signal seq_frame_start, seq_frame_done : std_logic;
    signal seq_frame_seq              : unsigned(15 downto 0);
    signal seq_angle_seq              : unsigned(2 downto 0);
    signal seq_busy, seq_err          : std_logic;
    signal seq_dbg_pcol               : unsigned(7 downto 0);

    ---------------------------------------------------------------------------
    -- DMA status
    ---------------------------------------------------------------------------
    signal f2s0_dout       : std_logic_vector(63 downto 0);
    signal f2s0_dout_valid : std_logic;
    signal f2s0_busy, f2s0_done, f2s0_err, f2s0_wm_err : std_logic;
    signal f2s0_row_ready  : std_logic;
    signal f2s0_axi_idle   : std_logic;
    signal f2s1_dout       : std_logic_vector(63 downto 0);
    signal f2s1_dout_valid : std_logic;
    signal f2s1_busy, f2s1_done, f2s1_err : std_logic;
    signal f2s1_axi_idle   : std_logic;
    signal f2s2_busy, f2s2_done, f2s2_err : std_logic;
    signal f2s2_din_ready  : std_logic;
    signal dma_clr         : std_logic;
    signal f2s0_count, f2s1_count, f2s2_count : unsigned(15 downto 0) := (others => '0');

    ---------------------------------------------------------------------------
    -- Datapath
    ---------------------------------------------------------------------------
    signal tx_q6_dp : t_tx_q6;
    signal das_xp, das_pitch : t_x_q6;
    signal das_z    : t_z_q6;
    signal das_invz : t_inv_z;
    signal das_tx : t_tx_q6;
    signal das_xfirst : t_x_arr;
    signal das_fnum : t_two_fnum;
    signal apod_ndx : t_ndx_arr;
    signal apod_rd  : t_apod_arr;
    signal rd_tap   : t_tap_arr;
    signal rd_ch    : t_charr;
    signal rd_a, rd_b : t_rf_arr;

    signal ring_wr_en   : std_logic := '0';
    signal ring_wr_k    : unsigned(8 downto 0) := (others => '0');
    signal ring_wr_ch   : unsigned(C_CHANNELS_AW-1 downto 0) := (others => '0');
    signal ring_wr_data : t_rf := (others => '0');
    signal fill_buf     : std_logic_vector(63 downto 0) := (others => '0');
    signal fill_cnt     : unsigned(1 downto 0) := (others => '0');
    signal fill_act     : std_logic := '0';
    signal fill_ch      : unsigned(C_CHANNELS_AW-1 downto 0) := (others => '0');
    signal fill_k       : unsigned(8 downto 0) := (others => '0');

    signal pixel_acc   : t_acc;
    signal pixel_valid : std_logic;

    signal lbuf_rd    : t_hilb_arr;
    signal lbuf_bypass: t_hilb;
    signal chain_din  : t_hilb_arr;
    signal rot_row_q  : unsigned(3 downto 0) := (others => '0');
    signal fir_i, fir_q : t_hilb;
    signal fir_valid  : std_logic;
    signal env_mag    : unsigned(17 downto 0);
    signal env_valid  : std_logic;
    signal pix_code   : unsigned(7 downto 0);
    signal pix_valid  : std_logic;

    signal pix_buf    : std_logic_vector(63 downto 0) := (others => '0');
    signal pix_cnt    : unsigned(2 downto 0) := (others => '0');
    signal px_beat    : std_logic_vector(63 downto 0) := (others => '0');
    signal px_valid   : std_logic := '0';

    signal frame_peak : unsigned(17 downto 0) := (others => '0');
    signal env_pulses : unsigned(15 downto 0) := (others => '0');

    signal apod_we_m   : std_logic;
    signal apod_all_m  : std_logic;
    signal apod_lane_m : unsigned(3 downto 0);
    signal apod_addr_m : unsigned(6 downto 0);
    signal apod_data_m : t_apod;

    signal csr_rf_pool, csr_acc_pool, csr_pix_pool : unsigned(31 downto 0);
    signal any_err : std_logic;

begin

    ---------------------------------------------------------------------------
    -- CSR
    ---------------------------------------------------------------------------
    u_csr : entity work.cpcw_csr
        port map (
            clk => clk_100, rst_n => rst_n,
            s_awid => lwh2f_awid, s_awaddr => lwh2f_awaddr(19 downto 0),
            s_awlen => lwh2f_awlen, s_awsize => lwh2f_awsize,
            s_awburst => lwh2f_awburst, s_awlock => lwh2f_awlock,
            s_awcache => lwh2f_awcache, s_awprot => lwh2f_awprot,
            s_awvalid => lwh2f_awvalid, s_awready => lwh2f_awready,
            s_wid => lwh2f_wid, s_wdata => lwh2f_wdata, s_wstrb => lwh2f_wstrb,
            s_wlast => lwh2f_wlast, s_wvalid => lwh2f_wvalid, s_wready => lwh2f_wready,
            s_bid => lwh2f_bid, s_bresp => lwh2f_bresp, s_bvalid => lwh2f_bvalid,
            s_bready => lwh2f_bready,
            s_arid => lwh2f_arid, s_araddr => lwh2f_araddr(19 downto 0),
            s_arlen => lwh2f_arlen, s_arsize => lwh2f_arsize,
            s_arburst => lwh2f_arburst, s_arlock => lwh2f_arlock,
            s_arcache => lwh2f_arcache, s_arprot => lwh2f_arprot,
            s_arvalid => lwh2f_arvalid, s_arready => lwh2f_arready,
            s_rid => lwh2f_rid, s_rdata => lwh2f_rdata, s_rresp => lwh2f_rresp,
            s_rlast => lwh2f_rlast, s_rvalid => lwh2f_rvalid, s_rready => lwh2f_rready,
            enable => csr_enable, start => csr_start, n_pw => csr_npw,
            gain_shift => csr_gain, debug_x2 => csr_debug,
            xp_q6 => csr_xp, z_q6 => csr_z, pitch_q6 => csr_pitch,
            two_fnum => csr_fnum, inv_z => csr_invz, tx_q6 => csr_tx,
            cos_q21 => csr_cos, sin_q21 => csr_sin,
            cos_all => csr_cos_all, sin_all => csr_sin_all,
            soft_reset => csr_soft_reset,
            x_first => csr_xfirst,
            log_ref => csr_logref, angle_sel => angle_sel,
            row_index => open, col_index => open,
            rf_pool => csr_rf_pool, acc_pool => csr_acc_pool,
            pix_pool => csr_pix_pool,
            apod_we => csr_apod_we, apod_lane => csr_apod_lane,
            apod_addr => csr_apod_addr, apod_data => csr_apod_data,
            geom_we => csr_geom_we, geom_row => csr_geom_row,
            geom_sel => csr_geom_sel, geom_data => csr_geom_data,
            f2s0_go => open, f2s0_base => open, f2s0_beats => open,
            f2s1_go => open, f2s1_base => open, f2s1_beats => open,
            f2s2_go => open, f2s2_base => open, f2s2_beats => open,
            f2s0_done => f2s0_done, f2s1_done => f2s1_done, f2s2_done => f2s2_done,
            any_err => any_err,
            f2s0_busy => f2s0_busy, f2s1_busy => f2s1_busy, f2s2_busy => f2s2_busy,
            f2s0_count => f2s0_count, f2s1_count => f2s1_count, f2s2_count => f2s2_count,
            frame_peak => frame_peak,
            frame_done => seq_frame_done,
            frame_seq => seq_frame_seq,
            angle_seq => seq_angle_seq,
            seq_busy => seq_busy,
            debug_override => dbg_ovr,
            irq0 => irq0, irq1 => irq1
        );

    ---------------------------------------------------------------------------
    -- The autonomous frame engine
    ---------------------------------------------------------------------------
    u_seq : entity work.cpcw_sequencer
        port map (
            clk => clk_100, rst_n => rst_n,
            enable => csr_enable, start => csr_start,
            soft_reset => csr_soft_reset,
            n_pw => csr_npw, gain_shift => csr_gain, log_ref => csr_logref,
            x_first => csr_xfirst, pitch_q6 => csr_pitch, two_fnum => csr_fnum,
            rf_pool => csr_rf_pool, acc_pool => csr_acc_pool, pix_pool => csr_pix_pool,
            angle_sel => angle_sel, cos_q21 => csr_cos, sin_q21 => csr_sin,
            gain_lat => seq_gain, log_ref_lat => seq_logref,
            x_first_lat => seq_xfirst, pitch_lat => seq_pitch,
            two_fnum_lat => seq_fnum,
            rows_cfg => cfg_rows, cols_cfg => cfg_cols,
            geom_rd_row => seq_geom_row, geom_rd => seq_geom,
            apod_we => seq_apod_we, apod_all => seq_apod_all,
            apod_lane => open, apod_addr => seq_apod_addr, apod_data => seq_apod_data,
            row_start => seq_row_start,
            xp_tx => seq_xp_tx, xp_das => seq_xp_das,
            z_tx => seq_z_tx, z_row => seq_z_row, inv_z_row => seq_invz,
            pixel_acc => pixel_acc, pixel_valid => pixel_valid,
            f2s0_start => seq_f2s0_start, f2s0_base => seq_f2s0_base,
            f2s0_rows => seq_f2s0_rows,
            f2s0_row_min => seq_f2s0_rmin, f2s0_row_max => seq_f2s0_rmax,
            f2s0_row_ready => f2s0_row_ready, f2s0_done => f2s0_done,
            f2s0_busy => f2s0_busy,
            f2s0_axi_idle => f2s0_axi_idle,
            f2s0_err => f2s0_err or f2s0_wm_err, fill_rst => seq_fill_rst,
            f2s1_start => seq_f2s1_start, f2s1_base => seq_f2s1_base,
            f2s1_dout => f2s1_dout, f2s1_dvalid => f2s1_dout_valid,
            f2s1_done => f2s1_done, f2s1_busy => f2s1_busy,
            f2s1_axi_idle => f2s1_axi_idle, f2s1_err => f2s1_err,
            dma_clr => dma_clr,
            f2s2_start => seq_f2s2_start, f2s2_is_pixel => seq_f2s2_is_pixel,
            f2s2_base => seq_f2s2_base, f2s2_bytes => seq_f2s2_bytes,
            f2s2_din => seq_f2s2_din, f2s2_dbytes => seq_f2s2_dbytes,
            f2s2_dvalid => seq_f2s2_dvalid, f2s2_dready => f2s2_din_ready,
            f2s2_done => f2s2_done, f2s2_busy => f2s2_busy,
            f2s2_err => f2s2_err,
            post_we => seq_post_we, post_fir_en => seq_post_fir,
            post_col => seq_post_col, post_row => seq_post_row,
            post_data => seq_post_data,
            px_beat => px_beat, px_valid => px_valid,
            frame_start => seq_frame_start, frame_done => seq_frame_done,
            frame_seq => seq_frame_seq, angle_seq => seq_angle_seq,
            busy => seq_busy, err => seq_err,
            dbg_state => dbg_seq_state,
            dbg_pix_l => dbg_pix_l, dbg_pix_base => dbg_pix_base,
            dbg_pix_en => dbg_pix_en, dbg_pix_row => dbg_pix_row,
            dbg_pbuf_n => dbg_pbuf_n, dbg_pix_all => dbg_pix_all_done,
            dbg_pw_state => dbg_pw_state, dbg_pix_fed => dbg_pix_fed,
            dbg_px_beats => dbg_px_beats, dbg_pcol => seq_dbg_pcol,
            dbg_rf_l => dbg_rf_l, dbg_f2s0_base => dbg_f2s0_base,
            dbg_pacc_min => dbg_pacc_min, dbg_pacc_max => dbg_pacc_max
        );

    any_err <= f2s0_err or f2s1_err or f2s2_err or f2s0_wm_err or seq_err;

    ---------------------------------------------------------------------------
    -- Frame-start shadow of ANGLE_COS_SIN and LOG_MODE (ADR-0003 A4).
    --
    -- The CSR keeps the live registers; the datapath reads this copy, latched
    -- on the arm pulse with the pools.  A mid-frame write therefore cannot
    -- steer the rows still to come, which is the whole point: rows already
    -- computed used the old coefficients.  5 x 2 x 24 + 1 = 241 FFs.
    ---------------------------------------------------------------------------
    process (clk_100)
    begin
        if rising_edge(clk_100) then
            if seq_frame_start = '1' then
                cos_sh      <= csr_cos_all;
                sin_sh      <= csr_sin_all;
                log_mode_sh <= csr_debug;
            end if;
        end if;
    end process;

    -- Defensive index clamp: the sequencer's npw_l is clamped to <= 5 so
    -- angle_sel is 0..4, but a regression that let it reach 5 would index past
    -- the table.  Costs one comparator and one mux entry.
    cos_dp <= cos_sh(to_integer(angle_sel)) when angle_sel <= 4 else cos_sh(4);
    sin_dp <= sin_sh(to_integer(angle_sel)) when angle_sel <= 4 else sin_sh(4);

    ---------------------------------------------------------------------------
    -- Row geometry table + apodisation shadow LUT.  The sequencer owns the
    -- read port and the row-rate refresh; the 0x100+ CSR write ports remain a
    -- live override for PICMUS and for cocotb fixtures.
    ---------------------------------------------------------------------------
    u_geom : entity work.row_geom_table
        port map (
            clk => clk_100,
            wr_en => csr_geom_we, wr_row => csr_geom_row,
            wr_sel => csr_geom_sel, wr_data => csr_geom_data,
            rd_row => seq_geom_row, rd_geom => seq_geom
        );

    apod_we_m   <= seq_apod_we or csr_apod_we;
    apod_all_m  <= seq_apod_we;
    apod_lane_m <= csr_apod_lane;
    apod_addr_m <= seq_apod_addr when seq_apod_we = '1' else csr_apod_addr;
    apod_data_m <= seq_apod_data when seq_apod_we = '1' else csr_apod_data;

    u_apod : entity work.row_apod_lut
        port map (
            clk => clk_100,
            wr_en => apod_we_m, wr_all => apod_all_m, wr_lane => apod_lane_m,
            wr_addr => apod_addr_m, wr_data => apod_data_m,
            rd_addr => apod_ndx, rd_data => apod_rd
        );

    ---------------------------------------------------------------------------
    -- Static 0x100+ override.  Writing any debug register switches the lane
    -- geometry back to the CSR-held values (PICMUS 20.832 MHz or a cocotb
    -- probe); SOFT_RESET clears the override and returns to the row engine.
    ---------------------------------------------------------------------------
    das_xp     <= csr_xp     when dbg_ovr = '1' else seq_xp_das;
    das_z      <= csr_z      when dbg_ovr = '1' else seq_z_row;
    das_invz   <= csr_invz   when dbg_ovr = '1' else seq_invz;
    das_pitch  <= csr_pitch  when dbg_ovr = '1' else seq_pitch;
    das_xfirst <= csr_xfirst when dbg_ovr = '1' else seq_xfirst;
    das_fnum   <= csr_fnum   when dbg_ovr = '1' else seq_fnum;
    das_tx     <= csr_tx     when dbg_ovr = '1' else tx_q6_dp;

    ---------------------------------------------------------------------------
    -- Transmit leg and 16-lane array
    ---------------------------------------------------------------------------
    u_steer : entity work.tx_steer
        port map (
            clk => clk_100, rst_n => rst_n,
            z_q6 => seq_z_tx, xp_q6 => seq_xp_tx, xc_q6 => to_signed(0, 16),
            cos_q21 => cos_dp, sin_q21 => sin_dp,
            tx_q6 => tx_q6_dp
        );

    u_array : entity work.das_array
        port map (
            clk => clk_100, rst_n => rst_n,
            row_start => seq_row_start, use_elem_rom => not dbg_ovr,
            xp_q6 => das_xp, z_q6 => das_z, pitch_q6 => das_pitch,
            x_first => das_xfirst, inv_z => das_invz, two_fnum => das_fnum,
            tx_q6 => das_tx,
            rd_tap => rd_tap, rd_ch => rd_ch, rd_a => rd_a, rd_b => rd_b,
            apod_ndx => apod_ndx, apod_data => apod_rd,
            pixel_acc => pixel_acc, pixel_valid => pixel_valid
        );

    u_ring : entity work.rf_ring
        port map (
            clk => clk_100,
            wr_en => ring_wr_en, wr_k => ring_wr_k, wr_ch => ring_wr_ch,
            wr_data => ring_wr_data,
            rd_tap => rd_tap, rd_ch => rd_ch, rd_a => rd_a, rd_b => rd_b
        );

    ---------------------------------------------------------------------------
    -- F2S_0 RF reader
    ---------------------------------------------------------------------------
    u_f2s0 : entity work.axi3_dma_read
        generic map (c_addr_bits => 32, c_id_bits => 8, c_row_shift => 8)
        port map (
            clk => clk_100, rst_n => rst_n,
            start => seq_f2s0_start, base_addr => seq_f2s0_base,
            n_rows => seq_f2s0_rows,
            row_min => seq_f2s0_rmin, row_max => seq_f2s0_rmax,
            m_araddr => f2s_0_araddr, m_arlen => f2s_0_arlen,
            m_arid => f2s_0_arid, m_arsize => f2s_0_arsize,
            m_arburst => f2s_0_arburst, m_arlock => f2s_0_arlock,
            m_arcache => f2s_0_arcache, m_arprot => f2s_0_arprot,
            m_arvalid => f2s_0_arvalid, m_arready => f2s_0_arready,
            m_rdata => f2s_0_rdata, m_rresp => f2s_0_rresp,
            m_rlast => f2s_0_rlast, m_rid => f2s_0_rid,
            m_rvalid => f2s_0_rvalid, m_rready => f2s_0_rready,
            dout => f2s0_dout, dout_valid => f2s0_dout_valid,
            dout_ready => not fill_act,
            write_k => open, k_valid => open, row_ready => f2s0_row_ready,
            wm_block => open, wm_err => f2s0_wm_err,
            busy => f2s0_busy, axi_idle => f2s0_axi_idle,
            clr => dma_clr, done => f2s0_done, err => f2s0_err
        );

    f2s_0_awaddr  <= (others => '0');
    f2s_0_awlen   <= (others => '0');
    f2s_0_awid    <= (others => '0');
    f2s_0_awsize  <= "011";
    f2s_0_awburst <= "01";
    f2s_0_awlock  <= "00";
    f2s_0_awcache <= (others => '0');
    f2s_0_awprot  <= (others => '0');
    f2s_0_awvalid <= '0';
    f2s_0_wdata   <= (others => '0');
    f2s_0_wstrb   <= (others => '0');
    f2s_0_wlast   <= '0';
    f2s_0_wvalid  <= '0';
    f2s_0_wid     <= (others => '0');
    f2s_0_bready  <= '1';

    ---------------------------------------------------------------------------
    -- F2S_1 accumulator reader: one 1 KiB row per command
    ---------------------------------------------------------------------------
    u_f2s1 : entity work.axi3_dma_read
        generic map (c_addr_bits => 32, c_id_bits => 8, c_row_shift => 10)
        port map (
            clk => clk_100, rst_n => rst_n,
            start => seq_f2s1_start, base_addr => seq_f2s1_base,
            n_rows => to_unsigned(1, 12),
            row_min => to_unsigned(0, 17), row_max => to_unsigned(0, 17),
            m_araddr => f2s_1_araddr, m_arlen => f2s_1_arlen,
            m_arid => f2s_1_arid, m_arsize => f2s_1_arsize,
            m_arburst => f2s_1_arburst, m_arlock => f2s_1_arlock,
            m_arcache => f2s_1_arcache, m_arprot => f2s_1_arprot,
            m_arvalid => f2s_1_arvalid, m_arready => f2s_1_arready,
            m_rdata => f2s_1_rdata, m_rresp => f2s_1_rresp,
            m_rlast => f2s_1_rlast, m_rid => f2s_1_rid,
            m_rvalid => f2s_1_rvalid, m_rready => f2s_1_rready,
            dout => f2s1_dout, dout_valid => f2s1_dout_valid, dout_ready => '1',
            write_k => open, k_valid => open, row_ready => open,
            wm_block => open, wm_err => open,
            busy => f2s1_busy, axi_idle => f2s1_axi_idle,
            clr => dma_clr, done => f2s1_done, err => f2s1_err
        );

    f2s_1_awaddr  <= (others => '0');
    f2s_1_awlen   <= (others => '0');
    f2s_1_awid    <= (others => '0');
    f2s_1_awsize  <= "011";
    f2s_1_awburst <= "01";
    f2s_1_awlock  <= "00";
    f2s_1_awcache <= (others => '0');
    f2s_1_awprot  <= (others => '0');
    f2s_1_awvalid <= '0';
    f2s_1_wdata   <= (others => '0');
    f2s_1_wstrb   <= (others => '0');
    f2s_1_wlast   <= '0';
    f2s_1_wvalid  <= '0';
    f2s_1_wid     <= (others => '0');
    f2s_1_bready  <= '1';

    ---------------------------------------------------------------------------
    -- F2S_2 dual-stream writer
    ---------------------------------------------------------------------------
    u_f2s2 : entity work.axi3_dma_write
        generic map (c_addr_bits => 32, c_id_bits => 8)
        port map (
            clk => clk_100, rst_n => rst_n,
            start => seq_f2s2_start, is_pixel => seq_f2s2_is_pixel,
            base_addr => seq_f2s2_base, n_bytes => seq_f2s2_bytes,
            din => seq_f2s2_din, din_bytes => seq_f2s2_dbytes,
            din_valid => seq_f2s2_dvalid, din_ready => f2s2_din_ready,
            m_awaddr => f2s_2_awaddr, m_awlen => f2s_2_awlen,
            m_awid => f2s_2_awid, m_awsize => f2s_2_awsize,
            m_awburst => f2s_2_awburst, m_awlock => f2s_2_awlock,
            m_awcache => f2s_2_awcache, m_awprot => f2s_2_awprot,
            m_awvalid => f2s_2_awvalid, m_awready => f2s_2_awready,
            m_wdata => f2s_2_wdata, m_wstrb => f2s_2_wstrb,
            m_wlast => f2s_2_wlast, m_wvalid => f2s_2_wvalid,
            m_wready => f2s_2_wready, m_wid => f2s_2_wid,
            m_bresp => f2s_2_bresp, m_bid => f2s_2_bid,
            m_bvalid => f2s_2_bvalid, m_bready => f2s_2_bready,
            busy => f2s2_busy, done => f2s2_done,
            frame_done => open, acc_drained => open,
            clr => dma_clr, err => f2s2_err
        );

    f2s_2_araddr  <= (others => '0');
    f2s_2_arlen   <= (others => '0');
    f2s_2_arid    <= (others => '0');
    f2s_2_arsize  <= "011";
    f2s_2_arburst <= "01";
    f2s_2_arlock  <= "00";
    f2s_2_arcache <= (others => '0');
    f2s_2_arprot  <= (others => '0');
    f2s_2_arvalid <= '0';
    f2s_2_rready  <= '1';

    ---------------------------------------------------------------------------
    -- Ring fill: one int16 per clock, four from each 64-bit beat.
    -- fill_rst restarts the ring at sample 0 for every angle.
    ---------------------------------------------------------------------------
    process (clk_100)
    begin
        if rising_edge(clk_100) then
            if rst_n = '0' then
                fill_act    <= '0';
                fill_cnt    <= (others => '0');
                fill_ch     <= (others => '0');
                fill_k      <= (others => '0');
                ring_wr_en  <= '0';
                ring_wr_ch  <= (others => '0');
                ring_wr_data<= (others => '0');
                ring_wr_k   <= (others => '0');
            elsif seq_fill_rst = '1' then
                fill_act    <= '0';
                fill_cnt    <= (others => '0');
                fill_ch     <= (others => '0');
                fill_k      <= (others => '0');
                ring_wr_en  <= '0';
            else
                ring_wr_k <= fill_k;
                if fill_act = '0' then
                    ring_wr_en <= '0';
                    if f2s0_dout_valid = '1' then
                        fill_buf <= f2s0_dout;
                        fill_cnt <= (others => '0');
                        fill_act <= '1';
                    end if;
                else
                    ring_wr_en <= '1';
                    case fill_cnt is
                        when "00"   => ring_wr_data <= signed(fill_buf(15 downto 0));
                        when "01"   => ring_wr_data <= signed(fill_buf(31 downto 16));
                        when "10"   => ring_wr_data <= signed(fill_buf(47 downto 32));
                        when others => ring_wr_data <= signed(fill_buf(63 downto 48));
                    end case;
                    ring_wr_ch <= fill_ch + resize(fill_cnt, C_CHANNELS_AW);
                    if fill_cnt = 3 then
                        fill_cnt <= (others => '0');
                        fill_act <= '0';
                        -- One 256 B row is 128 channels = 32 beats.  Advance
                        -- the sample index only when the channel counter
                        -- wraps; incrementing per beat scrambles the ring by
                        -- 32x and leaves channels 0..3 zero.
                        if fill_ch = C_CHANNELS - 4 then
                            fill_ch <= (others => '0');
                            fill_k  <= fill_k + 1;
                        else
                            fill_ch <= fill_ch + 4;
                        end if;
                    else
                        fill_cnt <= fill_cnt + 1;
                    end if;
                end if;
            end if;
        end if;
    end process;

    ---------------------------------------------------------------------------
    -- Post-DAS: line buffer -> bank rotation -> Hilbert -> envelope -> log2 ->
    -- uint8 packer.  The rotation follows sim/hilbert_log: din(0) is the
    -- just-written centre sample (bypass), din(j) is bank (rot_row-j) mod 16.
    ---------------------------------------------------------------------------
    process (clk_100)
    begin
        if rising_edge(clk_100) then
            if seq_post_we = '1' then
                rot_row_q <= seq_post_row;
            end if;
            -- The line buffer writes and the bypass register update on the
            -- same edge, so the Hilbert window is complete in the cycle
            -- *after* the write.  Delay the valid to match (tb_hilbert_log's
            -- chain_valid convention).
            post_fir_d <= seq_post_fir;
        end if;
    end process;

    process (all)
        variable b : natural;
    begin
        chain_din(0) <= lbuf_bypass;
        for j in 1 to C_HILB_ROWS-1 loop
            b := (to_integer(rot_row_q) - j) mod C_HILB_ROWS;
            chain_din(j) <= lbuf_rd(b);
        end loop;
    end process;

    u_lbuf : entity work.hilbert_linebuf
        port map (
            clk => clk_100,
            wr_en => seq_post_we,
            wr_row => seq_post_row, wr_col => seq_post_col,
            wr_data => seq_post_data,
            rd_col => seq_post_col, rd_data => lbuf_rd, bypass => lbuf_bypass
        );

    u_fir : entity work.hilbert_fir
        port map (
            clk => clk_100, rst_n => rst_n,
            din => chain_din,
            valid => post_fir_d,
            i_out => fir_i, q_out => fir_q, q_valid => fir_valid
        );

    u_env : entity work.envelope
        port map (
            clk => clk_100, rst_n => rst_n,
            i_in => fir_i, q_in => fir_q, valid_in => fir_valid,
            gain_shift => seq_gain,
            mag => env_mag, mag_valid => env_valid
        );

    u_log : entity work.log2_lut
        generic map (C_REF_BITS => 18, C_REF_IS_RAW => true)
        port map (
            clk => clk_100, rst_n => rst_n,
            mag => env_mag, valid_in => env_valid,
            ref_log2 => seq_logref, debug_x2 => log_mode_sh,
            pixel => pix_code, pix_valid => pix_valid
        );

    ---------------------------------------------------------------------------
    -- Pixel packer: column 0 in the least-significant byte of the 64-bit beat.
    ---------------------------------------------------------------------------
    process (clk_100)
    begin
        if rising_edge(clk_100) then
            if rst_n = '0' or seq_frame_start = '1' then
                pix_buf  <= (others => '0');
                pix_cnt  <= (others => '0');
                px_beat  <= (others => '0');
                px_valid <= '0';
            else
                px_valid <= '0';
                if pix_valid = '1' then
                    -- Byte 0 is column 0: little-endian memory order.
                    if pix_cnt = 7 then
                        pix_cnt  <= (others => '0');
                        px_beat  <= std_logic_vector(pix_code) & pix_buf(55 downto 0);
                        px_valid <= '1';
                        pix_buf  <= (others => '0');
                    else
                        pix_buf(8*to_integer(pix_cnt)+7 downto 8*to_integer(pix_cnt))
                            <= std_logic_vector(pix_code);
                        pix_cnt <= pix_cnt + 1;
                    end if;
                end if;
            end if;
        end if;
    end process;

    ---------------------------------------------------------------------------
    -- Per-frame envelope peak.  Reset at frame start and updated on the final
    -- angle's envelope stream; valid well before FRAME_DONE.
    ---------------------------------------------------------------------------
    process (clk_100)
    begin
        if rising_edge(clk_100) then
            if rst_n = '0' or seq_frame_start = '1' then
                frame_peak <= (others => '0');
            elsif env_valid = '1' then
                env_pulses <= env_pulses + 1;
                if env_mag > frame_peak then
                    frame_peak <= env_mag;
                end if;
            end if;
        end if;
    end process;

    ---------------------------------------------------------------------------
    -- Counters and debug
    ---------------------------------------------------------------------------
    process (clk_100)
    begin
        if rising_edge(clk_100) then
            if f2s0_dout_valid = '1' then
                f2s0_count <= f2s0_count + 1;
            end if;
            if f2s1_dout_valid = '1' then
                f2s1_count <= f2s1_count + 1;
            end if;
            if f2s2_done = '1' then
                f2s2_count <= f2s2_count + 1;
            end if;
        end if;
    end process;

    dbg_frame_seq <= seq_frame_seq;
    dbg_angle_seq <= seq_angle_seq;
    dbg_busy      <= seq_busy;
    dbg_err       <= any_err;
    dbg_f2s0_busy <= f2s0_busy;
    dbg_f2s0_done <= f2s0_done;
    dbg_f2s0_rows <= seq_f2s0_rows;
    dbg_fill_act  <= fill_act;
    dbg_fill_k    <= fill_k;
    dbg_env_pulses <= env_pulses;
    dbg_frame_peak <= frame_peak;
    dbg_override <= dbg_ovr;
    dbg_init_done <= '1';
    dbg_pcol <= seq_dbg_pcol;
    dbg_pacc <= pixel_acc;

end architecture rtl;

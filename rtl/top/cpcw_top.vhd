-- SPDX-License-Identifier: CERN-OHL-S-2.0
--
-- cpcw_top - the fabrication-fit top level for the CPWC beamformer.
--
-- This is the *pre-RTL Quartus fit gate* (Plan 3.5): the full 16-lane datapath
-- skeleton, wired between the HPS lightweight CSR window and the three
-- FPGA-to-SDRAM AXI3 masters, with every arithmetic, memory and delay resource
-- the architecture claims instantiated for real. It is not yet a verified
-- beamformer -- the ring fill, the line-buffer flush and the accumulator
-- read-modify-write are stubs -- but it is the right *shape* and the right
-- *size*, which is what decides whether the A4 can carry it at 100 MHz.
--
-- Structure:
--
--   hps_subsys        Qsys: 50->100 MHz PLL, HPS with 3 x 64-bit AXI3 F2S,
--                     LWH2F CSR window, f2h_irq0/1, DDR3 on dedicated pins
--   cpcw_csr          LWH2F register file + W1C interrupt sources
--   tx_steer          two shared 18x25 multipliers (z*cos, dx*sin)
--   das_array         16 lanes, each 5 multipliers + 18-clock sqrt, plus the
--                     16-to-1 tree and the 8-contribution pixel accumulator
--   rf_ring           128 M10K Odd/Even int16 ring, 16 lanes x 8 channels
--   row_apod_lut      16 M10K shadow LUTs, 128 x 16 bit per lane
--   row_geom_table    768 x 80 bit, 6 M10K
--   hilbert_linebuf   16 x 256 x 32 bit, 16 M10K
--   hilbert_fir       4 antisymmetric-pair multipliers (was 8)
--   envelope          I^2 + Q^2 + 37->18 sqrt (1 DSP block)
--   log2_lut          64-segment piecewise-linear compressor
--   axi3_read_engine  x2 (F2S_0 RF, F2S_1 accumulator)
--   axi3_write_engine x1 (F2S_2 accumulator/pixel, BVALID barrier)
--
-- Clocking: one 100 MHz domain (clk_100). The HPS bridge ports and every
-- datapath register are on it; the only other clock is the 50 MHz board
-- oscillator inside the Qsys PLL. No gated clocks, no second datapath clock
-- (AGENTS.md invariant 1).
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

library work;
use work.cpcw_pkg.all;

entity cpcw_top is
    port (
        FPGA_CLK1_50 : in    std_logic;         -- 50 MHz, PIN_V11, bank 3B
        KEY0         : in    std_logic;         -- active-low, PIN_AH17
        LED          : out   std_logic_vector(7 downto 0);

        -- HPS DDR3: dedicated HPS pins in bank 6, placed by the fitter from
        -- the EMIF pin-assignment script; never assigned in the .qsf
        -- (docs/board/README.md, "Pin and IO notes").
        HPS_DDR3_ADDR    : out   std_logic_vector(14 downto 0);
        HPS_DDR3_BA      : out   std_logic_vector(2 downto 0);
        HPS_DDR3_CK_P    : out   std_logic;
        HPS_DDR3_CK_N    : out   std_logic;
        HPS_DDR3_CKE     : out   std_logic;
        HPS_DDR3_CS_N    : out   std_logic;
        HPS_DDR3_RAS_N   : out   std_logic;
        HPS_DDR3_CAS_N   : out   std_logic;
        HPS_DDR3_WE_N    : out   std_logic;
        HPS_DDR3_RESET_N : out   std_logic;
        HPS_DDR3_DQ      : inout std_logic_vector(31 downto 0);
        HPS_DDR3_DQS_P   : inout std_logic_vector(3 downto 0);
        HPS_DDR3_DQS_N   : inout std_logic_vector(3 downto 0);
        HPS_DDR3_ODT     : out   std_logic;
        HPS_DDR3_DM      : out   std_logic_vector(3 downto 0);
        HPS_DDR3_RZQ     : in    std_logic;

        -- HPS peripheral I/O: dedicated HPS pins in bank 7, muxed by the
        -- preloader from hps_isw_handoff. They appear in the netlist because
        -- the fitter requires every HPS atom port to reach a top-level pin, and
        -- they need no .qsf location assignment (docs/board/README.md).
        HPS_ENET_GTX_CLK  : out   std_logic;                      -- RGMII TX clock
        HPS_ENET_TX_DATA  : out   std_logic_vector(3 downto 0);
        HPS_ENET_TX_EN    : out   std_logic;
        HPS_ENET_RX_CLK   : in    std_logic;
        HPS_ENET_RX_DATA  : in    std_logic_vector(3 downto 0);
        HPS_ENET_RX_DV    : in    std_logic;
        HPS_ENET_MDIO     : inout std_logic;
        HPS_ENET_MDC      : out   std_logic;
        HPS_SD_CLK        : out   std_logic;
        HPS_SD_CMD        : inout std_logic;
        HPS_SD_DATA       : inout std_logic_vector(3 downto 0);
        HPS_UART_RX       : in    std_logic;
        HPS_UART_TX       : out   std_logic
    );
end entity cpcw_top;

architecture rtl of cpcw_top is

    ---------------------------------------------------------------------------
    -- Qsys system ports (names match hps_subsys.vhd exactly).
    ---------------------------------------------------------------------------
    signal clk_100_clk        : std_logic;
    signal clk_50_pin_clk     : std_logic;
    signal pll_locked_export  : std_logic;
    signal rst_50_pin_reset_n : std_logic;
    signal h2f_reset_reset_n  : std_logic;

    signal f2h_irq0_irq : std_logic_vector(31 downto 0);
    signal f2h_irq1_irq : std_logic_vector(31 downto 0);

    signal f2s_0_araddr  : std_logic_vector(31 downto 0);
    signal f2s_0_arlen   : std_logic_vector(3 downto 0);
    signal f2s_0_arid    : std_logic_vector(7 downto 0);
    signal f2s_0_arsize  : std_logic_vector(2 downto 0);
    signal f2s_0_arburst : std_logic_vector(1 downto 0);
    signal f2s_0_arlock  : std_logic_vector(1 downto 0);
    signal f2s_0_arcache : std_logic_vector(3 downto 0);
    signal f2s_0_arprot  : std_logic_vector(2 downto 0);
    signal f2s_0_arvalid : std_logic;
    signal f2s_0_awaddr  : std_logic_vector(31 downto 0);
    signal f2s_0_awlen   : std_logic_vector(3 downto 0);
    signal f2s_0_awid    : std_logic_vector(7 downto 0);
    signal f2s_0_awsize  : std_logic_vector(2 downto 0);
    signal f2s_0_awburst : std_logic_vector(1 downto 0);
    signal f2s_0_awlock  : std_logic_vector(1 downto 0);
    signal f2s_0_awcache : std_logic_vector(3 downto 0);
    signal f2s_0_awprot  : std_logic_vector(2 downto 0);
    signal f2s_0_awvalid : std_logic;
    signal f2s_0_bresp   : std_logic_vector(1 downto 0);
    signal f2s_0_bid     : std_logic_vector(7 downto 0);
    signal f2s_0_bvalid  : std_logic;
    signal f2s_0_bready  : std_logic;
    signal f2s_0_arready : std_logic;
    signal f2s_0_awready : std_logic;
    signal f2s_0_rready  : std_logic;
    signal f2s_0_rdata   : std_logic_vector(63 downto 0);
    signal f2s_0_rresp   : std_logic_vector(1 downto 0);
    signal f2s_0_rlast   : std_logic;
    signal f2s_0_rid     : std_logic_vector(7 downto 0);
    signal f2s_0_rvalid  : std_logic;
    signal f2s_0_wlast   : std_logic;
    signal f2s_0_wvalid  : std_logic;
    signal f2s_0_wdata   : std_logic_vector(63 downto 0);
    signal f2s_0_wstrb   : std_logic_vector(7 downto 0);
    signal f2s_0_wready  : std_logic;
    signal f2s_0_wid     : std_logic_vector(7 downto 0);

    signal f2s_1_araddr  : std_logic_vector(31 downto 0);
    signal f2s_1_arlen   : std_logic_vector(3 downto 0);
    signal f2s_1_arid    : std_logic_vector(7 downto 0);
    signal f2s_1_arsize  : std_logic_vector(2 downto 0);
    signal f2s_1_arburst : std_logic_vector(1 downto 0);
    signal f2s_1_arlock  : std_logic_vector(1 downto 0);
    signal f2s_1_arcache : std_logic_vector(3 downto 0);
    signal f2s_1_arprot  : std_logic_vector(2 downto 0);
    signal f2s_1_arvalid : std_logic;
    signal f2s_1_awaddr  : std_logic_vector(31 downto 0);
    signal f2s_1_awlen   : std_logic_vector(3 downto 0);
    signal f2s_1_awid    : std_logic_vector(7 downto 0);
    signal f2s_1_awsize  : std_logic_vector(2 downto 0);
    signal f2s_1_awburst : std_logic_vector(1 downto 0);
    signal f2s_1_awlock  : std_logic_vector(1 downto 0);
    signal f2s_1_awcache : std_logic_vector(3 downto 0);
    signal f2s_1_awprot  : std_logic_vector(2 downto 0);
    signal f2s_1_awvalid : std_logic;
    signal f2s_1_bresp   : std_logic_vector(1 downto 0);
    signal f2s_1_bid     : std_logic_vector(7 downto 0);
    signal f2s_1_bvalid  : std_logic;
    signal f2s_1_bready  : std_logic;
    signal f2s_1_arready : std_logic;
    signal f2s_1_awready : std_logic;
    signal f2s_1_rready  : std_logic;
    signal f2s_1_rdata   : std_logic_vector(63 downto 0);
    signal f2s_1_rresp   : std_logic_vector(1 downto 0);
    signal f2s_1_rlast   : std_logic;
    signal f2s_1_rid     : std_logic_vector(7 downto 0);
    signal f2s_1_rvalid  : std_logic;
    signal f2s_1_wlast   : std_logic;
    signal f2s_1_wvalid  : std_logic;
    signal f2s_1_wdata   : std_logic_vector(63 downto 0);
    signal f2s_1_wstrb   : std_logic_vector(7 downto 0);
    signal f2s_1_wready  : std_logic;
    signal f2s_1_wid     : std_logic_vector(7 downto 0);

    signal f2s_2_araddr  : std_logic_vector(31 downto 0);
    signal f2s_2_arlen   : std_logic_vector(3 downto 0);
    signal f2s_2_arid    : std_logic_vector(7 downto 0);
    signal f2s_2_arsize  : std_logic_vector(2 downto 0);
    signal f2s_2_arburst : std_logic_vector(1 downto 0);
    signal f2s_2_arlock  : std_logic_vector(1 downto 0);
    signal f2s_2_arcache : std_logic_vector(3 downto 0);
    signal f2s_2_arprot  : std_logic_vector(2 downto 0);
    signal f2s_2_arvalid : std_logic;
    signal f2s_2_awaddr  : std_logic_vector(31 downto 0);
    signal f2s_2_awlen   : std_logic_vector(3 downto 0);
    signal f2s_2_awid    : std_logic_vector(7 downto 0);
    signal f2s_2_awsize  : std_logic_vector(2 downto 0);
    signal f2s_2_awburst : std_logic_vector(1 downto 0);
    signal f2s_2_awlock  : std_logic_vector(1 downto 0);
    signal f2s_2_awcache : std_logic_vector(3 downto 0);
    signal f2s_2_awprot  : std_logic_vector(2 downto 0);
    signal f2s_2_awvalid : std_logic;
    signal f2s_2_bresp   : std_logic_vector(1 downto 0);
    signal f2s_2_bid     : std_logic_vector(7 downto 0);
    signal f2s_2_bvalid  : std_logic;
    signal f2s_2_bready  : std_logic;
    signal f2s_2_arready : std_logic;
    signal f2s_2_awready : std_logic;
    signal f2s_2_rready  : std_logic;
    signal f2s_2_rdata   : std_logic_vector(63 downto 0);
    signal f2s_2_rresp   : std_logic_vector(1 downto 0);
    signal f2s_2_rlast   : std_logic;
    signal f2s_2_rid     : std_logic_vector(7 downto 0);
    signal f2s_2_rvalid  : std_logic;
    signal f2s_2_wlast   : std_logic;
    signal f2s_2_wvalid  : std_logic;
    signal f2s_2_wdata   : std_logic_vector(63 downto 0);
    signal f2s_2_wstrb   : std_logic_vector(7 downto 0);
    signal f2s_2_wready  : std_logic;
    signal f2s_2_wid     : std_logic_vector(7 downto 0);

    signal lwh2f_awid    : std_logic_vector(11 downto 0);
    signal lwh2f_awaddr  : std_logic_vector(20 downto 0);
    signal lwh2f_awlen   : std_logic_vector(3 downto 0);
    signal lwh2f_awsize  : std_logic_vector(2 downto 0);
    signal lwh2f_awburst : std_logic_vector(1 downto 0);
    signal lwh2f_awlock  : std_logic_vector(1 downto 0);
    signal lwh2f_awcache : std_logic_vector(3 downto 0);
    signal lwh2f_awprot  : std_logic_vector(2 downto 0);
    signal lwh2f_awvalid : std_logic;
    signal lwh2f_awready : std_logic;
    signal lwh2f_wid     : std_logic_vector(11 downto 0);
    signal lwh2f_wdata   : std_logic_vector(31 downto 0);
    signal lwh2f_wstrb   : std_logic_vector(3 downto 0);
    signal lwh2f_wlast   : std_logic;
    signal lwh2f_wvalid  : std_logic;
    signal lwh2f_wready  : std_logic;
    signal lwh2f_bid     : std_logic_vector(11 downto 0);
    signal lwh2f_bresp   : std_logic_vector(1 downto 0);
    signal lwh2f_bvalid  : std_logic;
    signal lwh2f_bready  : std_logic;
    signal lwh2f_arid    : std_logic_vector(11 downto 0);
    signal lwh2f_araddr  : std_logic_vector(20 downto 0);
    signal lwh2f_arlen   : std_logic_vector(3 downto 0);
    signal lwh2f_arsize  : std_logic_vector(2 downto 0);
    signal lwh2f_arburst : std_logic_vector(1 downto 0);
    signal lwh2f_arlock  : std_logic_vector(1 downto 0);
    signal lwh2f_arcache : std_logic_vector(3 downto 0);
    signal lwh2f_arprot  : std_logic_vector(2 downto 0);
    signal lwh2f_arvalid : std_logic;
    signal lwh2f_arready : std_logic;
    signal lwh2f_rid     : std_logic_vector(11 downto 0);
    signal lwh2f_rdata   : std_logic_vector(31 downto 0);
    signal lwh2f_rresp   : std_logic_vector(1 downto 0);
    signal lwh2f_rlast   : std_logic;
    signal lwh2f_rvalid  : std_logic;
    signal lwh2f_rready  : std_logic;

    ---------------------------------------------------------------------------
    -- Reset
    ---------------------------------------------------------------------------
    signal rst_sync : std_logic_vector(2 downto 0) := (others => '0');
    signal rst_n    : std_logic;

    ---------------------------------------------------------------------------
    -- CSR outputs
    ---------------------------------------------------------------------------
    signal csr_enable   : std_logic;
    signal csr_start    : std_logic;
    signal csr_npw      : unsigned(2 downto 0);
    signal gain_shift   : unsigned(4 downto 0);
    signal debug_x2     : std_logic;
    signal xp_q6        : t_x_q6;
    signal z_q6         : t_z_q6;
    signal pitch_q6     : t_x_q6;
    signal two_fnum     : t_two_fnum;
    signal inv_z        : t_inv_z;
    signal tx_csr       : t_tx_q6;
    signal cos_q21      : signed(23 downto 0);
    signal sin_q21      : signed(23 downto 0);
    signal x_first      : t_x_arr;
    signal log_ref      : unsigned(15 downto 0);
    signal row_index    : unsigned(C_ROW_DEPTH_AW-1 downto 0);
    signal col_index    : unsigned(7 downto 0);

    signal apod_we      : std_logic;
    signal apod_lane    : unsigned(C_LANES_LOG2-1 downto 0);
    signal apod_addr    : unsigned(C_APOD_AW-1 downto 0);
    signal apod_wdata   : t_apod;
    signal geom_we      : std_logic;
    signal geom_row     : unsigned(C_ROW_DEPTH_AW-1 downto 0);
    signal geom_sel     : unsigned(1 downto 0);
    signal geom_wdata   : std_logic_vector(31 downto 0);

    signal f2s0_go      : std_logic;
    signal f2s0_base    : unsigned(31 downto 0);
    signal f2s0_beats   : unsigned(4 downto 0);
    signal f2s1_go      : std_logic;
    signal f2s1_base    : unsigned(31 downto 0);
    signal f2s1_beats   : unsigned(4 downto 0);
    signal f2s2_go      : std_logic;
    signal f2s2_base    : unsigned(31 downto 0);
    signal f2s2_beats   : unsigned(4 downto 0);

    ---------------------------------------------------------------------------
    -- Datapath
    ---------------------------------------------------------------------------
    signal tx_q6_dp   : t_tx_q6;
    signal geom_rd    : t_geom;

    signal apod_ndx_sig : t_ndx_arr;
    signal apod_rd    : t_apod_arr;
    signal rd_tap     : t_tap_arr;
    signal rd_ch      : t_charr;
    signal rd_a       : t_rf_arr;
    signal rd_b       : t_rf_arr;

    signal ring_wr_en   : std_logic := '0';
    signal ring_wr_k    : unsigned(8 downto 0);
    signal ring_wr_ch   : unsigned(C_CHANNELS_AW-1 downto 0);
    signal ring_wr_data : t_rf := (others => '0');

    signal pixel_acc   : t_acc;
    signal pixel_valid : std_logic;

    signal lbuf_wr_row : unsigned(3 downto 0);
    signal lbuf_rd     : t_hilb_arr;
    signal lbuf_bypass : t_hilb;

    signal fir_i       : t_hilb;
    signal fir_q       : t_hilb;
    signal fir_valid   : std_logic;

    signal env_mag     : unsigned(C_ENV_MAG_BITS-1 downto 0);
    signal env_valid   : std_logic;

    signal pix_code    : unsigned(C_PIXEL_BITS-1 downto 0);
    signal pix_valid   : std_logic;

    signal frame_peak  : unsigned(17 downto 0) := (others => '0');
    signal frame_seq   : unsigned(15 downto 0) := (others => '0');

    ---------------------------------------------------------------------------
    -- F2S engines
    ---------------------------------------------------------------------------
    signal f2s0_dout       : std_logic_vector(63 downto 0);
    signal f2s0_dout_valid : std_logic;
    signal f2s0_busy       : std_logic;
    signal f2s0_done       : std_logic;
    signal f2s0_err        : std_logic;
    signal f2s0_count      : unsigned(15 downto 0) := (others => '0');

    signal f2s1_dout       : std_logic_vector(63 downto 0);
    signal f2s1_dout_valid : std_logic;
    signal f2s1_busy       : std_logic;
    signal f2s1_done       : std_logic;
    signal f2s1_err        : std_logic;
    signal f2s1_count      : unsigned(15 downto 0) := (others => '0');

    signal f2s2_din        : std_logic_vector(63 downto 0);
    signal f2s2_din_valid  : std_logic;
    signal f2s2_din_ready  : std_logic;
    signal f2s2_busy       : std_logic;
    signal f2s2_done       : std_logic;
    signal f2s2_err        : std_logic;
    signal f2s2_count      : unsigned(15 downto 0) := (others => '0');

    signal fill_buf   : std_logic_vector(63 downto 0) := (others => '0');
    signal fill_cnt   : unsigned(1 downto 0) := (others => '0');
    signal fill_act   : std_logic := '0';
    signal fill_ch    : unsigned(C_CHANNELS_AW-1 downto 0) := (others => '0');
    signal fill_k     : unsigned(8 downto 0) := (others => '0');

    signal pix_buf    : std_logic_vector(63 downto 0) := (others => '0');
    signal pix_cnt    : unsigned(2 downto 0) := (others => '0');
    signal beat_buf   : std_logic_vector(63 downto 0) := (others => '0');
    signal beat_valid : std_logic := '0';

    signal wm_err : std_logic := '0';

begin

    ---------------------------------------------------------------------------
    -- Qsys system.
    ---------------------------------------------------------------------------
    u_sys : entity work.hps_subsys
        port map (
            clk_100_clk => clk_100_clk,
            clk_50_pin_clk => clk_50_pin_clk,
            f2h_irq0_irq => f2h_irq0_irq,
            f2h_irq1_irq => f2h_irq1_irq,
            f2s_0_araddr => f2s_0_araddr,
            f2s_0_arlen => f2s_0_arlen,
            f2s_0_arid => f2s_0_arid,
            f2s_0_arsize => f2s_0_arsize,
            f2s_0_arburst => f2s_0_arburst,
            f2s_0_arlock => f2s_0_arlock,
            f2s_0_arprot => f2s_0_arprot,
            f2s_0_arvalid => f2s_0_arvalid,
            f2s_0_arcache => f2s_0_arcache,
            f2s_0_awaddr => f2s_0_awaddr,
            f2s_0_awlen => f2s_0_awlen,
            f2s_0_awid => f2s_0_awid,
            f2s_0_awsize => f2s_0_awsize,
            f2s_0_awburst => f2s_0_awburst,
            f2s_0_awlock => f2s_0_awlock,
            f2s_0_awprot => f2s_0_awprot,
            f2s_0_awvalid => f2s_0_awvalid,
            f2s_0_awcache => f2s_0_awcache,
            f2s_0_bresp => f2s_0_bresp,
            f2s_0_bid => f2s_0_bid,
            f2s_0_bvalid => f2s_0_bvalid,
            f2s_0_bready => f2s_0_bready,
            f2s_0_arready => f2s_0_arready,
            f2s_0_awready => f2s_0_awready,
            f2s_0_rready => f2s_0_rready,
            f2s_0_rdata => f2s_0_rdata,
            f2s_0_rresp => f2s_0_rresp,
            f2s_0_rlast => f2s_0_rlast,
            f2s_0_rid => f2s_0_rid,
            f2s_0_rvalid => f2s_0_rvalid,
            f2s_0_wlast => f2s_0_wlast,
            f2s_0_wvalid => f2s_0_wvalid,
            f2s_0_wdata => f2s_0_wdata,
            f2s_0_wstrb => f2s_0_wstrb,
            f2s_0_wready => f2s_0_wready,
            f2s_0_wid => f2s_0_wid,
            f2s_1_araddr => f2s_1_araddr,
            f2s_1_arlen => f2s_1_arlen,
            f2s_1_arid => f2s_1_arid,
            f2s_1_arsize => f2s_1_arsize,
            f2s_1_arburst => f2s_1_arburst,
            f2s_1_arlock => f2s_1_arlock,
            f2s_1_arprot => f2s_1_arprot,
            f2s_1_arvalid => f2s_1_arvalid,
            f2s_1_arcache => f2s_1_arcache,
            f2s_1_awaddr => f2s_1_awaddr,
            f2s_1_awlen => f2s_1_awlen,
            f2s_1_awid => f2s_1_awid,
            f2s_1_awsize => f2s_1_awsize,
            f2s_1_awburst => f2s_1_awburst,
            f2s_1_awlock => f2s_1_awlock,
            f2s_1_awprot => f2s_1_awprot,
            f2s_1_awvalid => f2s_1_awvalid,
            f2s_1_awcache => f2s_1_awcache,
            f2s_1_bresp => f2s_1_bresp,
            f2s_1_bid => f2s_1_bid,
            f2s_1_bvalid => f2s_1_bvalid,
            f2s_1_bready => f2s_1_bready,
            f2s_1_arready => f2s_1_arready,
            f2s_1_awready => f2s_1_awready,
            f2s_1_rready => f2s_1_rready,
            f2s_1_rdata => f2s_1_rdata,
            f2s_1_rresp => f2s_1_rresp,
            f2s_1_rlast => f2s_1_rlast,
            f2s_1_rid => f2s_1_rid,
            f2s_1_rvalid => f2s_1_rvalid,
            f2s_1_wlast => f2s_1_wlast,
            f2s_1_wvalid => f2s_1_wvalid,
            f2s_1_wdata => f2s_1_wdata,
            f2s_1_wstrb => f2s_1_wstrb,
            f2s_1_wready => f2s_1_wready,
            f2s_1_wid => f2s_1_wid,
            f2s_2_araddr => f2s_2_araddr,
            f2s_2_arlen => f2s_2_arlen,
            f2s_2_arid => f2s_2_arid,
            f2s_2_arsize => f2s_2_arsize,
            f2s_2_arburst => f2s_2_arburst,
            f2s_2_arlock => f2s_2_arlock,
            f2s_2_arprot => f2s_2_arprot,
            f2s_2_arvalid => f2s_2_arvalid,
            f2s_2_arcache => f2s_2_arcache,
            f2s_2_awaddr => f2s_2_awaddr,
            f2s_2_awlen => f2s_2_awlen,
            f2s_2_awid => f2s_2_awid,
            f2s_2_awsize => f2s_2_awsize,
            f2s_2_awburst => f2s_2_awburst,
            f2s_2_awlock => f2s_2_awlock,
            f2s_2_awprot => f2s_2_awprot,
            f2s_2_awvalid => f2s_2_awvalid,
            f2s_2_awcache => f2s_2_awcache,
            f2s_2_bresp => f2s_2_bresp,
            f2s_2_bid => f2s_2_bid,
            f2s_2_bvalid => f2s_2_bvalid,
            f2s_2_bready => f2s_2_bready,
            f2s_2_arready => f2s_2_arready,
            f2s_2_awready => f2s_2_awready,
            f2s_2_rready => f2s_2_rready,
            f2s_2_rdata => f2s_2_rdata,
            f2s_2_rresp => f2s_2_rresp,
            f2s_2_rlast => f2s_2_rlast,
            f2s_2_rid => f2s_2_rid,
            f2s_2_rvalid => f2s_2_rvalid,
            f2s_2_wlast => f2s_2_wlast,
            f2s_2_wvalid => f2s_2_wvalid,
            f2s_2_wdata => f2s_2_wdata,
            f2s_2_wstrb => f2s_2_wstrb,
            f2s_2_wready => f2s_2_wready,
            f2s_2_wid => f2s_2_wid,
            h2f_reset_reset_n => h2f_reset_reset_n,
            hps_io_hps_io_emac1_inst_TX_CLK => HPS_ENET_GTX_CLK,
            hps_io_hps_io_emac1_inst_TXD0 => HPS_ENET_TX_DATA(0),
            hps_io_hps_io_emac1_inst_TXD1 => HPS_ENET_TX_DATA(1),
            hps_io_hps_io_emac1_inst_TXD2 => HPS_ENET_TX_DATA(2),
            hps_io_hps_io_emac1_inst_TXD3 => HPS_ENET_TX_DATA(3),
            hps_io_hps_io_emac1_inst_RXD0 => HPS_ENET_RX_DATA(0),
            hps_io_hps_io_emac1_inst_MDIO => HPS_ENET_MDIO,
            hps_io_hps_io_emac1_inst_MDC => HPS_ENET_MDC,
            hps_io_hps_io_emac1_inst_RX_CTL => HPS_ENET_RX_DV,
            hps_io_hps_io_emac1_inst_TX_CTL => HPS_ENET_TX_EN,
            hps_io_hps_io_emac1_inst_RX_CLK => HPS_ENET_RX_CLK,
            hps_io_hps_io_emac1_inst_RXD1 => HPS_ENET_RX_DATA(1),
            hps_io_hps_io_emac1_inst_RXD2 => HPS_ENET_RX_DATA(2),
            hps_io_hps_io_emac1_inst_RXD3 => HPS_ENET_RX_DATA(3),
            hps_io_hps_io_sdio_inst_CMD => HPS_SD_CMD,
            hps_io_hps_io_sdio_inst_D0 => HPS_SD_DATA(0),
            hps_io_hps_io_sdio_inst_D1 => HPS_SD_DATA(1),
            hps_io_hps_io_sdio_inst_CLK => HPS_SD_CLK,
            hps_io_hps_io_sdio_inst_D2 => HPS_SD_DATA(2),
            hps_io_hps_io_sdio_inst_D3 => HPS_SD_DATA(3),
            hps_io_hps_io_uart0_inst_RX => HPS_UART_RX,
            hps_io_hps_io_uart0_inst_TX => HPS_UART_TX,
            lwh2f_awid => lwh2f_awid,
            lwh2f_awaddr => lwh2f_awaddr,
            lwh2f_awlen => lwh2f_awlen,
            lwh2f_awsize => lwh2f_awsize,
            lwh2f_awburst => lwh2f_awburst,
            lwh2f_awlock => lwh2f_awlock,
            lwh2f_awcache => lwh2f_awcache,
            lwh2f_awprot => lwh2f_awprot,
            lwh2f_awvalid => lwh2f_awvalid,
            lwh2f_awready => lwh2f_awready,
            lwh2f_wid => lwh2f_wid,
            lwh2f_wdata => lwh2f_wdata,
            lwh2f_wstrb => lwh2f_wstrb,
            lwh2f_wlast => lwh2f_wlast,
            lwh2f_wvalid => lwh2f_wvalid,
            lwh2f_wready => lwh2f_wready,
            lwh2f_bid => lwh2f_bid,
            lwh2f_bresp => lwh2f_bresp,
            lwh2f_bvalid => lwh2f_bvalid,
            lwh2f_bready => lwh2f_bready,
            lwh2f_arid => lwh2f_arid,
            lwh2f_araddr => lwh2f_araddr,
            lwh2f_arlen => lwh2f_arlen,
            lwh2f_arsize => lwh2f_arsize,
            lwh2f_arburst => lwh2f_arburst,
            lwh2f_arlock => lwh2f_arlock,
            lwh2f_arcache => lwh2f_arcache,
            lwh2f_arprot => lwh2f_arprot,
            lwh2f_arvalid => lwh2f_arvalid,
            lwh2f_arready => lwh2f_arready,
            lwh2f_rid => lwh2f_rid,
            lwh2f_rdata => lwh2f_rdata,
            lwh2f_rresp => lwh2f_rresp,
            lwh2f_rlast => lwh2f_rlast,
            lwh2f_rvalid => lwh2f_rvalid,
            lwh2f_rready => lwh2f_rready,
            memory_mem_a => HPS_DDR3_ADDR,
            memory_mem_ba => HPS_DDR3_BA,
            memory_mem_ck => HPS_DDR3_CK_P,
            memory_mem_ck_n => HPS_DDR3_CK_N,
            memory_mem_cke => HPS_DDR3_CKE,
            memory_mem_cs_n => HPS_DDR3_CS_N,
            memory_mem_ras_n => HPS_DDR3_RAS_N,
            memory_mem_cas_n => HPS_DDR3_CAS_N,
            memory_mem_we_n => HPS_DDR3_WE_N,
            memory_mem_reset_n => HPS_DDR3_RESET_N,
            memory_mem_dq => HPS_DDR3_DQ,
            memory_mem_dqs => HPS_DDR3_DQS_P,
            memory_mem_dqs_n => HPS_DDR3_DQS_N,
            memory_mem_odt => HPS_DDR3_ODT,
            memory_mem_dm => HPS_DDR3_DM,
            memory_oct_rzqin => HPS_DDR3_RZQ,
            pll_locked_export => pll_locked_export,
            rst_50_pin_reset_n => rst_50_pin_reset_n
        );

    ---------------------------------------------------------------------------
    -- Reset: KEY0 (async, active low), PLL lock and the HPS h2f_reset, released
    -- synchronously into clk_100. Nothing in the datapath sees a raw button.
    ---------------------------------------------------------------------------
    clk_50_pin_clk     <= FPGA_CLK1_50;
    rst_50_pin_reset_n <= KEY0;

    process (clk_100_clk)
    begin
        if rising_edge(clk_100_clk) then
            rst_sync <= rst_sync(1 downto 0) &
                        (KEY0 and pll_locked_export and h2f_reset_reset_n);
        end if;
    end process;

    rst_n <= rst_sync(2);

    ---------------------------------------------------------------------------
    -- CSR block.
    ---------------------------------------------------------------------------
    u_csr : entity work.cpcw_csr
        port map (
            clk => clk_100_clk, rst_n => rst_n,
            s_awid => lwh2f_awid, s_awaddr => lwh2f_awaddr(19 downto 0),
            s_awlen => lwh2f_awlen, s_awsize => lwh2f_awsize,
            s_awburst => lwh2f_awburst, s_awlock => lwh2f_awlock,
            s_awcache => lwh2f_awcache, s_awprot => lwh2f_awprot,
            s_awvalid => lwh2f_awvalid, s_awready => lwh2f_awready,
            s_wid => lwh2f_wid, s_wdata => lwh2f_wdata, s_wstrb => lwh2f_wstrb,
            s_wlast => lwh2f_wlast, s_wvalid => lwh2f_wvalid,
            s_wready => lwh2f_wready,
            s_bid => lwh2f_bid, s_bresp => lwh2f_bresp,
            s_bvalid => lwh2f_bvalid, s_bready => lwh2f_bready,
            s_arid => lwh2f_arid, s_araddr => lwh2f_araddr(19 downto 0),
            s_arlen => lwh2f_arlen, s_arsize => lwh2f_arsize,
            s_arburst => lwh2f_arburst, s_arlock => lwh2f_arlock,
            s_arcache => lwh2f_arcache, s_arprot => lwh2f_arprot,
            s_arvalid => lwh2f_arvalid, s_arready => lwh2f_arready,
            s_rid => lwh2f_rid, s_rdata => lwh2f_rdata, s_rresp => lwh2f_rresp,
            s_rlast => lwh2f_rlast, s_rvalid => lwh2f_rvalid,
            s_rready => lwh2f_rready,
            enable => csr_enable, start => csr_start, n_pw => csr_npw,
            gain_shift => gain_shift, debug_x2 => debug_x2,
            xp_q6 => xp_q6, z_q6 => z_q6, pitch_q6 => pitch_q6,
            two_fnum => two_fnum, inv_z => inv_z, tx_q6 => tx_csr,
            cos_q21 => cos_q21, sin_q21 => sin_q21, x_first => x_first,
            log_ref => log_ref, row_index => row_index, col_index => col_index,
            apod_we => apod_we, apod_lane => apod_lane,
            apod_addr => apod_addr, apod_data => apod_wdata,
            geom_we => geom_we, geom_row => geom_row, geom_sel => geom_sel,
            geom_data => geom_wdata,
            f2s0_go => f2s0_go, f2s0_base => f2s0_base, f2s0_beats => f2s0_beats,
            f2s1_go => f2s1_go, f2s1_base => f2s1_base, f2s1_beats => f2s1_beats,
            f2s2_go => f2s2_go, f2s2_base => f2s2_base, f2s2_beats => f2s2_beats,
            f2s0_done => f2s0_done, f2s1_done => f2s1_done,
            f2s2_done => f2s2_done,
            any_err => f2s0_err or f2s1_err or f2s2_err or wm_err,
            f2s0_busy => f2s0_busy, f2s1_busy => f2s1_busy,
            f2s2_busy => f2s2_busy,
            f2s0_count => f2s0_count, f2s1_count => f2s1_count,
            f2s2_count => f2s2_count,
            frame_peak => frame_peak, frame_done => f2s2_done,
            frame_seq => frame_seq,
            irq0 => f2h_irq0_irq(0),
            irq1 => f2h_irq0_irq(1)
        );

    f2h_irq0_irq(31 downto 2) <= (others => '0');
    f2h_irq1_irq <= (others => '0');

    ---------------------------------------------------------------------------
    -- Row geometry table: read one row ahead of the pixel stream. row_min and
    -- row_max drive the ring watermark check (Plan 3.1).
    ---------------------------------------------------------------------------
    u_geom : entity work.row_geom_table
        port map (
            clk => clk_100_clk,
            wr_en => geom_we, wr_row => geom_row, wr_sel => geom_sel,
            wr_data => geom_wdata,
            rd_row => row_index, rd_geom => geom_rd
        );

    -- Two-sided watermark: floor(row_max)+1 <= write_k <= floor(row_min)+511.
    -- A violation is sticky in the CSR status so bring-up sees it as an error
    -- bit rather than a smeared image.
    process (clk_100_clk)
    begin
        if rising_edge(clk_100_clk) then
            if rst_n = '0' then
                wm_err <= '0';
            elsif unsigned(geom_rd(67 downto 51)) /= 0 then
                if fill_k < unsigned(geom_rd(67 downto 51)) or
                   fill_k > unsigned(geom_rd(50 downto 34)) + 511 then
                    wm_err <= '1';
                end if;
            end if;
        end if;
    end process;

    ---------------------------------------------------------------------------
    -- Shared transmit leg: two 18x25 multipliers.
    ---------------------------------------------------------------------------
    u_steer : entity work.tx_steer
        port map (
            clk => clk_100_clk, rst_n => rst_n,
            z_q6 => z_q6, xp_q6 => xp_q6, xc_q6 => to_signed(0, 16),
            cos_q21 => cos_q21, sin_q21 => sin_q21,
            tx_q6 => tx_q6_dp
        );

    ---------------------------------------------------------------------------
    -- Apodisation shadow LUTs (16 M10K).
    ---------------------------------------------------------------------------
    u_apod : entity work.row_apod_lut
        port map (
            clk => clk_100_clk,
            wr_en => apod_we, wr_lane => apod_lane, wr_addr => apod_addr,
            wr_data => apod_wdata,
            rd_addr => apod_ndx_sig, rd_data => apod_rd
        );

    ---------------------------------------------------------------------------
    -- 16-lane array.
    ---------------------------------------------------------------------------
    u_array : entity work.das_array
        port map (
            clk => clk_100_clk, rst_n => rst_n,
            xp_q6 => xp_q6, z_q6 => z_q6, pitch_q6 => pitch_q6,
            x_first => x_first, inv_z => inv_z, two_fnum => two_fnum,
            tx_q6 => tx_q6_dp,
            rd_tap => rd_tap, rd_ch => rd_ch, rd_a => rd_a, rd_b => rd_b,
            apod_ndx => apod_ndx_sig, apod_data => apod_rd,
            pixel_acc => pixel_acc, pixel_valid => pixel_valid
        );

    ---------------------------------------------------------------------------
    -- RF ring, 128 M10K.
    ---------------------------------------------------------------------------
    u_ring : entity work.rf_ring
        port map (
            clk => clk_100_clk,
            wr_en => ring_wr_en, wr_k => ring_wr_k, wr_ch => ring_wr_ch,
            wr_data => ring_wr_data,
            rd_tap => rd_tap, rd_ch => rd_ch, rd_a => rd_a, rd_b => rd_b
        );

    ---------------------------------------------------------------------------
    -- F2S_0: RF read. Each 64-bit beat is four int16 samples of one depth row.
    ---------------------------------------------------------------------------
    u_f2s0 : entity work.axi3_read_engine
        port map (
            clk => clk_100_clk, rst_n => rst_n,
            start => f2s0_go, base_addr => f2s0_base, beats => f2s0_beats,
            m_araddr => f2s_0_araddr, m_arlen => f2s_0_arlen,
            m_arid => f2s_0_arid, m_arsize => f2s_0_arsize,
            m_arburst => f2s_0_arburst, m_arlock => f2s_0_arlock,
            m_arcache => f2s_0_arcache, m_arprot => f2s_0_arprot,
            m_arvalid => f2s_0_arvalid, m_arready => f2s_0_arready,
            m_rdata => f2s_0_rdata, m_rresp => f2s_0_rresp,
            m_rlast => f2s_0_rlast, m_rid => f2s_0_rid,
            m_rvalid => f2s_0_rvalid, m_rready => f2s_0_rready,
            dout => f2s0_dout, dout_valid => f2s0_dout_valid,
            busy => f2s0_busy, done => f2s0_done, err => f2s0_err
        );

    -- Write channels of the two read ports are unused: drive them idle rather
    -- than leaving them floating into the HPS hard macro.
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
    -- F2S_1: accumulator read. The beats are folded into FRAME_PEAK_ENV so the
    -- path is observable and cannot be optimised away.
    ---------------------------------------------------------------------------
    u_f2s1 : entity work.axi3_read_engine
        port map (
            clk => clk_100_clk, rst_n => rst_n,
            start => f2s1_go, base_addr => f2s1_base, beats => f2s1_beats,
            m_araddr => f2s_1_araddr, m_arlen => f2s_1_arlen,
            m_arid => f2s_1_arid, m_arsize => f2s_1_arsize,
            m_arburst => f2s_1_arburst, m_arlock => f2s_1_arlock,
            m_arcache => f2s_1_arcache, m_arprot => f2s_1_arprot,
            m_arvalid => f2s_1_arvalid, m_arready => f2s_1_arready,
            m_rdata => f2s_1_rdata, m_rresp => f2s_1_rresp,
            m_rlast => f2s_1_rlast, m_rid => f2s_1_rid,
            m_rvalid => f2s_1_rvalid, m_rready => f2s_1_rready,
            dout => f2s1_dout, dout_valid => f2s1_dout_valid,
            busy => f2s1_busy, done => f2s1_done, err => f2s1_err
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
    -- F2S_2: accumulator / pixel write with the BVALID barrier.
    ---------------------------------------------------------------------------
    u_f2s2 : entity work.axi3_write_engine
        port map (
            clk => clk_100_clk, rst_n => rst_n,
            start => f2s2_go, base_addr => f2s2_base, beats => f2s2_beats,
            m_awaddr => f2s_2_awaddr, m_awlen => f2s_2_awlen,
            m_awid => f2s_2_awid, m_awsize => f2s_2_awsize,
            m_awburst => f2s_2_awburst, m_awlock => f2s_2_awlock,
            m_awcache => f2s_2_awcache, m_awprot => f2s_2_awprot,
            m_awvalid => f2s_2_awvalid, m_awready => f2s_2_awready,
            m_wdata => f2s_2_wdata, m_wstrb => f2s_2_wstrb,
            m_wlast => f2s_2_wlast, m_wvalid => f2s_2_wvalid,
            m_wready => f2s_2_wready, m_wid => f2s_2_wid,
            m_bresp => f2s_2_bresp, m_bvalid => f2s_2_bvalid,
            m_bready => f2s_2_bready,
            din => f2s2_din, din_valid => f2s2_din_valid,
            din_ready => f2s2_din_ready,
            busy => f2s2_busy, done => f2s2_done, err => f2s2_err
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
    -- Ring fill: drain 4 int16 samples from each 64-bit beat, one per clock.
    ---------------------------------------------------------------------------
    process (clk_100_clk)
    begin
        if rising_edge(clk_100_clk) then
            if rst_n = '0' then
                fill_act    <= '0';
                fill_cnt    <= (others => '0');
                fill_ch     <= (others => '0');
                fill_k      <= (others => '0');
                ring_wr_en  <= '0';
            else
                if f2s0_dout_valid = '1' then
                    fill_buf  <= f2s0_dout;
                    fill_cnt  <= (others => '0');
                    fill_act  <= '1';
                    ring_wr_en <= '0';
                elsif fill_act = '1' then
                    ring_wr_en <= '1';
                    case fill_cnt is
                        when "00"   => ring_wr_data <= signed(fill_buf(15 downto 0));
                        when "01"   => ring_wr_data <= signed(fill_buf(31 downto 16));
                        when "10"   => ring_wr_data <= signed(fill_buf(47 downto 32));
                        when others => ring_wr_data <= signed(fill_buf(63 downto 48));
                    end case;
                    ring_wr_ch <= fill_ch + resize(fill_cnt, C_CHANNELS_AW);

                    if fill_cnt = 3 then
                        fill_cnt   <= (others => '0');
                        fill_act   <= '0';
                        ring_wr_en <= '0';
                        fill_ch    <= fill_ch + 4;
                        fill_k     <= fill_k + 1;
                    else
                        fill_cnt <= fill_cnt + 1;
                    end if;
                else
                    ring_wr_en <= '0';
                end if;
            end if;
        end if;
    end process;

    ring_wr_k <= fill_k;

    ---------------------------------------------------------------------------
    -- Post-DAS: line buffer -> Hilbert -> envelope -> log2 -> pixel packer.
    -- Only the final angle runs this path (AGENTS.md invariant 6); the
    -- enable/N_pw decode that decides when is part of the sequencer, which this
    -- skeleton does not yet have.
    ---------------------------------------------------------------------------
    lbuf_wr_row <= row_index(3 downto 0);

    u_lbuf : entity work.hilbert_linebuf
        port map (
            clk => clk_100_clk,
            wr_en => pixel_valid, wr_row => lbuf_wr_row,
            wr_col => col_index, wr_data => pixel_acc,
            rd_col => col_index, rd_data => lbuf_rd, bypass => lbuf_bypass
        );

    u_fir : entity work.hilbert_fir
        port map (
            clk => clk_100_clk, rst_n => rst_n,
            din => lbuf_rd, valid => pixel_valid,
            i_out => fir_i, q_out => fir_q, q_valid => fir_valid
        );

    u_env : entity work.envelope
        port map (
            clk => clk_100_clk, rst_n => rst_n,
            i_in => fir_i, q_in => fir_q, valid_in => fir_valid,
            gain_shift => gain_shift,
            mag => env_mag, mag_valid => env_valid
        );

    u_log : entity work.log2_lut
        port map (
            clk => clk_100_clk, rst_n => rst_n,
            mag => env_mag, valid_in => env_valid,
            ref_log2 => log_ref, debug_x2 => debug_x2,
            pixel => pix_code, pix_valid => pix_valid
        );

    ---------------------------------------------------------------------------
    -- Pixel packer: eight uint8 pixels per 64-bit beat.
    ---------------------------------------------------------------------------
    process (clk_100_clk)
    begin
        if rising_edge(clk_100_clk) then
            if rst_n = '0' then
                pix_buf    <= (others => '0');
                pix_cnt    <= (others => '0');
                beat_buf   <= (others => '0');
                beat_valid <= '0';
            else
                beat_valid <= '0';
                if pix_valid = '1' then
                    pix_buf <= std_logic_vector(pix_code) & pix_buf(63 downto 8);
                    if pix_cnt = 7 then
                        pix_cnt    <= (others => '0');
                        beat_buf   <= std_logic_vector(pix_code) & pix_buf(63 downto 8);
                        beat_valid <= '1';
                    else
                        pix_cnt <= pix_cnt + 1;
                    end if;
                end if;
            end if;
        end if;
    end process;

    ---------------------------------------------------------------------------
    -- Frame sequence: the frame in PIXEL_POOL (us_csr_map.h FRAME_SEQ).
    -- Until the pixel sequencer exists the only frame-level event the skeleton
    -- has is the F2S_2 completion, so that is what advances it; the sequencer
    -- owns this counter in Milestone B.
    ---------------------------------------------------------------------------
    process (clk_100_clk)
    begin
        if rising_edge(clk_100_clk) then
            if rst_n = '0' then
                frame_seq <= (others => '0');
            elsif f2s2_done = '1' then
                frame_seq <= frame_seq + 1;
            end if;
        end if;
    end process;

    f2s2_din       <= beat_buf;
    f2s2_din_valid <= beat_valid and f2s2_din_ready;

    ---------------------------------------------------------------------------
    -- Status counters.
    ---------------------------------------------------------------------------
    process (clk_100_clk)
    begin
        if rising_edge(clk_100_clk) then
            if f2s0_dout_valid = '1' then
                f2s0_count <= f2s0_count + 1;
            end if;
            if f2s1_dout_valid = '1' then
                f2s1_count <= f2s1_count + 1;
                if unsigned(f2s1_dout(17 downto 0)) > frame_peak then
                    frame_peak <= unsigned(f2s1_dout(17 downto 0));
                end if;
            end if;
            if f2s2_done = '1' then
                f2s2_count <= f2s2_count + 1;
            end if;
        end if;
    end process;

    ---------------------------------------------------------------------------
    -- Status LEDs: lock, frame completion, pixel activity, watermark error.
    ---------------------------------------------------------------------------
    LED(0) <= pll_locked_export;
    LED(1) <= f2s2_done;
    LED(2) <= pix_valid;
    LED(3) <= wm_err;
    LED(7 downto 4) <= std_logic_vector(frame_seq(3 downto 0));

end architecture rtl;

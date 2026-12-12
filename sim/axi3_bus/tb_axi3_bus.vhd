-- SPDX-License-Identifier: CERN-OHL-S-2.0
--
-- tb_axi3_bus - wiring harness for the AXI3 bus verification.
--
-- Three independent AXI3 links share the 100 MHz fabric clock:
--
--   * `csr_*`  LWH2F master BFM -> axi3_csr_slave + cpcw_csr (32-bit, 20-bit addr)
--   * `rd_*`   axi3_dma_read   -> SDRAM slave BFM (64-bit, 32-bit addr)
--   * `wr_*`   axi3_dma_write  -> SDRAM slave BFM (64-bit, 32-bit addr)
--
-- Every DUT port is a top-level port so the cocotb module can drive and observe
-- it without relying on GHDL hierarchy support. Status inputs and the
-- datapath-control outputs that a register test needs are exposed; the rest of
-- cpcw_csr's datapath outputs are left open because their registers are read
-- back through the bus.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

entity tb_axi3_bus is
    port (
        clk   : in  std_logic;
        rst_n : in  std_logic;

        -----------------------------------------------------------------------
        -- LWH2F AXI3 master -> CSR slave
        -----------------------------------------------------------------------
        csr_awid    : in  std_logic_vector(11 downto 0);
        csr_awaddr  : in  std_logic_vector(19 downto 0);
        csr_awlen   : in  std_logic_vector(3 downto 0);
        csr_awsize  : in  std_logic_vector(2 downto 0);
        csr_awburst : in  std_logic_vector(1 downto 0);
        csr_awlock  : in  std_logic_vector(1 downto 0);
        csr_awcache : in  std_logic_vector(3 downto 0);
        csr_awprot  : in  std_logic_vector(2 downto 0);
        csr_awvalid : in  std_logic;
        csr_awready : out std_logic;

        csr_wid     : in  std_logic_vector(11 downto 0);
        csr_wdata   : in  std_logic_vector(31 downto 0);
        csr_wstrb   : in  std_logic_vector(3 downto 0);
        csr_wlast   : in  std_logic;
        csr_wvalid  : in  std_logic;
        csr_wready  : out std_logic;

        csr_bid     : out std_logic_vector(11 downto 0);
        csr_bresp   : out std_logic_vector(1 downto 0);
        csr_bvalid  : out std_logic;
        csr_bready  : in  std_logic;

        csr_arid    : in  std_logic_vector(11 downto 0);
        csr_araddr  : in  std_logic_vector(19 downto 0);
        csr_arlen   : in  std_logic_vector(3 downto 0);
        csr_arsize  : in  std_logic_vector(2 downto 0);
        csr_arburst : in  std_logic_vector(1 downto 0);
        csr_arlock  : in  std_logic_vector(1 downto 0);
        csr_arcache : in  std_logic_vector(3 downto 0);
        csr_arprot  : in  std_logic_vector(2 downto 0);
        csr_arvalid : in  std_logic;
        csr_arready : out std_logic;

        csr_rid     : out std_logic_vector(11 downto 0);
        csr_rdata   : out std_logic_vector(31 downto 0);
        csr_rresp   : out std_logic_vector(1 downto 0);
        csr_rlast   : out std_logic;
        csr_rvalid  : out std_logic;
        csr_rready  : in  std_logic;

        -- CSR status / event inputs
        csr_f2s0_done  : in std_logic;
        csr_f2s1_done  : in std_logic;
        csr_f2s2_done  : in std_logic;
        csr_any_err    : in std_logic;
        csr_f2s0_busy  : in std_logic;
        csr_f2s1_busy  : in std_logic;
        csr_f2s2_busy  : in std_logic;
        csr_f2s0_count : in unsigned(15 downto 0);
        csr_f2s1_count : in unsigned(15 downto 0);
        csr_f2s2_count : in unsigned(15 downto 0);
        csr_frame_peak : in unsigned(17 downto 0);
        csr_frame_done : in std_logic;
        csr_frame_seq  : in unsigned(15 downto 0);
        csr_angle_seq  : in unsigned(2 downto 0);
        csr_seq_busy   : in std_logic;

        -- CSR outputs under test
        csr_irq0        : out std_logic;
        csr_irq1        : out std_logic;
        csr_enable      : out std_logic;
        csr_start       : out std_logic;
        csr_soft_reset  : out std_logic;
        csr_n_pw        : out unsigned(2 downto 0);
        csr_gain_shift  : out unsigned(4 downto 0);
        csr_debug_x2    : out std_logic;
        csr_cos_q21     : out signed(23 downto 0);
        csr_sin_q21     : out signed(23 downto 0);
        csr_log_ref     : out unsigned(17 downto 0);
        csr_angle_sel   : in  unsigned(2 downto 0);
        csr_f2s0_go     : out std_logic;
        csr_f2s1_go     : out std_logic;
        csr_f2s2_go     : out std_logic;
        csr_apod_we     : out std_logic;
        csr_apod_lane   : out unsigned(3 downto 0);
        csr_apod_addr   : out unsigned(6 downto 0);
        csr_apod_data   : out unsigned(15 downto 0);
        csr_geom_we     : out std_logic;
        csr_geom_row    : out unsigned(9 downto 0);
        csr_geom_sel    : out unsigned(1 downto 0);
        csr_geom_data   : out std_logic_vector(31 downto 0);

        -----------------------------------------------------------------------
        -- F2S_0 read DMA <-> SDRAM slave BFM
        -----------------------------------------------------------------------
        rd_start    : in  std_logic := '0';
        rd_base     : in  unsigned(31 downto 0) := (others => '0');
        rd_n_rows   : in  unsigned(11 downto 0) := (others => '0');
        rd_row_min  : in  unsigned(16 downto 0) := (others => '0');
        rd_row_max  : in  unsigned(16 downto 0) := (others => '0');

        rd_araddr   : out std_logic_vector(31 downto 0);
        rd_arlen    : out std_logic_vector(3 downto 0);
        rd_arid     : out std_logic_vector(7 downto 0);
        rd_arsize   : out std_logic_vector(2 downto 0);
        rd_arburst  : out std_logic_vector(1 downto 0);
        rd_arlock   : out std_logic_vector(1 downto 0);
        rd_arcache  : out std_logic_vector(3 downto 0);
        rd_arprot   : out std_logic_vector(2 downto 0);
        rd_arvalid  : out std_logic;
        rd_arready  : in  std_logic;

        rd_rdata    : in  std_logic_vector(63 downto 0);
        rd_rresp    : in  std_logic_vector(1 downto 0);
        rd_rlast    : in  std_logic;
        rd_rid      : in  std_logic_vector(7 downto 0);
        rd_rvalid   : in  std_logic;
        rd_rready   : out std_logic;

        rd_dout       : out std_logic_vector(63 downto 0);
        rd_dout_valid : out std_logic;
        rd_dout_ready : in  std_logic;

        rd_write_k   : out unsigned(11 downto 0);
        rd_k_valid   : out std_logic;
        rd_row_ready : out std_logic;
        rd_wm_block  : out std_logic;
        rd_wm_err    : out std_logic;
        rd_busy      : out std_logic;
        rd_done      : out std_logic;
        rd_err       : out std_logic;

        -----------------------------------------------------------------------
        -- Second F2S read engine: c_row_shift = 10, the 1 KiB int32
        -- accumulator row (128 beats). Same entity, different generic, so the
        -- 8-bit beat counters are covered directly here and not only through
        -- sim/cpcw_top.
        -----------------------------------------------------------------------
        rd2_start    : in  std_logic := '0';
        rd2_base     : in  unsigned(31 downto 0) := (others => '0');
        rd2_n_rows   : in  unsigned(11 downto 0) := (others => '0');
        rd2_row_min  : in  unsigned(16 downto 0) := (others => '0');
        rd2_row_max  : in  unsigned(16 downto 0) := (others => '0');

        rd2_araddr   : out std_logic_vector(31 downto 0);
        rd2_arlen    : out std_logic_vector(3 downto 0);
        rd2_arid     : out std_logic_vector(7 downto 0);
        rd2_arsize   : out std_logic_vector(2 downto 0);
        rd2_arburst  : out std_logic_vector(1 downto 0);
        rd2_arlock   : out std_logic_vector(1 downto 0);
        rd2_arcache  : out std_logic_vector(3 downto 0);
        rd2_arprot   : out std_logic_vector(2 downto 0);
        rd2_arvalid  : out std_logic;
        rd2_arready  : in  std_logic;

        rd2_rdata    : in  std_logic_vector(63 downto 0);
        rd2_rresp    : in  std_logic_vector(1 downto 0);
        rd2_rlast    : in  std_logic;
        rd2_rid      : in  std_logic_vector(7 downto 0);
        rd2_rvalid   : in  std_logic;
        rd2_rready   : out std_logic;

        rd2_dout       : out std_logic_vector(63 downto 0);
        rd2_dout_valid : out std_logic;
        rd2_dout_ready : in  std_logic;

        rd2_write_k   : out unsigned(11 downto 0);
        rd2_k_valid   : out std_logic;
        rd2_row_ready : out std_logic;
        rd2_wm_block  : out std_logic;
        rd2_wm_err    : out std_logic;
        rd2_busy      : out std_logic;
        rd2_done      : out std_logic;
        rd2_err       : out std_logic;

        -----------------------------------------------------------------------
        -- F2S_2 write DMA <-> SDRAM slave BFM
        -----------------------------------------------------------------------
        wr_start    : in  std_logic := '0';
        wr_is_pixel : in  std_logic := '0';
        wr_base     : in  unsigned(31 downto 0) := (others => '0');
        wr_n_bytes  : in  unsigned(19 downto 0) := (others => '0');

        wr_din       : in  std_logic_vector(63 downto 0);
        wr_din_bytes : in  unsigned(3 downto 0);
        wr_din_valid : in  std_logic;
        wr_din_ready : out std_logic;

        wr_awaddr   : out std_logic_vector(31 downto 0);
        wr_awlen    : out std_logic_vector(3 downto 0);
        wr_awid     : out std_logic_vector(7 downto 0);
        wr_awsize   : out std_logic_vector(2 downto 0);
        wr_awburst  : out std_logic_vector(1 downto 0);
        wr_awlock   : out std_logic_vector(1 downto 0);
        wr_awcache  : out std_logic_vector(3 downto 0);
        wr_awprot   : out std_logic_vector(2 downto 0);
        wr_awvalid  : out std_logic;
        wr_awready  : in  std_logic;

        wr_wdata    : out std_logic_vector(63 downto 0);
        wr_wstrb    : out std_logic_vector(7 downto 0);
        wr_wlast    : out std_logic;
        wr_wvalid   : out std_logic;
        wr_wready   : in  std_logic;
        wr_wid      : out std_logic_vector(7 downto 0);

        wr_bresp    : in  std_logic_vector(1 downto 0);
        wr_bid      : in  std_logic_vector(7 downto 0);
        wr_bvalid   : in  std_logic;
        wr_bready   : out std_logic;

        wr_busy        : out std_logic;
        wr_done        : out std_logic;
        wr_frame_done  : out std_logic;
        wr_acc_drained : out std_logic;
        wr_err         : out std_logic
    );
end entity tb_axi3_bus;

architecture tb of tb_axi3_bus is
begin

    ---------------------------------------------------------------------------
    -- LWH2F register file
    ---------------------------------------------------------------------------
    u_csr : entity work.cpcw_csr
        port map (
            clk => clk, rst_n => rst_n,

            s_awid    => csr_awid,
            s_awaddr  => csr_awaddr,
            s_awlen   => csr_awlen,
            s_awsize  => csr_awsize,
            s_awburst => csr_awburst,
            s_awlock  => csr_awlock,
            s_awcache => csr_awcache,
            s_awprot  => csr_awprot,
            s_awvalid => csr_awvalid,
            s_awready => csr_awready,

            s_wid     => csr_wid,
            s_wdata   => csr_wdata,
            s_wstrb   => csr_wstrb,
            s_wlast   => csr_wlast,
            s_wvalid  => csr_wvalid,
            s_wready  => csr_wready,

            s_bid     => csr_bid,
            s_bresp   => csr_bresp,
            s_bvalid  => csr_bvalid,
            s_bready  => csr_bready,

            s_arid    => csr_arid,
            s_araddr  => csr_araddr,
            s_arlen   => csr_arlen,
            s_arsize  => csr_arsize,
            s_arburst => csr_arburst,
            s_arlock  => csr_arlock,
            s_arcache => csr_arcache,
            s_arprot  => csr_arprot,
            s_arvalid => csr_arvalid,
            s_arready => csr_arready,

            s_rid     => csr_rid,
            s_rdata   => csr_rdata,
            s_rresp   => csr_rresp,
            s_rlast   => csr_rlast,
            s_rvalid  => csr_rvalid,
            s_rready  => csr_rready,

            enable     => csr_enable,
            start      => csr_start,
            soft_reset => csr_soft_reset,
            n_pw       => csr_n_pw,
            gain_shift => csr_gain_shift,
            debug_x2   => csr_debug_x2,
            rf_pool    => open,
            acc_pool   => open,
            pix_pool   => open,
            debug_override => open,
            xp_q6      => open,
            z_q6       => open,
            pitch_q6   => open,
            two_fnum   => open,
            inv_z      => open,
            tx_q6      => open,
            cos_q21    => csr_cos_q21,
            sin_q21    => csr_sin_q21,
            cos_all    => open,
            sin_all    => open,
            x_first    => open,
            log_ref    => csr_log_ref,
            angle_sel  => csr_angle_sel,
            row_index  => open,
            col_index  => open,

            apod_we   => csr_apod_we,
            apod_lane => csr_apod_lane,
            apod_addr => csr_apod_addr,
            apod_data => csr_apod_data,

            geom_we   => csr_geom_we,
            geom_row  => csr_geom_row,
            geom_sel  => csr_geom_sel,
            geom_data => csr_geom_data,

            f2s0_go    => csr_f2s0_go,
            f2s0_base  => open,
            f2s0_beats => open,
            f2s1_go    => csr_f2s1_go,
            f2s1_base  => open,
            f2s1_beats => open,
            f2s2_go    => csr_f2s2_go,
            f2s2_base  => open,
            f2s2_beats => open,

            f2s0_done  => csr_f2s0_done,
            f2s1_done  => csr_f2s1_done,
            f2s2_done  => csr_f2s2_done,
            any_err    => csr_any_err,
            f2s0_busy  => csr_f2s0_busy,
            f2s1_busy  => csr_f2s1_busy,
            f2s2_busy  => csr_f2s2_busy,
            f2s0_count => csr_f2s0_count,
            f2s1_count => csr_f2s1_count,
            f2s2_count => csr_f2s2_count,
            frame_peak => csr_frame_peak,
            frame_done => csr_frame_done,
            frame_seq  => csr_frame_seq,
            angle_seq  => csr_angle_seq,
            seq_busy   => csr_seq_busy,
            irq0       => csr_irq0,
            irq1       => csr_irq1
        );

    ---------------------------------------------------------------------------
    -- F2S_0 read engine
    ---------------------------------------------------------------------------
    u_rd : entity work.axi3_dma_read
        generic map (
            c_addr_bits => 32,
            c_id_bits   => 8
        )
        port map (
            clk => clk, rst_n => rst_n,
            start => rd_start, base_addr => rd_base, n_rows => rd_n_rows,
            row_min => rd_row_min, row_max => rd_row_max,

            m_araddr  => rd_araddr,
            m_arlen   => rd_arlen,
            m_arid    => rd_arid,
            m_arsize  => rd_arsize,
            m_arburst => rd_arburst,
            m_arlock  => rd_arlock,
            m_arcache => rd_arcache,
            m_arprot  => rd_arprot,
            m_arvalid => rd_arvalid,
            m_arready => rd_arready,

            m_rdata  => rd_rdata,
            m_rresp  => rd_rresp,
            m_rlast  => rd_rlast,
            m_rid    => rd_rid,
            m_rvalid => rd_rvalid,
            m_rready => rd_rready,

            dout       => rd_dout,
            dout_valid => rd_dout_valid,
            dout_ready => rd_dout_ready,

            write_k   => rd_write_k,
            k_valid   => rd_k_valid,
            row_ready => rd_row_ready,
            wm_block  => rd_wm_block,
            wm_err    => rd_wm_err,
            busy      => rd_busy,
            axi_idle  => open,
            clr       => '0',
            done      => rd_done,
            err       => rd_err
        );

    ---------------------------------------------------------------------------
    -- Second read engine: the 1 KiB accumulator row (c_row_shift = 10).
    ---------------------------------------------------------------------------
    u_rd2 : entity work.axi3_dma_read
        generic map (
            c_addr_bits => 32,
            c_id_bits   => 8,
            c_row_shift => 10
        )
        port map (
            clk => clk, rst_n => rst_n,
            start => rd2_start, base_addr => rd2_base, n_rows => rd2_n_rows,
            row_min => rd2_row_min, row_max => rd2_row_max,

            m_araddr  => rd2_araddr,
            m_arlen   => rd2_arlen,
            m_arid    => rd2_arid,
            m_arsize  => rd2_arsize,
            m_arburst => rd2_arburst,
            m_arlock  => rd2_arlock,
            m_arcache => rd2_arcache,
            m_arprot  => rd2_arprot,
            m_arvalid => rd2_arvalid,
            m_arready => rd2_arready,

            m_rdata  => rd2_rdata,
            m_rresp  => rd2_rresp,
            m_rlast  => rd2_rlast,
            m_rid    => rd2_rid,
            m_rvalid => rd2_rvalid,
            m_rready => rd2_rready,

            dout       => rd2_dout,
            dout_valid => rd2_dout_valid,
            dout_ready => rd2_dout_ready,

            write_k   => rd2_write_k,
            k_valid   => rd2_k_valid,
            row_ready => rd2_row_ready,
            wm_block  => rd2_wm_block,
            wm_err    => rd2_wm_err,
            busy      => rd2_busy,
            axi_idle  => open,
            clr       => '0',
            done      => rd2_done,
            err       => rd2_err
        );

    ---------------------------------------------------------------------------
    -- F2S_2 write engine
    ---------------------------------------------------------------------------
    u_wr : entity work.axi3_dma_write
        generic map (
            c_addr_bits => 32,
            c_id_bits   => 8
        )
        port map (
            clk => clk, rst_n => rst_n,
            start => wr_start, is_pixel => wr_is_pixel,
            base_addr => wr_base, n_bytes => wr_n_bytes,

            din       => wr_din,
            din_bytes => wr_din_bytes,
            din_valid => wr_din_valid,
            din_ready => wr_din_ready,

            m_awaddr  => wr_awaddr,
            m_awlen   => wr_awlen,
            m_awid    => wr_awid,
            m_awsize  => wr_awsize,
            m_awburst => wr_awburst,
            m_awlock  => wr_awlock,
            m_awcache => wr_awcache,
            m_awprot  => wr_awprot,
            m_awvalid => wr_awvalid,
            m_awready => wr_awready,

            m_wdata  => wr_wdata,
            m_wstrb  => wr_wstrb,
            m_wlast  => wr_wlast,
            m_wvalid => wr_wvalid,
            m_wready => wr_wready,
            m_wid    => wr_wid,

            m_bresp  => wr_bresp,
            m_bid    => wr_bid,
            m_bvalid => wr_bvalid,
            m_bready => wr_bready,

            busy        => wr_busy,
            done        => wr_done,
            frame_done  => wr_frame_done,
            acc_drained => wr_acc_drained,
            clr         => '0',
            err         => wr_err
        );

end architecture tb;

-- SPDX-License-Identifier: CERN-OHL-S-2.0
--
-- tb_cpcw_top - full-system CPWC harness: cpcw_core plus flat AXI3 ports.
--
-- The HPS hard macro is not simulated.  cpcw_core is the same RTL cpcw_top
-- instantiates, so the LWH2F CSR file, the autonomous sequencer, all three
-- production F2S masters and the complete datapath are exercised end to end
-- by cocotb BFMs.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

library work;
use work.cpcw_pkg.all;

entity tb_cpcw_top is
    port (
        clk   : in std_logic;
        rst_n : in std_logic;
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
        csr_awid    : in  std_logic_vector(11 downto 0);
        csr_awaddr  : in  std_logic_vector(20 downto 0);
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
        csr_araddr  : in  std_logic_vector(20 downto 0);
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
        irq0 : out std_logic;
        irq1 : out std_logic;
        cfg_rows : in unsigned(10 downto 0);
        cfg_cols : in unsigned(8 downto 0);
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
end entity tb_cpcw_top;

architecture tb of tb_cpcw_top is
begin

    u_dut : entity work.cpcw_core
        port map (
            clk_100 => clk,
            rst_n   => rst_n,
            f2s_0_araddr => f2s_0_araddr,
            f2s_0_arlen => f2s_0_arlen,
            f2s_0_arid => f2s_0_arid,
            f2s_0_arsize => f2s_0_arsize,
            f2s_0_arburst => f2s_0_arburst,
            f2s_0_arlock => f2s_0_arlock,
            f2s_0_arcache => f2s_0_arcache,
            f2s_0_arprot => f2s_0_arprot,
            f2s_0_arvalid => f2s_0_arvalid,
            f2s_0_arready => f2s_0_arready,
            f2s_0_rdata => f2s_0_rdata,
            f2s_0_rresp => f2s_0_rresp,
            f2s_0_rlast => f2s_0_rlast,
            f2s_0_rid => f2s_0_rid,
            f2s_0_rvalid => f2s_0_rvalid,
            f2s_0_rready => f2s_0_rready,
            f2s_0_awaddr => f2s_0_awaddr,
            f2s_0_awlen => f2s_0_awlen,
            f2s_0_awid => f2s_0_awid,
            f2s_0_awsize => f2s_0_awsize,
            f2s_0_awburst => f2s_0_awburst,
            f2s_0_awlock => f2s_0_awlock,
            f2s_0_awcache => f2s_0_awcache,
            f2s_0_awprot => f2s_0_awprot,
            f2s_0_awvalid => f2s_0_awvalid,
            f2s_0_awready => f2s_0_awready,
            f2s_0_wdata => f2s_0_wdata,
            f2s_0_wstrb => f2s_0_wstrb,
            f2s_0_wlast => f2s_0_wlast,
            f2s_0_wvalid => f2s_0_wvalid,
            f2s_0_wready => f2s_0_wready,
            f2s_0_wid => f2s_0_wid,
            f2s_0_bresp => f2s_0_bresp,
            f2s_0_bid => f2s_0_bid,
            f2s_0_bvalid => f2s_0_bvalid,
            f2s_0_bready => f2s_0_bready,
            f2s_1_araddr => f2s_1_araddr,
            f2s_1_arlen => f2s_1_arlen,
            f2s_1_arid => f2s_1_arid,
            f2s_1_arsize => f2s_1_arsize,
            f2s_1_arburst => f2s_1_arburst,
            f2s_1_arlock => f2s_1_arlock,
            f2s_1_arcache => f2s_1_arcache,
            f2s_1_arprot => f2s_1_arprot,
            f2s_1_arvalid => f2s_1_arvalid,
            f2s_1_arready => f2s_1_arready,
            f2s_1_rdata => f2s_1_rdata,
            f2s_1_rresp => f2s_1_rresp,
            f2s_1_rlast => f2s_1_rlast,
            f2s_1_rid => f2s_1_rid,
            f2s_1_rvalid => f2s_1_rvalid,
            f2s_1_rready => f2s_1_rready,
            f2s_1_awaddr => f2s_1_awaddr,
            f2s_1_awlen => f2s_1_awlen,
            f2s_1_awid => f2s_1_awid,
            f2s_1_awsize => f2s_1_awsize,
            f2s_1_awburst => f2s_1_awburst,
            f2s_1_awlock => f2s_1_awlock,
            f2s_1_awcache => f2s_1_awcache,
            f2s_1_awprot => f2s_1_awprot,
            f2s_1_awvalid => f2s_1_awvalid,
            f2s_1_awready => f2s_1_awready,
            f2s_1_wdata => f2s_1_wdata,
            f2s_1_wstrb => f2s_1_wstrb,
            f2s_1_wlast => f2s_1_wlast,
            f2s_1_wvalid => f2s_1_wvalid,
            f2s_1_wready => f2s_1_wready,
            f2s_1_wid => f2s_1_wid,
            f2s_1_bresp => f2s_1_bresp,
            f2s_1_bid => f2s_1_bid,
            f2s_1_bvalid => f2s_1_bvalid,
            f2s_1_bready => f2s_1_bready,
            f2s_2_araddr => f2s_2_araddr,
            f2s_2_arlen => f2s_2_arlen,
            f2s_2_arid => f2s_2_arid,
            f2s_2_arsize => f2s_2_arsize,
            f2s_2_arburst => f2s_2_arburst,
            f2s_2_arlock => f2s_2_arlock,
            f2s_2_arcache => f2s_2_arcache,
            f2s_2_arprot => f2s_2_arprot,
            f2s_2_arvalid => f2s_2_arvalid,
            f2s_2_arready => f2s_2_arready,
            f2s_2_rdata => f2s_2_rdata,
            f2s_2_rresp => f2s_2_rresp,
            f2s_2_rlast => f2s_2_rlast,
            f2s_2_rid => f2s_2_rid,
            f2s_2_rvalid => f2s_2_rvalid,
            f2s_2_rready => f2s_2_rready,
            f2s_2_awaddr => f2s_2_awaddr,
            f2s_2_awlen => f2s_2_awlen,
            f2s_2_awid => f2s_2_awid,
            f2s_2_awsize => f2s_2_awsize,
            f2s_2_awburst => f2s_2_awburst,
            f2s_2_awlock => f2s_2_awlock,
            f2s_2_awcache => f2s_2_awcache,
            f2s_2_awprot => f2s_2_awprot,
            f2s_2_awvalid => f2s_2_awvalid,
            f2s_2_awready => f2s_2_awready,
            f2s_2_wdata => f2s_2_wdata,
            f2s_2_wstrb => f2s_2_wstrb,
            f2s_2_wlast => f2s_2_wlast,
            f2s_2_wvalid => f2s_2_wvalid,
            f2s_2_wready => f2s_2_wready,
            f2s_2_wid => f2s_2_wid,
            f2s_2_bresp => f2s_2_bresp,
            f2s_2_bid => f2s_2_bid,
            f2s_2_bvalid => f2s_2_bvalid,
            f2s_2_bready => f2s_2_bready,
            lwh2f_awid => csr_awid,
            lwh2f_awaddr => csr_awaddr,
            lwh2f_awlen => csr_awlen,
            lwh2f_awsize => csr_awsize,
            lwh2f_awburst => csr_awburst,
            lwh2f_awlock => csr_awlock,
            lwh2f_awcache => csr_awcache,
            lwh2f_awprot => csr_awprot,
            lwh2f_awvalid => csr_awvalid,
            lwh2f_awready => csr_awready,
            lwh2f_wid => csr_wid,
            lwh2f_wdata => csr_wdata,
            lwh2f_wstrb => csr_wstrb,
            lwh2f_wlast => csr_wlast,
            lwh2f_wvalid => csr_wvalid,
            lwh2f_wready => csr_wready,
            lwh2f_bid => csr_bid,
            lwh2f_bresp => csr_bresp,
            lwh2f_bvalid => csr_bvalid,
            lwh2f_bready => csr_bready,
            lwh2f_arid => csr_arid,
            lwh2f_araddr => csr_araddr,
            lwh2f_arlen => csr_arlen,
            lwh2f_arsize => csr_arsize,
            lwh2f_arburst => csr_arburst,
            lwh2f_arlock => csr_arlock,
            lwh2f_arcache => csr_arcache,
            lwh2f_arprot => csr_arprot,
            lwh2f_arvalid => csr_arvalid,
            lwh2f_arready => csr_arready,
            lwh2f_rid => csr_rid,
            lwh2f_rdata => csr_rdata,
            lwh2f_rresp => csr_rresp,
            lwh2f_rlast => csr_rlast,
            lwh2f_rvalid => csr_rvalid,
            lwh2f_rready => csr_rready,
            irq0 => irq0,
            irq1 => irq1,
            cfg_rows => cfg_rows,
            cfg_cols => cfg_cols,
            dbg_frame_seq => dbg_frame_seq,
            dbg_angle_seq => dbg_angle_seq,
            dbg_busy => dbg_busy,
            dbg_err => dbg_err,
            dbg_seq_state => dbg_seq_state,
            dbg_pix_l => dbg_pix_l, dbg_pix_base => dbg_pix_base,
            dbg_pix_en => dbg_pix_en, dbg_pix_row => dbg_pix_row,
            dbg_pbuf_n => dbg_pbuf_n,
            dbg_f2s0_busy => dbg_f2s0_busy, dbg_f2s0_done => dbg_f2s0_done,
            dbg_f2s0_rows => dbg_f2s0_rows, dbg_fill_act => dbg_fill_act,
            dbg_fill_k => dbg_fill_k, dbg_pix_all_done => dbg_pix_all_done,
            dbg_pw_state => dbg_pw_state, dbg_pix_fed => dbg_pix_fed,
            dbg_px_beats => dbg_px_beats,
            dbg_env_pulses => dbg_env_pulses, dbg_frame_peak => dbg_frame_peak,
            dbg_override => dbg_override, dbg_pcol => dbg_pcol,
            dbg_pacc => dbg_pacc, dbg_rf_l => dbg_rf_l, dbg_f2s0_base => dbg_f2s0_base,
            dbg_pacc_min => dbg_pacc_min, dbg_pacc_max => dbg_pacc_max,
            dbg_init_done => dbg_init_done
        );

end architecture tb;

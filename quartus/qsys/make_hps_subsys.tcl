# SPDX-License-Identifier: CERN-OHL-S-2.0
#
# Generate quartus/qsys/hps_subsys.qsys -- the Cyclone V HPS subsystem for the
# DE0-Nano-SoC (5CSEMA4U23C6, Cyclone V SE A4).
#
# This file is the *source* of the Platform Designer system. The .qsys it writes
# is committed next to it so the build works without re-running the generator,
# but every parameter is set here exactly once, in one place, with the citation
# for the value. Regenerate with:
#
#   cd quartus/qsys
#   $QUARTUS_ROOTDIR/sopc_builder/bin/qsys-script --script=make_hps_subsys.tcl
#   $QUARTUS_ROOTDIR/sopc_builder/bin/qsys-generate hps_subsys.qsys \
#       --synthesis=VHDL \
#       --output-directory=../output_files/hps_subsys
#
# ($QUARTUS_ROOTDIR is /media/igli/externaldrive/quarts_lite_edition/quartus.
# qsys-script writes hps_subsys.qsys into the current directory, which is why
# the generator is run from quartus/qsys and not from the repository root.)
#
# What the system contains, and nothing else:
#
#   clk_50   clock_source   the 50 MHz board oscillator (PIN_V11) as a top pin
#   pll_0    altera_pll     50 -> 100 MHz, one output counter, locked exported
#   hps_0    altera_hps     the HPS, 3 x 64-bit AXI-3 F2S, LWH2F, f2h_irq0/1
#
# Every HPS bridge clock is driven directly by pll_0.outclk0 (clk_100). No
# width adapter and no clock-crossing adapter is instantiated, so the generated
# system is exactly the hard macro plus its pins -- no fabric bloat hiding in
# the interconnect (ADR-0002 invariant 1, ADR-0003 section 8).
#
# Device facts used below:
#   * HPS DDR3: 1 GB, 32-bit, two ISSI IS43TR16256A x16 devices on one
#     address/command bus, 400 MHz target. de0-nano-soc-manual p.36 (Table 3-17),
#     schematic sheet 04 (HPS_DDR3_ADDR[14:0], DQ[31:0], DQS[3:0]).
#     IS43TR16256A = 4 Gb, 256M x 16, 15 row / 10 column / 3 bank.
#   * HPS_CLK1 (PIN_E20) is 25 MHz, and it is the SDRAM PLL's reference clock
#     (de0-nano-soc-manual p.22, Table 3-5; docs/ARCHITECTURE.md). altera_hps
#     defaults REF_CLK_FREQ to 125 MHz, which is what made the EMIF PLL solver
#     emit DENOM 4 / NUMER 31. See REF_CLK_FREQ below.
#   * EMAC1 at 0xFF702000, UART0 at 0xFFC02000, SDMMC at 0xFF704000:
#     cyclone-v-trm chapter 2 p.2-18/2-19. All three are bonused to HPS I/O
#     Set 0 on this board; nothing is muxed to the FPGA.
#   * Interrupts: f2h_irq0 is GIC 40..71 and f2h_irq1 is GIC 72..103 in the
#     Cyclone V HPS (altera_hps_hw.tcl: f2h_irq_0_irq_rx_offset_40 /
#     f2h_irq_32_irq_rx_offset_72). The project drives f2h_irq0[1:0].
#
# Rising-edge values are 400 MHz JEDEC DDR3-800x minima for a 4 Gb x16 part;
# every one of them is conservative for the IS43TR16256A (-125 grade).

package require -exact qsys 16.1

create_system hps_subsys

set_project_property DEVICE_FAMILY "Cyclone V"
set_project_property DEVICE 5CSEMA4U23C6

# ---------------------------------------------------------------------------
# 50 MHz board oscillator as a top-level clock pin.
#
# clock_source is the Platform Designer idiom for "this clock comes from a pin":
# its clk_in/clk_in_reset interfaces become the system's top-level ports and its
# clk/clk_reset outputs drive the instances. It generates no logic.
# ---------------------------------------------------------------------------
add_instance clk_50 clock_source
set_instance_parameter_value clk_50 clockFrequency 50000000
set_instance_parameter_value clk_50 clockFrequencyKnown true
set_instance_parameter_value clk_50 resetSynchronousEdges NONE

add_interface clk_50_pin clock sink
set_interface_property clk_50_pin EXPORT_OF clk_50.clk_in
add_interface rst_50_pin reset sink
set_interface_property rst_50_pin EXPORT_OF clk_50.clk_in_reset

# ---------------------------------------------------------------------------
# 50 -> 100 MHz. Integer-N, direct mode, c0 only.
#
# The HPS's own 25 MHz reference (HPS_CLK1, PIN_E20) is not in the fabric
# netlist at all: the HPS clock manager is programmed by the preloader from
# hps_isw_handoff/. This PLL only feeds the FPGA-side bridge ports.
# ---------------------------------------------------------------------------
add_instance pll_0 altera_pll
set_instance_parameter_value pll_0 gui_reference_clock_frequency 50.0
set_instance_parameter_value pll_0 gui_number_of_clocks 1
set_instance_parameter_value pll_0 gui_output_clock_frequency0 100.0
set_instance_parameter_value pll_0 gui_duty_cycle0 50
set_instance_parameter_value pll_0 gui_phase_shift0 0
set_instance_parameter_value pll_0 gui_use_locked 1
set_instance_parameter_value pll_0 gui_operation_mode direct
set_instance_parameter_value pll_0 gui_pll_mode "Integer-N PLL"
set_instance_parameter_value pll_0 gui_pll_auto_reset "Off"
set_instance_parameter_value pll_0 gui_pll_bandwidth_preset "Auto"
set_instance_parameter_value pll_0 gui_en_reconf 0

add_connection clk_50.clk pll_0.refclk
add_connection clk_50.clk_reset pll_0.reset

# ---------------------------------------------------------------------------
# The HPS.
# ---------------------------------------------------------------------------
add_instance hps_0 altera_hps

# --- FPGA-to-SDRAM: three 64-bit AXI-3 masters -----------------------------
# F2S_0 RF read, F2S_1 CPWC int32 read, F2S_2 pixel/accumulator write
# (ADR-0002 invariant 2). AXI-3, not AXI-4: the MPFE ports are AXI3
# (cyclone-v-trm 11 p.12-30, Table 12-18). The list length *is* the port count.
set_instance_parameter_value hps_0 F2SDRAM_Type  {"AXI-3" "AXI-3" "AXI-3"}
set_instance_parameter_value hps_0 F2SDRAM_Width {64 64 64}

# --- Lightweight HPS-to-FPGA: the CSR window at 0xFF200000 ------------------
set_instance_parameter_value hps_0 LWH2F_Enable true

# --- Interrupts: f2h_irq0[1:0] -> GIC 40/41, f2h_irq1 left low ---------------
set_instance_parameter_value hps_0 F2SINTERRUPT_Enable true

# --- SDRAM PLL reference: 25 MHz, not the 125 MHz default -------------------
# The board drives 25 MHz into HPS_CLK1 (PIN_E20), HPS_CLK2 (PIN_D20) is the
# second 25 MHz input (de0-nano-soc-manual p.22, Table 3-5; docs/ARCHITECTURE.md).
# altera_hps defaults REF_CLK_FREQ to 125.0 and the EMIF PLL solver *believes*
# it: with MEM_CLK_FREQ 400.0 it emitted PLL_MEM_CLK_DIV 4 / MULT 31, i.e.
# 125/5 * 32 = 800 MHz VCO, and cv_bsp_generator turns that into
# VCO_DENOM 4 / NUMER 31 = 25/5 * 32 = 160 MHz -> 80 MHz SDRAM, five times
# below the EMIF's timing. Declaring the real 25 MHz makes the same solver emit
# DIV 0 / MULT 31 -> 25 * 32 = 800 MHz VCO and 400 MHz SDRAM after the /2.
# This is the ONLY reason the handoff disagreed with the board reference.
set_instance_parameter_value hps_0 REF_CLK_FREQ 25.0

# --- No unused fabric-facing HPS interfaces --------------------------------
set_instance_parameter_value hps_0 F2S_Width 0
set_instance_parameter_value hps_0 S2F_Width 0
set_instance_parameter_value hps_0 MPU_EVENTS_Enable 0
set_instance_parameter_value hps_0 GP_Enable 0
set_instance_parameter_value hps_0 DEBUGAPB_Enable 0
set_instance_parameter_value hps_0 STM_Enable 0
set_instance_parameter_value hps_0 CTI_Enable 0
set_instance_parameter_value hps_0 TPIUFPGA_Enable 0
set_instance_parameter_value hps_0 BOOTFROMFPGA_Enable 0
set_instance_parameter_value hps_0 TEST_Enable 0
set_instance_parameter_value hps_0 HLGPI_Enable 0
set_instance_parameter_value hps_0 BONDING_OUT_ENABLED 0
set_instance_parameter_value hps_0 DMA_Enable {No No No No No No No No}

# --- HPS peripheral pin muxing --------------------------------------------
# Only what the board actually wires: UART0 (FT232R), EMAC1 (KSZ9031 RGMII),
# SDMMC (x4 microSD). Everything else stays Unused so the preloader handoff
# does not claim pins the board does not have (and must never drive).
#
# USB0 is deliberately Unused: Platform Designer rejects "SDIO (HPS I/O Set 0)
# + USB0 (HPS I/O Set 0)" as a pin conflict on this device ("The selected
# peripherals 'SDIO' and 'USB0' are conflicting"). Resolving it needs the TRM
# pin-mux chapter, which is a separate change; the SD card is the boot medium
# and wins.
set_instance_parameter_value hps_0 UART0_PinMuxing "HPS I/O Set 0"
set_instance_parameter_value hps_0 UART0_Mode       "No Flow Control"
set_instance_parameter_value hps_0 EMAC1_PinMuxing "HPS I/O Set 0"
set_instance_parameter_value hps_0 EMAC1_Mode       "RGMII"
set_instance_parameter_value hps_0 SDIO_PinMuxing  "HPS I/O Set 0"
set_instance_parameter_value hps_0 SDIO_Mode       "4-bit Data"

# ---------------------------------------------------------------------------
# HPS DDR3: 2 x ISSI IS43TR16256A (4 Gb, 256M x 16) on a 32-bit bus @ 400 MHz.
#
# Discrete x16 devices, one rank, one differential clock pair, DM and
# differential DQS present (schematic sheet 04 lists HPS_DDR3_DM[3:0] and
# HPS_DDR3_DQS_P/N[3:0]). MEM_DQ_PER_DQS is fixed at 8 by the tool, so four
# DQS groups cover the 32 DQ bits -- two per x16 device, as the package has.
# ---------------------------------------------------------------------------
set_instance_parameter_value hps_0 MEM_TYPE              "DDR3"
set_instance_parameter_value hps_0 MEM_VENDOR            "Other"
set_instance_parameter_value hps_0 MEM_DEVICE            "IS43TR16256A"
set_instance_parameter_value hps_0 MEM_FORMAT            "DISCRETE"
set_instance_parameter_value hps_0 MEM_VOLTAGE           "1.5V DDR3"
set_instance_parameter_value hps_0 MEM_CLK_FREQ          400.0
set_instance_parameter_value hps_0 MEM_CLK_FREQ_MAX      400.0
set_instance_parameter_value hps_0 MEM_NUMBER_OF_DIMMS   1
set_instance_parameter_value hps_0 MEM_NUMBER_OF_RANKS_PER_DIMM 1
set_instance_parameter_value hps_0 MEM_CK_WIDTH          1
set_instance_parameter_value hps_0 MEM_CS_WIDTH          1
set_instance_parameter_value hps_0 MEM_DQ_WIDTH          32
set_instance_parameter_value hps_0 MEM_DQ_PER_DQS        8
set_instance_parameter_value hps_0 MEM_BANKADDR_WIDTH    3
set_instance_parameter_value hps_0 MEM_COL_ADDR_WIDTH    10
set_instance_parameter_value hps_0 MEM_ROW_ADDR_WIDTH    15
set_instance_parameter_value hps_0 MEM_IF_DM_PINS_EN     1
set_instance_parameter_value hps_0 MEM_IF_DQSN_EN        1
set_instance_parameter_value hps_0 MEM_MIRROR_ADDRESSING 0

# JEDEC DDR3-800 timing for a 4 Gb x16 part at tCK = 2.5 ns.
#   CL 6        : 6 x 2.5 ns = 15.0 ns >= tAA/tRCD 13.75 ns (CL5 would not be)
#   tRCD/tRP    : 13.75 ns
#   tRAS        : 35 ns          tRC = tRAS + tRP = 48.75 ns
#   tRFC        : 260 ns         (4 Gb density)
#   tRRD/tRTP   : max(4 nCK, 6 / 7.5 ns) = 10 ns at 400 MHz
#   tFAW        : 40 ns          (8-bank 4 Gb x16)
#   tWR 15 ns, tWTR 4 nCK, tMRD 4 nCK, tREFI 7.8 us, tINIT 500 us
set_instance_parameter_value hps_0 MEM_TCL         6
set_instance_parameter_value hps_0 MEM_TRCD_NS     13.75
set_instance_parameter_value hps_0 MEM_TRP_NS      13.75
set_instance_parameter_value hps_0 MEM_TRAS_NS     35.0
set_instance_parameter_value hps_0 MEM_TRFC_NS     260.0
set_instance_parameter_value hps_0 MEM_TRRD_NS     10.0
set_instance_parameter_value hps_0 MEM_TRTP_NS     10.0
set_instance_parameter_value hps_0 MEM_TFAW_NS     40.0
set_instance_parameter_value hps_0 MEM_TWR_NS      15.0
set_instance_parameter_value hps_0 MEM_TWTR        4
set_instance_parameter_value hps_0 MEM_TMRD_CK     4
set_instance_parameter_value hps_0 MEM_TREFI_US    7.8
set_instance_parameter_value hps_0 MEM_TINIT_US    500
set_instance_parameter_value hps_0 MEM_ATCL        "Disabled"
set_instance_parameter_value hps_0 MEM_SRT         "Normal"
set_instance_parameter_value hps_0 MEM_PD          "DLL off"
set_instance_parameter_value hps_0 MEM_DRV_STR     "RZQ/6"
set_instance_parameter_value hps_0 MEM_RTT_NOM     "ODT Disabled"
set_instance_parameter_value hps_0 MEM_RTT_WR      "Dynamic ODT off"
set_instance_parameter_value hps_0 MEM_ASR         "Manual"
set_instance_parameter_value hps_0 TIMING_TDQSCK  400
set_instance_parameter_value hps_0 TIMING_TDQSS   0.25
set_instance_parameter_value hps_0 TIMING_TDSH    0.2
set_instance_parameter_value hps_0 TIMING_TDSS    0.2
set_instance_parameter_value hps_0 TIMING_TIH     275
set_instance_parameter_value hps_0 TIMING_TIS     200
set_instance_parameter_value hps_0 TIMING_TDQSQ   200
set_instance_parameter_value hps_0 TIMING_TDH     150
set_instance_parameter_value hps_0 TIMING_TDS     75
set_instance_parameter_value hps_0 TIMING_TQH     0.38
set_instance_parameter_value hps_0 TIMING_TQSH    0.38

# --- Bridge clocking: every port on clk_100, no adapters -------------------
add_connection pll_0.outclk0 hps_0.f2h_sdram0_clock
add_connection pll_0.outclk0 hps_0.f2h_sdram1_clock
add_connection pll_0.outclk0 hps_0.f2h_sdram2_clock
add_connection pll_0.outclk0 hps_0.h2f_lw_axi_clock

# The HPS drives h2f_reset (a reset *source* into the fabric) so the datapath
# can use the same reset as the hard processor. It is exported, not connected
# here, because the consumer is the top-level RTL, not another Qsys block.

# ---------------------------------------------------------------------------
# Boundary exports.
#
# Qsys only turns an unconnected *conduit* into a top-level port by itself; a
# clock, reset, AXI or interrupt interface has to be named and exported
# explicitly, otherwise it is silently dropped from the generated entity (which
# is how a "successful" generation produced a system with no F2S ports at all).
# All exports are declared here, after every instance and connection, because a
# boundary interface declared before its internal interface is connected does
# not survive the later connection.
#
#   dir="start" : the internal interface is a source (master / output)
#   dir="end"   : the internal interface is a sink   (slave  / input)
# ---------------------------------------------------------------------------

# 100 MHz fabric clock, out to the datapath and to the SDC.
add_interface clk_100 clock source
set_interface_property clk_100 EXPORT_OF pll_0.outclk0

# PLL lock, so the top level can gate rst_n on a running clock.
add_interface pll_locked conduit start
set_interface_property pll_locked EXPORT_OF pll_0.locked

# Three FPGA-to-SDRAM AXI-3 masters: the fabric drives, the HPS terminates.
add_interface f2s_0 axi end
set_interface_property f2s_0 EXPORT_OF hps_0.f2h_sdram0_data
add_interface f2s_1 axi end
set_interface_property f2s_1 EXPORT_OF hps_0.f2h_sdram1_data
add_interface f2s_2 axi end
set_interface_property f2s_2 EXPORT_OF hps_0.f2h_sdram2_data

# Lightweight HPS-to-FPGA: the HPS drives, the fabric CSR block terminates.
add_interface lwh2f axi start
set_interface_property lwh2f EXPORT_OF hps_0.h2f_lw_axi_master

# FPGA-to-HPS interrupts. f2h_irq0 covers GIC 40..71 on this device; the
# project only drives bits [1:0]. f2h_irq1 (GIC 72..103) is exported too but
# tied low by the fabric: leaving it unexported leaves an unclocked irq_mapper
# in the system.
add_interface f2h_irq0 interrupt end
set_interface_property f2h_irq0 EXPORT_OF hps_0.f2h_irq0
add_interface f2h_irq1 interrupt end
set_interface_property f2h_irq1 EXPORT_OF hps_0.f2h_irq1

# HPS peripheral I/O. Even when a peripheral is muxed to HPS I/O (rather than to
# the FPGA), the pins appear as a conduit and must reach top-level ports: the
# fitter rejects the design otherwise ("HPS atom port ... must be connected to a
# top-level pin"). On this board those pins are dedicated HPS pins, so they need
# no .qsf location assignment -- only a top-level port.
add_interface hps_io conduit end
set_interface_property hps_io EXPORT_OF hps_0.hps_io

# HPS cold/warm reset into the fabric.
add_interface h2f_reset reset start
set_interface_property h2f_reset EXPORT_OF hps_0.h2f_reset

save_system hps_subsys.qsys
puts "make_hps_subsys: wrote hps_subsys.qsys"

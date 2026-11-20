# SDC for the Cyclone V fabric on the DE0-Nano-SoC.
#
# One 50 MHz board oscillator feeds the Platform Designer PLL (altera_pll,
# 50 -> 100 MHz) whose c0 output is the project's only datapath clock
# (ADR-0002 invariant 1). The same net drives the HPS F2S_0/1/2 and LWH2F bridge
# clocks, so the whole fabric is one timing domain.
#
# Quartus reads this file as Tcl, so it checks itself: if the 100 MHz output
# ever stops being derived (a renamed PLL, a PLL that fell out of the netlist, a
# changed multiply), the post_message below fires instead of leaving the
# datapath silently unconstrained.

# FPGA_CLK1_50: 50 MHz, PIN_V11, bank 3B, 3.3-V LVTTL.
create_clock -name clk_50 -period 20.000 -waveform {0.000 10.000} \
    [get_ports FPGA_CLK1_50]

derive_pll_clocks
derive_clock_uncertainty

# ---------------------------------------------------------------------------
# The 100 MHz fabric clock is the PLL output counter's divider (10.000 ns).
# Both the legacy ALTPLL megafunction and the altera_pll IP end in a
# PLL_OUTPUT_COUNTER divider, so one wildcard covers both spellings; the period
# is verified rather than trusted.
# ---------------------------------------------------------------------------
set clk_100 [get_clocks -nowarn {*PLL_OUTPUT_COUNTER|divclk}]
if {[llength $clk_100] == 0} {
    set clk_100 [get_clocks -nowarn {*altpll_component|auto_generated|pll1|clk\[0\]}]
}
if {[llength $clk_100] == 0} {
    set clk_100 [get_clocks -nowarn {*altera_pll*|*clk\[0\]}]
}

if {[llength $clk_100] != 1} {
    post_message -type critical_warning \
        "nano_soc_us.sdc: could not identify the 100 MHz PLL output clock; the datapath is unconstrained"
} elseif {[expr {abs([get_clock_info -period $clk_100] - 10.0)}] > 0.001} {
    post_message -type critical_warning \
        "nano_soc_us.sdc: PLL output is [get_clock_info -period $clk_100] ns, expected 10.000 ns (100 MHz)"
} else {
    post_message -type info \
        "nano_soc_us.sdc: fabric clock [get_clock_info -name $clk_100] = [get_clock_info -period $clk_100] ns"
}

if {[llength $clk_100] == 1} {
    # The LED outputs have no external timing contract: they drive indicator
    # LEDs, and the pad alone would be the critical path of the design. Cut the
    # path *to the port*; everything up to the last register stays timed.
    set_false_path -to [get_ports {LED[*]}]

    # KEY0 is an asynchronous push-button captured by the reset synchroniser.
    set_false_path -from [get_ports KEY0]

    # HPS DDR3: the EMIF SDC from the Qsys .qip owns those paths, including the
    # oct_rzqin pad. Cut the pin-to-EMIF path here so this file cannot fight it.
    set_false_path -from [get_ports HPS_DDR3_RZQ]
}

# No set_clock_groups here: clk_100 is *derived* from clk_50 through the PLL, so
# the two are synchronous by construction. Declaring them asynchronous would
# delete the only inter-clock path analysis the design has.

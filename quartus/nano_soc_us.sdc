# SDC for the Cyclone V fabric on the DE0-Nano-SoC.
#
# One 50 MHz board oscillator feeds an ALTPLL whose c0 output is the project's
# only datapath clock (100 MHz, ADR-0002). Every other clock in the project is
# derived from these two, so this file is deliberately small: create_clock for
# the pin, derive_pll_clocks for the fabric clock, derive_clock_uncertainty for
# jitter and OCV.
#
# Quartus reads this file as Tcl, so it checks itself: if the 100 MHz output ever
# stops being derived (a renamed PLL implementation, a PLL that fell out of the
# netlist, a changed multiply), the post_message below fires instead of leaving
# the LEDs silently unconstrained.

# FPGA_CLK1_50: 50 MHz, PIN_V11, bank 3B, 3.3-V LVTTL.
create_clock -name clk_50 -period 20.000 -waveform {0.000 10.000} \
    [get_ports FPGA_CLK1_50]

derive_pll_clocks
derive_clock_uncertainty

# ---------------------------------------------------------------------------
# The 100 MHz fabric clock is the PLL output counter's divider (10.000 ns).
# Quartus 25.1 names it
#   pll|auto_generated|generic_pll1~PLL_OUTPUT_COUNTER|divclk
# which is an implementation name, so it is matched with a wildcard and verified
# by period rather than trusted. The old `altpll_component|auto_generated|...
# |clk[0]` spelling is kept as a fallback for the classic megafunction flow.
# ---------------------------------------------------------------------------
set clk_100 [get_clocks -nowarn {*PLL_OUTPUT_COUNTER|divclk}]
if {[llength $clk_100] == 0} {
    set clk_100 [get_clocks -nowarn {*altpll_component|auto_generated|pll1|clk\[0\]}]
}

if {[llength $clk_100] != 1} {
    post_message -type critical_warning \
        "nano_soc_us.sdc: could not identify the 100 MHz PLL output clock; LED output timing is unconstrained"
} elseif {[expr {abs([get_clock_info -period $clk_100] - 10.0)}] > 0.001} {
    post_message -type critical_warning \
        "nano_soc_us.sdc: PLL output is [get_clock_info -period $clk_100] ns, expected 10.000 ns (100 MHz)"
} else {
    post_message -type info \
        "nano_soc_us.sdc: fabric clock [get_clock_info -name $clk_100] = [get_clock_info -period $clk_100] ns"
}

if {[llength $clk_100] == 1} {
    # The LED outputs have no external timing contract: they drive an indicator
    # LED at 0.745 Hz. At the slow 85 C corner the pad alone costs 6.8 ns, which
    # would be the critical path of the whole design for no reason, so the path
    # *to the port* is cut. Everything up to the last register stays timed.
    set_false_path -to [get_ports {LED[*]}]

    # KEY0 is an asynchronous push-button captured by 2-FF synchronisers. A real
    # input delay would be fiction.
    set_false_path -from [get_ports KEY0]
}

# No set_clock_groups here: clk_100 is *derived* from clk_50 through the PLL, so
# the two are synchronous by construction. Declaring them asynchronous would
# delete the only inter-clock path analysis the design has.

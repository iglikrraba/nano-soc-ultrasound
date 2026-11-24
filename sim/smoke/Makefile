# Harness self-test. Run from the repository root:
#   uv run make -C sim/smoke
#   uv run make -C sim/smoke check   # -Wall -Werror analysis + elaboration
SIM ?= ghdl
TOPLEVEL_LANG = vhdl
GHDL ?= ghdl

.DEFAULT_GOAL := sim

VHDL_SOURCES = $(CURDIR)/dut.vhd
TOPLEVEL = dut
MODULE = test_dut

GHDL_ARGS += --std=08

.PHONY: check
check:
	rm -rf $(CURDIR)/sim_build/check_work
	mkdir -p $(CURDIR)/sim_build/check_work
	$(GHDL) -a --std=08 -Wall -Werror --workdir=$(CURDIR)/sim_build/check_work $(VHDL_SOURCES)
	$(GHDL) -e --std=08 -Werror --workdir=$(CURDIR)/sim_build/check_work $(TOPLEVEL)

include $(shell cocotb-config --makefiles)/Makefile.sim

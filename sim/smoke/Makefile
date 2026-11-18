# Harness self-test. Run from the repository root:
#   uv run make -C sim/smoke
SIM ?= ghdl
TOPLEVEL_LANG = vhdl

VHDL_SOURCES = $(CURDIR)/dut.vhd
TOPLEVEL = dut
MODULE = test_dut

GHDL_ARGS += --std=08

include $(shell cocotb-config --makefiles)/Makefile.sim

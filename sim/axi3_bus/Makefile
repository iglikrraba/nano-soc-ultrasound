# AXI3 bus regression: GHDL + cocotb.
#
#   make -C sim/axi3_bus
#
# Three links share one 100 MHz clock: the LWH2F CSR slave, the F2S_0 RF read
# DMA and the F2S_2 dual-stream write DMA. The cocotb module supplies the AXI3
# master BFM for the CSR link and the randomized SDRAM slave BFMs for the two
# DMA links.
SIM ?= ghdl
TOPLEVEL_LANG = vhdl
GHDL ?= ghdl

.DEFAULT_GOAL := sim

REPO := $(abspath $(CURDIR)/../..)

VHDL_SOURCES = $(REPO)/rtl/pkg/cpcw_pkg.vhd \
               $(REPO)/rtl/pkg/cpcw_defaults_pkg.vhd \
               $(REPO)/rtl/bus/axi3_csr_slave.vhd \
               $(REPO)/rtl/csr/cpcw_csr.vhd \
               $(REPO)/rtl/bus/axi3_dma_read.vhd \
               $(REPO)/rtl/bus/axi3_dma_write.vhd \
               $(CURDIR)/tb_axi3_bus.vhd

TOPLEVEL = tb_axi3_bus
COCOTB_TEST_MODULES = test_axi3_bus

GHDL_ARGS += --std=08

# The cocotb module lives next to the harness.
export PYTHONPATH := $(CURDIR):$(PYTHONPATH)

# Static check: analyse the whole source set with every GHDL warning enabled and
# treated as an error, then elaborate the top. No simulation, no BFMs.
.PHONY: check
check:
	rm -rf $(CURDIR)/sim_build/check_work
	mkdir -p $(CURDIR)/sim_build/check_work
	$(GHDL) -a --std=08 -Wall -Werror --workdir=$(CURDIR)/sim_build/check_work $(VHDL_SOURCES)
	$(GHDL) -e --std=08 -Werror --workdir=$(CURDIR)/sim_build/check_work $(TOPLEVEL)

include $(shell cocotb-config --makefiles)/Makefile.sim

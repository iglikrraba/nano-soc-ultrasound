# cpcw_top: the complete autonomous system, end to end.
#
#   uv run make -C sim/cpcw_top              # scaled-row smoke frame (fast)
#   CPCW_TOP_SLOW=1 uv run make -C sim/cpcw_top   # full 256 x 768 frame
#
# The DUT is cpcw_core, the same entity cpcw_top instantiates around the HPS
# hard macro, so the LWH2F CSR file, the sequencer, all three production AXI3
# F2S masters and the whole datapath are the production RTL.
SIM ?= ghdl
TOPLEVEL_LANG = vhdl
GHDL ?= ghdl

.DEFAULT_GOAL := sim

REPO := $(abspath $(CURDIR)/../..)

VHDL_SOURCES = $(REPO)/rtl/pkg/cpcw_pkg.vhd \
               $(REPO)/rtl/pkg/cpcw_defaults_pkg.vhd \
               $(REPO)/rtl/dsp/signed_mul_pipe.vhd \
               $(REPO)/rtl/dsp/sqrt_pipe.vhd \
               $(REPO)/rtl/dsp/tx_steer.vhd \
               $(REPO)/rtl/das/das_lane.vhd \
               $(REPO)/rtl/das/adder_tree16.vhd \
               $(REPO)/rtl/das/das_array.vhd \
               $(REPO)/rtl/mem/rf_lane_bank.vhd \
               $(REPO)/rtl/mem/rf_ring.vhd \
               $(REPO)/rtl/mem/row_geom_table.vhd \
               $(REPO)/rtl/mem/row_apod_lut.vhd \
               $(REPO)/rtl/mem/hilbert_linebuf.vhd \
               $(REPO)/rtl/dsp/hilbert_fir.vhd \
               $(REPO)/rtl/dsp/envelope.vhd \
               $(REPO)/rtl/dsp/log2_lut.vhd \
               $(REPO)/rtl/bus/axi3_csr_slave.vhd \
               $(REPO)/rtl/bus/axi3_dma_read.vhd \
               $(REPO)/rtl/bus/axi3_dma_write.vhd \
               $(REPO)/rtl/csr/cpcw_csr.vhd \
               $(REPO)/rtl/ctrl/cpcw_sequencer.vhd \
               $(REPO)/rtl/top/cpcw_core.vhd \
               $(CURDIR)/tb_cpcw_top.vhd
TOPLEVEL = tb_cpcw_top
COCOTB_TEST_MODULES = test_cpcw_top

GHDL_ARGS += --std=08
SIM_ARGS += --ieee-asserts=disable-at-0

export PYTHONPATH := $(CURDIR):$(REPO):$(PYTHONPATH)

.PHONY: check
check:
	rm -rf $(CURDIR)/sim_build/check_work
	mkdir -p $(CURDIR)/sim_build/check_work
	$(GHDL) -a --std=08 -Wall -Werror --workdir=$(CURDIR)/sim_build/check_work $(VHDL_SOURCES)
	$(GHDL) -e --std=08 -Werror --workdir=$(CURDIR)/sim_build/check_work $(TOPLEVEL)

include $(shell cocotb-config --makefiles)/Makefile.sim

# hilbert_log: the post-DAS chain, end to end.
#
#   hilbert_linebuf -> hilbert_fir -> envelope -> log2_lut
#
# Run from the repository root:
#   uv run make -C sim/hilbert_log
# or with the project virtualenv on PATH:
#   make -C sim/hilbert_log
#
# `make check` analyses the same source set with every GHDL warning enabled
# and -Werror, so a width truncation cannot slip into the regression silently.
#
# The golden vectors are read-only: sim/hilbert_log never writes outside its
# own directory. test_hilbert_log.py looks for $HILBERT_LOG_VECTORS, then
# sim/hilbert_log/vectors/, then the checkout's host/out/vectors/, then the
# main checkout behind a linked worktree (git --git-common-dir).
SIM ?= ghdl
TOPLEVEL_LANG = vhdl
GHDL ?= ghdl

.DEFAULT_GOAL := sim

REPO := $(abspath $(CURDIR)/../..)

VHDL_SOURCES = $(REPO)/rtl/pkg/cpcw_pkg.vhd \
               $(REPO)/rtl/dsp/signed_mul_pipe.vhd \
               $(REPO)/rtl/dsp/sqrt_pipe.vhd \
               $(REPO)/rtl/mem/hilbert_linebuf.vhd \
               $(REPO)/rtl/dsp/hilbert_fir.vhd \
               $(REPO)/rtl/dsp/envelope.vhd \
               $(REPO)/rtl/dsp/log2_lut.vhd \
               $(CURDIR)/tb_hilbert_log.vhd
TOPLEVEL = tb_hilbert_log
COCOTB_TEST_MODULES = test_hilbert_log

GHDL_ARGS += --std=08

# The ports are 'U' until cocotb drives them at time 0; the line buffer's bank
# compare and the rotation's to_integer() then emit numeric_std metavalue
# warnings before the first clock edge. They are an artefact of starting a
# synchronous TB mid-cycle, not a design warning, so drop only the t=0 ones.
# SIM_ARGS lands after the top-level unit, which is where GHDL accepts it.
SIM_ARGS += --ieee-asserts=disable-at-0

# The cocotb module lives next to the harness; the repo root is on the path so
# host/ref_fixed.py is importable as the specification of record.
export PYTHONPATH := $(CURDIR):$(REPO):$(PYTHONPATH)

.PHONY: check
check:
	rm -rf $(CURDIR)/sim_build/check_work
	mkdir -p $(CURDIR)/sim_build/check_work
	$(GHDL) -a --std=08 -Wall -Werror --workdir=$(CURDIR)/sim_build/check_work $(VHDL_SOURCES)
	$(GHDL) -e --std=08 -Werror --workdir=$(CURDIR)/sim_build/check_work $(TOPLEVEL)

include $(shell cocotb-config --makefiles)/Makefile.sim

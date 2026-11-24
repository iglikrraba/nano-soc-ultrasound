# sqrt_pipe: GHDL + cocotb. One harness, three instances:
#   33 -> 17 DAS delay with ROUND_TO_NEAREST=true and =false (shared inputs),
#   plus the 37 -> 18 envelope core.
#
# Run from the repository root:
#   uv run make -C sim/sqrt_pipe
# or with the project virtualenv on PATH:
#   make -C sim/sqrt_pipe
SIM ?= ghdl
TOPLEVEL_LANG = vhdl
GHDL ?= ghdl

.DEFAULT_GOAL := sim

REPO := $(abspath $(CURDIR)/../..)

VHDL_SOURCES = $(REPO)/rtl/dsp/sqrt_pipe.vhd \
               $(CURDIR)/tb_sqrt_pipe.vhd
TOPLEVEL = tb_sqrt_pipe
MODULE = test_sqrt_pipe

GHDL_ARGS += --std=08

# The cocotb module lives next to the harness; the repo root is on the path so
# the vector generator can be imported.
export PYTHONPATH := $(CURDIR):$(REPO):$(PYTHONPATH)

# The 4,366 isqrt vectors are generated, not committed (host/out is
# gitignored). Keep a copy under sim/ so a worktree needs no writes outside its
# own sim directory. The test reads $ISQRT_VECTORS, then vectors/, then
# host/out/vectors/.
VECTORS := $(CURDIR)/vectors/isqrt.npz
CUSTOM_SIM_DEPS += $(VECTORS)

$(VECTORS): $(REPO)/host/ref_fixed.py
	cd $(REPO) && $(PYTHON_BIN) -c "from host.ref_fixed import export_test_vectors; export_test_vectors('sim/sqrt_pipe/vectors')"

# Static check: analyse the whole source set with every GHDL warning enabled and
# treated as an error, then elaborate the top. No simulation, no vectors.
.PHONY: check
check:
	rm -rf $(CURDIR)/sim_build/check_work
	mkdir -p $(CURDIR)/sim_build/check_work
	$(GHDL) -a --std=08 -Wall -Werror --workdir=$(CURDIR)/sim_build/check_work $(VHDL_SOURCES)
	$(GHDL) -e --std=08 -Werror --workdir=$(CURDIR)/sim_build/check_work $(TOPLEVEL)

include $(shell cocotb-config --makefiles)/Makefile.sim

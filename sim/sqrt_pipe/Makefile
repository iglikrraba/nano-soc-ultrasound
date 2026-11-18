# sqrt_pipe: GHDL + cocotb, both instances (33->17 DAS delay, 37->19 envelope).
# Run from the repository root:
#   uv run make -C sim/sqrt_pipe
SIM ?= ghdl
TOPLEVEL_LANG = vhdl

.DEFAULT_GOAL := sim

VHDL_SOURCES = $(CURDIR)/../../rtl/dsp/sqrt_pipe.vhd \
               $(CURDIR)/../../tb/sqrt_pipe_harness.vhd
TOPLEVEL = sqrt_pipe_harness
MODULE = test_sqrt_pipe

GHDL_ARGS += --std=08

# The cocotb module lives with the other testbenches in tb/.
export PYTHONPATH := $(CURDIR)/../../tb:$(CURDIR)/../..:$(PYTHONPATH)

# Vectors are generated, not committed (host/out/ is gitignored), so build them
# on demand. Deterministic: same seed, byte-identical files.
VECTORS := $(CURDIR)/../../host/out/vectors/isqrt.npz
$(VECTORS): $(CURDIR)/../../host/ref_fixed.py
	cd $(CURDIR)/../.. && uv run python -m host.ref_fixed --vectors

include $(shell cocotb-config --makefiles)/Makefile.sim

sim: $(VECTORS)

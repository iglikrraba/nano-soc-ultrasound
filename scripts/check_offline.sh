#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-only
#
# Every offline gate in one command.  No board, no Quartus, no long GHDL:
# the full 256x768 parity is a release gate (~13 h), not a per-change gate.
#
#   scripts/check_offline.sh
#
# The fast simulation suites are the five that finish in seconds to minutes.
# sim/cpcw_top is deliberately excluded: its scaled run is ~30 min and the
# full frame is ~13 h.

set -eu
cd "$(dirname "$0")/.."

LOGDIR="${TMPDIR:-/tmp}/us-offline"
mkdir -p "$LOGDIR"

say() { printf '\n=== %s ===\n' "$1"; }

say "host tests"
uv run pytest -q

say "host C sender"
make -C host

say "sign-off logic"
uv run python -m host.arm_gate_signoff --self-test

say "Core 1"
uv run make -C sw/core1/test
uv run make -C sw/core1

say "driver"
uv run make -C sw/hps/driver check

say "HPS app"
uv run make -C sw/hps/app check
uv run make -C sw/hps/app check-cross

say "host tools"
uv run make -C sw/hps/tools check CROSS=

say "generators"
uv run python scripts/gen_cpcw_defaults.py --check

say "fast simulation"
for t in smoke sqrt_pipe das_lane hilbert_log axi3_bus; do
	log="$LOGDIR/sim-$t.log"
	if ! uv run make -C "sim/$t" >"$log" 2>&1; then
		echo "FAIL sim/$t (log $log)"
		tail -30 "$log"
		exit 1
	fi
	echo "PASS sim/$t"
done

say "diff"
git diff --check

printf '\noffline gates: PASS\n'

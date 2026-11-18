# Project state

> Injected into every session via `instructions`. Keep under ~40 lines.
> Update at the end of every working session. Details belong in ADRs and
> `docs/architecture/`, not here.

**Updated:** 2026-11-18

## Verified working

- Quartus Prime Lite 25.1std; `get_part_list -family "Cyclone V"` returns
  `5CSEMA4U23C6`. Budget against the **A4**: 40K LE / 15,880 ALM / 270 M10K / 84 DSP.
- GHDL 5.0.1 (mcode, VPI) + cocotb 2.1 via the repo `uv` environment; `sim/smoke`
  runs in-repo and `uv run pytest` passes.
- Resource budget closes: 16 lanes × 5 mults = 40/84 DSP, ring 128/270 M10K,
  `N_pw ∈ {1,3,5}` → 63.6 / 21.2 / 12.7 FPS, DDR3 ~105 MB/s at 5 angles.
- Delay-law sign verified on PICMUS RF (75 angles, L11-4v): `t0` is an arrival time,
  `t0 = initial_times + x·sinθ/c` to 0.43 ps; `+` reconstructs the 30 mm cysts, `−` smears.
- `git`, `uv`, `pdftotext`, Docker 29.10 available. No Bun, no Podman, no
  iverilog/verilator/gtkwave.

## Known gaps

- No ARM cross toolchain yet (`gcc-arm-none-eabi`, `gcc-arm-linux-gnueabihf`), so Core 1 /
  FreeRTOS cannot be built. SoC EDS is discontinued and **not** needed: handoff is
  Platform Designer `hps_isw_handoff/` → U-Boot `cv_bsp_generator.py` → `apt` toolchains.
- No Quartus project, no RTL beyond the simulation smoke test, no HPS boot flow.
- Cyclone V TRM PDF absent; `docs/datasheets/cyclone-v-trm/` is empty, so no register or
  base-address claim can be cited yet. JTAG untested with the board attached.

## Next three tasks

1. `host/ref_fp64.py` + `host/ref_fixed.py` on PICMUS, to ratify the Q formats before
   any delay RTL exists.
2. `quartus/` project skeleton for `5CSEMA4U23C6` + pin/clock constraints from the board
   manual (100 MHz fabric clock).
3. First real RTL module (pipelined `sqrt` or `rf_ring`) with `tb_`, one directed and one
   randomised cocotb test.

## Open questions

- Sign-off on the fixed-point set: per-angle Q26.6, compounded Q28.4, 0.235 dB/LSB
  mapping (ADR-0002). Ratify against measured data, not by inspection.
- Physiological tracking on Core 1 (decimated data) or in fabric, and whether 64 KB OCRAM
  is enough for FreeRTOS + tracking buffers — both undecided.
- On-chip accumulator tile (39 M10K) is designed; not needed at 12.7 FPS — revisit if a
  mode needs more.

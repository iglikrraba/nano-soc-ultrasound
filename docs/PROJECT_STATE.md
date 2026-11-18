# Project state

> Injected into every session via `instructions`. Keep under ~40 lines.
> Update at the end of every working session. Details belong in ADRs and
> `docs/architecture/`, not here.

**Updated:** 2026-11-18

## Verified working

- Quartus Prime Lite 25.1std, part `5CSEMA4U23C6`; budget against the **A4**: 40K LE /
  15,880 ALM / 270 M10K / 84 DSP. 40/84 DSP, 128/270 M10K, F2S 111.7 MB/s at 12.72 FPS.
- GHDL 5.0.1 + cocotb 2.1 via `uv`: 80 host tests (~2 min), `sim/smoke`, `sim/sqrt_pipe`.
- `rtl/dsp/sqrt_pipe.vhd`: generic 33→17 (DAS delay) and 37→19 (envelope) square root,
  18 clocks, one result/clock, rounding by `rem > root` — zero DSP. All 4,366
  `isqrt.npz` vectors checked at `y_floor` and `y`, plus bubbles and a mid-stream reset.
- `host/probe.py`: 32 B LE UDP header + byte-range payload; 312 datagrams per
  1,792-sample angle, 1,560 per 5-angle frame; angle-slot pacer (15.73 ms → 63.6 / 21.2 /
  12.7 FPS); coverage-based reassembly. A quantised 5-angle PICMUS frame loops back
  bit-identical and beams to the same image.
- Q formats ratified: 192×768 PICMUS at 47.5 dB PSNR / 0.9997 Pearson, cyst contrast
  within 0.05 dB for `N_pw` 1/3/5 and all 75 angles; ring asserted for every active
  tap, 128-row slab = 448/510 samples at 31.25 MHz.

## Known gaps

- No Quartus project, no synthesised RTL, nothing on the board; no ARM cross toolchain
  (SoC EDS is not needed), so Core 1 / FreeRTOS cannot be built.
- `tue-carotid` record length (2,176) and the 1,792 slice are still unconfirmed.
- A CPython receiver tops out at ~15k datagrams/s, below the ~20k/s a 5-PW frame needs;
  loopback tests throttle the sender. The C `recvmmsg()` path is the design point.

## Next three tasks

1. Quartus skeleton for `5CSEMA4U23C6` + 100 MHz SDC, then fit `sqrt_pipe` alone (0 DSP).
2. Phase 1 lane RTL: ring read + 2-tap interpolation + apodisation, from `das_lane.npz`.
3. `tx_delay_offset` generator from the slab map, checked against the 512-sample ring.

## Open questions

- 1/64-sample lattice is the parity limit (~6 dB per fraction bit); 1/128 is deferred.
- Physiological tracking on Core 1 or fabric; is 64 KB OCRAM enough for FreeRTOS + it?

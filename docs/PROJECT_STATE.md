# Project state

> Injected into every session; keep under ~40 lines. Details belong in ADRs.

**Updated:** 2026-11-24

## Verified working

- Real silicon (A): DDR3 `0x000000FA`, `fpga0` operating, `us_beamformer.ko` at
  IRQ 49; **mpuclk 925 MHz / mpu_periph_clk 231.25 MHz**. Rootfs `systemd-sysv`
  staged; the tarball still needs the container.
- CSR: `LOG_REF_PEAK` / `FRAME_PEAK_ENV` are **18-bit raw** envelope peaks
  (`US_PEAK_ENV_MASK`); the driver rejects a wider `SET_LOG_REF`.
- Autonomous engine: `cpcw_sequencer` + `cpcw_core` — F2S_0 RF slice, two-sided
  ring watermark, row geometry + Hann/gain refresh, 4-clock `xp/z` lead, 256
  pixel groups, `BVALID`-barriered accumulator RMW, final-angle
  Hilbert/envelope/log, 7-row flush, single-shot re-arm.
- **`sim/cpcw_top` is bit-exact**: 16x16 `N_pw=1` peaks 619/590 == model and the
  lagged reference, **0 LSB max**; `N_pw=3` peak 1125 == model, 0 LSB.
- Quartus 25.1std (`5CSEMA4U23C6`): **11,926 ALM (75 %), 21,524 FF (36 %),
  177/270 M10K, 79/84 DSP**, `clk_100` **WNS +0.223 / WHS +0.209 ns, Fmax
  102.28 MHz**. Bitstream frozen at `91dfc17`.
- Regression: `smoke` 3/3, `sqrt_pipe` 6/6, `das_lane` 9/9, `hilbert_log` 15+1,
  `axi3_bus` **14/14** (1 KiB ACC row covered), `cpcw_top` 3/3, `check`
  (`-Wall -Werror`) clean on all six harnesses, pytest 106, `sw/hps/app check`
  (`us_daemon` 1702 checks), `sw/core1/test` 566 checks.

## Known gaps (Milestone C)

- **C1** `LOG_REF_PEAK = 0` is not the documented in-frame fallback: frame 0
  saturates to 255 (the model returns 0). Discard frame 0; a fix is RTL + ADR.
- **C2** `FRAME_SEQ` counts completed frames, so the bank of record is
  `(FRAME_SEQ-1) & 1`; the UAPI says `FRAME_SEQ & 1`. SW follows the UAPI, so a
  consumer reads one frame behind. ADR first.
- **C3** The arm is not phase-locked to ingest completion; safe only while the
  sender outruns the fabric. `CPCW_TOP_SLOW=1` (256x768) not re-run since the
  parity fix.

## Next three tasks

1. Boot the refreshed `.rbf` + `core1.bin` and capture a live frame — checklist
   in `boot/README.md`, "Milestone C".
2. Run `CPCW_TOP_SLOW=1` on 256x768 and record peak/parity + FPS.
3. Build the rootfs tarball in the container and flash a card by hand.

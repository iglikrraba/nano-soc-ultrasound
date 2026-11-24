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
  ring watermark, row geometry + Hann/gain refresh, 4-clock `xp/z` lead,
  `BVALID`-barriered accumulator RMW, final-angle Hilbert/envelope/log,
  single-shot re-arm.
- **`sim/cpcw_top` is bit-exact**: 16x16 `N_pw=1` peaks 619/590 == model and the
  lagged reference, **0 LSB max**; `N_pw=3` peak 1125 == model, 0 LSB.
- Quartus 25.1std (`5CSEMA4U23C6`): **11,926 ALM (75 %), 21,524 FF (36 %),
  177/270 M10K, 79/84 DSP**, `clk_100` **WNS +0.223 / WHS +0.209 ns, Fmax
  102.28 MHz**. Bitstream frozen at `91dfc17`.
- Regression: `smoke` 3/3, `sqrt_pipe` 6/6, `das_lane` 9/9, `hilbert_log` 15+1,
  `axi3_bus` **14/14**, `cpcw_top` 3/3, `check` (`-Wall -Werror`) clean on all
  six harnesses, pytest 106, `sw/hps/app check` (`us_daemon` **1885** checks),
  `sw/core1/test` 566 checks.
- Contract (ADR-0003 amendment 2026-11-24): `FRAME_SEQ` is a **completed-frame
  count**, so published pixels are in `(FRAME_SEQ-1) & 1` and the next arm is on
  `FRAME_SEQ & 1`, both derived from the register in the driver. Frame
  `FRAME_SEQ == 1` is a calibration frame; `us_daemon` never exports it.

## Known gaps (Milestone C)

- **C1 + C2 fixed in software**; the fabric is the reference. One frame is
  unpublished and one discarded per 16-bit `FRAME_SEQ` wrap (~17 min at 63.6
  FPS). An in-frame `LOG_REF_PEAK = 0` fallback would be RTL + a superseding ADR.
- **C3 documented, not closed**: the driver re-arms from `FRAME_DONE` with no
  RF-ready gate, so the sender must stay ≥1 frame ahead (ADR-0003 §8). Closing it
  needs an arm ioctl (command 14) — a separate ADR.
- `CPCW_TOP_SLOW=1` (256x768) not re-run since the parity fix.

## Next three tasks

1. Boot the refreshed `.rbf` + `core1.bin` + `us_daemon` and capture a live
   frame — checklist in `boot/README.md`, "Milestone C"; expect
   `calibration discarded 1` and `FRAME_SEQ` slope = FPS.
2. Run `CPCW_TOP_SLOW=1` on 256x768 and record peak/parity + FPS.
3. Build the rootfs tarball in the container and flash a card by hand.

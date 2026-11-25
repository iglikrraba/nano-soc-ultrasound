# Project state

> Injected into every session; keep under ~40 lines. Details belong in ADRs.

**Updated:** 2026-11-25

## Verified working

- Real silicon (A): DDR3 `0x000000FA`, `fpga0` operating, `us_beamformer.ko` at IRQ 49;
  **mpuclk 925 MHz / mpu_periph_clk 231.25 MHz**; rootfs `systemd-sysv` staged (tarball
  still needs the container). `LOG_REF_PEAK`/`FRAME_PEAK_ENV` are 18-bit raw peaks.
- Autonomous engine (`cpcw_sequencer` + `cpcw_core`): F2S_0 RF slice, two-sided ring
  watermark, row geometry + Hann/gain refresh, 4-clock `xp/z` lead, `BVALID`-barriered
  accumulator RMW, final-angle Hilbert/envelope/log.
- **`sim/cpcw_top` is bit-exact**: 16x16 `N_pw=1` peaks 619/590 == model, **0 LSB max**;
  `N_pw=3` peak 1125 == model; the reset ROM at `[-8°, 0°, +8°]` peaks 548 == model,
  0 LSB (`override=False`).
- Quartus 25.1std (`5CSEMA4U23C6`): **11,926 ALM (75 %), 21,524 FF (36 %), 177/270 M10K,
  79/84 DSP**, `clk_100` **WNS +0.223 / +0.185 ns, WHS +0.209 / +0.152 ns (85 °C / 0 °C),
  Fmax 102.28 MHz**. 2026-11-25 fit of the steering-aware `C_DEFAULT_GEOM` (F2), same
  utilisation/timing as `91dfc17`; `.rbf` size/hash in `boot/README.md`.
- Regression: six sims pass (`cpcw_top` 5/5, `axi3_bus` 14/14), `check` clean, pytest 106,
  `sw/hps/app check` (`us_daemon` **1885**), `sw/core1/test` 566.
- Contract (ADR-0003 amendment 2026-11-24): `FRAME_SEQ` counts **completed** frames, so
  published pixels are in `(FRAME_SEQ-1) & 1`, the next arm is `FRAME_SEQ & 1`, and
  `FRAME_SEQ == 1` is a calibration frame, never exported.
- Core 1 IRQ closed: `core1_main()` sets `IRQ_ENABLE(0)`; the driver preserves bit 0 on
  probe/unload, and `sw/core1` always rebuilds (`.d` files). `fabric_errors` sysfs.
- `us_daemon::export_frame()` snapshots the uncached PIX bank once; CRC and socket write
  share that snapshot. `milestone_c_capture.py`: burst 2 continues at `args.frames + 1`,
  `SeqPacer` rebases, 17.2 ms/angle (~58 FPS).
- **Core 1 boot fixed (AP[2])**: `CORE1_PG_AP_FULL` was `0x230` (AP[2]=1 = read-only),
  so CPU1 data-aborted on its first stack push after MMU enable. Now `0x030`: OCRAM
  `0xFFFF0672 -> 0xFFFF0472`, GIC `0xFFFEC637 -> 0xFFFEC437` (sections were right).
  `test_mmu_core1` asserts AP[2]=0 and sweeps for any read-only descriptor.

## Known gaps (Milestone C)

- **C1 + C2 fixed in software**; the fabric is the reference. One frame unpublished and
  one discarded per `FRAME_SEQ` wrap (~17 min at 63.6 FPS). A real in-frame
  `LOG_REF_PEAK = 0` fallback needs RTL + a superseding ADR.
- **C3 documented, not closed**: the driver re-arms from `FRAME_DONE` with no RF-ready
  gate, so the sender must stay >=1 frame ahead (ADR-0003 §8). An arm ioctl
  (command 14) is a separate ADR.
- `CPCW_TOP_SLOW=1` (256x768) not re-run since the parity fix.

## Next three tasks

1. Deploy `core1.bin` (`0x52D6951A`) + `c1_peek`, run `core1_loader`, then `c1_peek`:
   expect `USBF`/`USTK`, `L2[240] = 0xFFFF0472`, `IRQ_ENABLE[0]`, `halt_reason 0`; then
   `milestone_c_capture.py` with `telemetry_valid > 0`.
2. Run `CPCW_TOP_SLOW=1` on 256x768 and record peak/parity + FPS.
3. Build the rootfs tarball in the container and flash a card by hand.

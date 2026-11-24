# Project state

> Injected into every session via `instructions`. Keep under ~40 lines. Details
> belong in ADRs and `docs/architecture/`, not here.

**Updated:** 2026-11-24

## Verified working

- Real silicon (Milestone A): DDR3 `0x000000FA`, `fpga0` operating,
  `us_beamformer.ko` at IRQ 49; **mpuclk 925 MHz / mpu_periph_clk 231.25 MHz**.
- Rootfs: `systemd-sysv`; `sbin/init`/`sbin/reboot` asserted in
  `boot/mk_rootfs.sh`. Staged; the tarball still needs the container.
- CSR: `LOG_REF_PEAK` / `FRAME_PEAK_ENV` are **18-bit raw** envelope peaks;
  `log2_lut` runs `C_REF_BITS=18, C_REF_IS_RAW=true`.
- Autonomous engine: `cpcw_sequencer` + `cpcw_core`. Per angle: F2S_0 RF slice,
  two-sided ring watermark, row geometry + Hann/gain refresh, 4-clock `xp/z`
  lead, 256 pixel groups, F2S_1/F2S_2 `BVALID`-barriered accumulator RMW,
  final-angle Hilbert/envelope/log, 7-row flush, single-shot re-arm.
- ROMs: `row_geom_table` (768 x 96-bit, pre-initialised from `C_DEFAULT_GEOM`);
  the apodisation LUTs stay zero-init and `APOD_LOAD` refreshes them per row.
  CSR writes override both.
- **`sim/cpcw_top` is bit-exact**: 16x16 `N_pw=1` peaks 619/590 == model and
  the lagged reference, **0 LSB max, 0/256 over 1 LSB**; `N_pw=3` peak 1125 ==
  model, 0 LSB, `BVALID` barrier observed.
- Quartus 25.1std (`5CSEMA4U23C6`): **11,926 ALM (75 %), 21,524 FF (36 %),
  177/270 M10K, 79/84 DSP**, `clk_100` **WNS +0.223 / TNS 0.000, WHS +0.209 /
  THS 0.000 ns, Fmax 102.28 MHz**.
- Regression: `smoke` 3/3, `sqrt_pipe` 6/6, `das_lane` 9/9, `hilbert_log` 15+1,
  `axi3_bus` 13/13, `cpcw_top` 3/3 + `check`, pytest 106, `sw/hps/app check`,
  `sw/core1/test` 566 checks.

## Known gaps

- The full 256x768 frame (`CPCW_TOP_SLOW=1`) is not re-run since the parity fix.
- The `/` filesystem is at 98 %; Quartus and the sims need a few GB free.

## Next three tasks

1. Boot the refreshed `.rbf` + `core1.bin` and capture a live frame.
2. Run `CPCW_TOP_SLOW=1` on 256x768 and record peak/parity + FPS.
3. Build the rootfs tarball in the container and flash a card by hand.

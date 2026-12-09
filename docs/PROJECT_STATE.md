# Project state

> Injected into every session; keep under ~40 lines. Details belong in ADRs.

**Updated:** 2026-12-09 (Milestone C sign-off PASS, `arm_gate=1` default)

## Verified working

- `--align-t0` is the **default** for carotid replay/capture/check_ref/view
  (opt out with `--no-align-t0`). Aligned RF restores compounding: walls
  10.3/14.3 mm, 90/90 frames both walls, 0 LOW_CONTRAST, diameter medians
  3.94/3.89/3.92 mm at N_pw 1/3/5; wall/lumen contrast 21.2/20.3/19.7 dB.
- Tracker defaults retuned to the aligned geometry: x 120..151, z 135..295,
  ant 135..178, post 195..255, span 40..160. 2.57 ms scan vs 2.90 ms guard.
- ADR-0004 **signed off live**, `arm_gate=1` is the module default. `US_IOCTL_ARM`
  (cmd 14, 16 B) through the host-tested `us_arm_decision.h` (14 checks): busy
  ARM queued, skip `+1`, torn bank `-EINVAL`, START token, and a new stream
  (backwards seq) STOP/STARTs the fabric instead of arming through it.
- Gate runs (600 s each, cold boot): **55.56 / 15.29 / 8.89 FPS** at N_pw 1/3/5,
  33,330 / 9,172 / 5,329 frames, **0 stale, 0 drops, 0 missed**, post-stop
  3/2/2. `check_ref` parity **0 LSB, PSNR inf, Pearson 1.000000** in all modes.
  `FRAME_SEQ` wrap: 69,439 frames, `frames_missed +0`.
- Core 1 live: `0x8d91556a` alive through a wrap; `c1_peek` reports it,
  `0xFFD040C0 = 0x000000FA`, flags 0x23, lumen ~3 mm, scan_us ~1.1 ms.
- Export decoupled from the fabric: two-slot drop-oldest worker, TCP write
  lock, startup RF drain. `us_daemon` CPU 11.09 / 24.7 / 39.9 ms no longer
  gates the cadence.
- Fit: 11,926 ALM (75 %), 21,524 FF, 177 M10K, 79/84 DSP; `divclk` WNS
  +0.223 (85 °C) / +0.185 ns (0 °C), Fmax 102.28 MHz. Worst setup paths are
  `das_array` lane 11, not the sequencer.
- Offline: `check_offline.sh` green, pytest 192, `make -C sw/hps/driver check`
  14/14; GHDL 256x768 parity 5/5 (2026-11-26) + scaled 5/5 (2026-12-06).

## Next

- Milestone C is closed; the sign-off JSON is `host/out/arm_gate_signoff.json`.
  Re-run it after any RTL/bitstream change.
- **Path A remains open**: overlap the sequencer's serialized `F2S_1`/`F2S_2`
  waits and the 128×3 `ACC_LOAD` cadence (~8.5–12 ms of the 108.2 ms frame).
  It does not touch the DAS lane 11 timing path, so it needs no ADR-0003 change.

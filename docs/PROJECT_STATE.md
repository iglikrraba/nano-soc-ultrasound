# Project state

> Injected into every session; keep under ~40 lines. Details belong in ADRs.

**Updated:** 2026-12-10 (Core 1 hardening merged; ADR-0005)

## Verified working

- `--align-t0` is the **default** for carotid replay/capture/check_ref/view
  (opt out with `--no-align-t0`). Aligned RF restores compounding: walls
  10.3/14.3 mm, 90/90 frames both walls, 0 LOW_CONTRAST, diameter medians
  3.94/3.89/3.92 mm at N_pw 1/3/5; wall/lumen contrast 21.2/20.3/19.7 dB.
- Tracker defaults retuned to the aligned geometry: x 120..151, z 135..295,
  ant 135..178, post 195..255, span 40..160. 2.57 ms scan vs 2.90 ms guard.
- ADR-0004 signed off live, `arm_gate=1` default; `us_arm_decision.h` 19
  checks. Gate runs 55.55 / 15.29 / 8.89 FPS at N_pw 1/3/5, 0 stale/drops/
  missed; `check_ref` 0 LSB, PSNR inf, Pearson 1.000000.
- Restart: STOP/START failure is `gate_error`; a successful restart buys the
  post-START frame one ARM, the stale drop consumes it, an early s+1 keeps its
  credit and exports fresh; extra early frames/aliased banks are skipped, not
  TORN. Six mid-frame N_pw 3 restarts clean.
- Driver: STOP drains the in-flight frame and START waits for IDLE (200 ms,
  outside `bf->lock`); bounded STATUS/FRAME_SEQ pair read; release clears arm
  state and leaves `CONTROL` safe and `IRQ_ENABLE` untouched.
- FrameLink: TCP fd re-check under `tcp_write_mu_`; UDP peer/fd under
  `udp_mu_`; concurrent-frame/ACK test.
- Core 1 live: `tracker_flags 0x23`, lumen 3.2..4.0 mm, `scan_us` ~1.3 ms,
  `frames_missed 0`; a hung CPU1 recovers with `c1_peek --release`. Exception
  stacks are banked (UND/ABT/FIQ/IRQ/SVC, 4 KiB window) per ADR-0005; IRQ ack
  is monotonic and the ROI guard is fixed.
- Fit: 11,926 ALM (75 %), 21,524 FF, 177 M10K, 79/84 DSP; `divclk` WNS
  +0.223 (85 °C) / +0.185 ns (0 °C), Fmax 102.28 MHz.
- Offline: `check_offline.sh` green, pytest 197, driver 19, `us_daemon`
  2157, core1 crc32 `0x7e617996` (staged, not re-flashed; silicon still
  `0x8d91556a`); GHDL parity 5/5 (2026-11-26) + scaled 5/5 (2026-12-06).
- Golden rootfs: `soc-build/rootfs/debian-trixie-armhf.tar` sha256
  `7252d27b40082d9d693d5ab211700599c7d51e465f2c2926ac14abc54c9d7057`.

## Next

- **Path A** remains open: overlap the sequencer's serialized `F2S_1`/`F2S_2`
  waits and the 128×3 `ACC_LOAD` cadence (~8.5–12 ms of the 108.2 ms frame).
  It does not touch the DAS lane 11 timing path, so it needs no ADR-0003 change.
  Milestone C sign-off JSON: `host/out/arm_gate_signoff_audit.json`.

# Project state

> Injected into every session; keep under ~40 lines. Details belong in ADRs.

**Updated:** 2026-12-09 (deployed 0x8d91556a + fixed ARM driver/daemon)

## Verified working

- `--align-t0` is the **default** for carotid replay/capture/check_ref/view
  (opt out with `--no-align-t0`). Aligned RF restores compounding: walls
  10.3/14.3 mm, 90/90 frames both walls, 0 LOW_CONTRAST, diameter medians
  3.94/3.89/3.92 mm at N_pw 1/3/5; wall/lumen contrast 21.2/20.3/19.7 dB.
- Tracker defaults retuned to the aligned geometry: x 120..151, z 135..295,
  ant 135..178, post 195..255, span 40..160. 2.57 ms scan vs 2.90 ms guard.
- ADR-0004 deployed: `US_IOCTL_ARM` (cmd 14, 16 B) through the host-tested
  `us_arm_decision.h` (14 checks). Busy ARM queued, no re-arm on FRAME_DONE
  when gated, skip returns `+1`, `START`/`seq0` is a one-time token, torn bank
  → `-EINVAL`. Probe maps the CSR window before its first register read.
- Core 1 live: `0x8d91556a` deployed and alive through a wrap; `c1_peek`
  reports it, `0xFFD040C0 = 0x000000FA`, flags 0x23, lumen ~3 mm,
  scan_us ~1.1 ms. Free-running ceiling 58.11 / 16.01 / 9.24 FPS at
  N_pw 1/3/5 (17.21 / 62.46 / 108.2 ms per compounded frame); `us_daemon`
  CPU 11.09 / 24.7 / 39.9 ms.
- Fit: 11,926 ALM (75 %), 21,524 FF, 177 M10K, 79/84 DSP; `divclk` WNS
  +0.223 (85 °C) / +0.185 ns (0 °C), Fmax 102.28 MHz. Worst setup paths are
  `das_array` lane 11, not the sequencer.
- Offline: `check_offline.sh` green, pytest 192, `make -C sw/hps/driver check`
  14/14; GHDL 256x768 parity 5/5 (2026-11-26) + scaled 5/5 (2026-12-06).

## Known gaps (Milestone C)

- Arm-gate live sign-off (`host.arm_gate_signoff --host 192.168.10.2`) is the
  remaining board step: 10 min per N_pw (gate/no-stale/CRC/drops/FPS).

## Next decision (Step 4 handoff, Path A vs B)

- **Path A**: overlap the sequencer's serialized `F2S_1`/`F2S_2` waits and the
  384-clk `ACC_LOAD` cadence in RTL (new ALM/FF, needs an ADR if any frozen
  interface moves).
- **Path B**: freeze RTL and align the sign-off pacing to the measured
  58.11 / 16.01 / 9.24 FPS ceiling.

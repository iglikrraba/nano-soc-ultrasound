# Project state

> Injected into every session; keep under ~40 lines. Details belong in ADRs.

**Updated:** 2026-11-26 (Phase 1+2 wrap-up)

## Verified working

- `--align-t0` is the **default** for carotid replay/capture/check_ref/view
  (opt out with `--no-align-t0`). Aligned RF restores compounding: walls
  10.3/14.3 mm, 90/90 frames both walls, 0 LOW_CONTRAST, diameter medians
  3.94/3.89/3.92 mm at N_pw 1/3/5; wall/lumen contrast 21.2/20.3/19.7 dB.
- Tracker defaults retuned to the aligned geometry: x 120..151, z 135..295,
  ant 135..178, post 195..255, span 40..160. 2.57 ms scan vs 2.90 ms guard.
  Mirrored in display.py, the four host tools and test_wall_tracker (675).
- ADR-0004 **accepted + implemented**: `US_IOCTL_ARM` (cmd 14, 16 B), driver
  queues a busy ARM and never re-arms on FRAME_DONE when gated; daemon arms
  once per completed RF frame, `ENOTTY` → legacy, `-EINVAL` → stop.
  `ARM_GATE` frame/ACK bits added; daemon tests 1987.
- Appliance packaging: `mk_rootfs.sh` installs `us-beamformer.service`
  (modprobe, cold-boot core1_loader + c1_peek --release, us_daemon),
  `interfaces.d` end0/eth0, sysctl rmem 8/4 MiB. `soc-build/boot/
  install_on_board.sh` re-applies all of it to a running rootfs.
- Core 1 live: flags 0x23, lumen ~3 mm, scan_us ~1.1 ms. Freeze root cause
  fixed (CCSIDR opc1=1); wrap fix crc32 `0x8d91556a` (**not deployed**; board
  runs `0x2d56490b`). Fit: 11,926 ALM (75 %), 21,524 FF, 177 M10K, 79/84 DSP,
  WNS +0.223, WHS +0.209, Fmax 102.28 MHz. GHDL full 256x768 parity 5/5.

## Known gaps (Milestone C)

- **Arm-gate live sign-off open**: the host NIC/board link dropped before this
  revision could be deployed. 10 min per N_pw with `frames_stale` and
  `frames_arm_refused` 0 and check_ref parity unchanged. Redeploy
  `core1.bin` + the ADR-0004 `us_daemon`/`us_beamformer.ko` set.

## Next three tasks

1. Apply `soc-build/boot/install_on_board.sh`; run the arm-gate sign-off.
2. Deploy `core1.bin` (`0x8d91556a`); confirm `frames_missed` 0 across a wrap.
3. Flip the `arm_gate=1` module default after that evidence.

# Project state

> Injected into every session; keep under ~40 lines. Details belong in ADRs.

**Updated:** 2026-12-13 (Core 1 + driver wired to A2/A3/A5; full parity launched)

## Verified working

- **Path A is live** (`.rbf`, `boot.scr`, `arm_gate=1`): silicon measures
  **57.5 / 19.34 / 11.19 FPS**; host pacing is locked at **18.0 / 18.0 /
  19.0 ms** per angle = **55.56 / 18.52 / 10.53 FPS** (ADR-0002 A7.5).
- Sign-off 600 s/mode: 33,206 / 11,108 / 6,313 frames, gate on all 50,627,
  0 drops/missed/stale, `check_ref` 0 LSB (`host/out/arm_gate_signoff_audit.json`);
  `capture --suite` PASS, pulsatile carotid tracker `0x23`, 0 LOW_CONTRAST;
  contrast 21.2 / 20.3 / 19.7 dB at N_pw 1/3/5.
- **A1–A5 fabric** (unchanged since the fit): `ACC_POOL` is the full `N_pw`
  compound, `ACC0`/`ACC1` by `FRAME_SEQ & 1` (stride `0x126000`), drained
  `SOFT_RESET`, `ANGLE_COS_SIN`/`LOG_MODE` latched at frame start, `IRQ_ENABLE`
  W1S + `0x0A0` W1C, `N_PW` clamped, `SLVERR` on bursts, `VERSION` `0x020100`.
  Fit **12,019 ALM, 22,056 FF, 177/270 M10K, 79/84 DSP**; `clk_100` **WNS
  +0.356/+0.636 ns**, **WHS +0.276/+0.242 ns** (85/0 °C), Fmax
  **103.69/106.79 MHz**.
- **Software wired to that contract**: Core 1 reads the completed bank
  (`US_ACC_BANK_OFFSET(US_BANK_OF_COMPLETED_FRAME(FRAME_SEQ))`) and sets its IRQ
  bit with W1S; the driver is W1S/W1C only (no RMW on either side) and escalates
  a STOP/START/release drain timeout to the drained soft reset, polling
  `STATUS.IDLE` bounded. `core1.bin` crc32 **0x8af0555c**, 24,596 B.
- Driver: STOP drains in-flight, START waits for IDLE; restart resync keeps an
  early s+1 credit; aliased banks skip, not TORN; boot releases CPU1 **once**
  (ADR-0005 A1). `c1_peek --release` is manual hung-core recovery only.
- Offline green: `check_offline.sh`, Core 1 host tests (5 binaries incl.
  `test_bank_select`), `sw/core1` cross, driver kbuild vs `soc-build/linux`,
  `sw/hps/app check-cross`, the five fast sim suites.
- Golden rootfs `debian-trixie-armhf.tar` sha256
  `9a1794fa03031ce1a4a48c893504c14798977ac76c1d737d7d2172f584b5ee27`.

## Next

- 256 × 768 `CPCW_TOP_SLOW=1` A1–A5 parity is running detached
  (`/tmp/opencode/rtl_acc_fix/cpcw_top_slow.log`); 0 LSB is the last fabric gate.
- Rebuild rootfs with the new `core1.bin` + `cpcw.ko`, cold-boot and re-run the
  soak on the A1–A5 `.sof` (operator step), then extract onto p3.

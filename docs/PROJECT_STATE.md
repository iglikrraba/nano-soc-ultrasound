# Project state

> Injected into every session; keep under ~40 lines. Details belong in ADRs.

**Updated:** 2026-12-12 (RTL correctness pass A1–A5; fit + STA re-run)

## Verified working

- **Path A is live** (`.rbf`, `boot.scr`, Core 1 `0x7e617996`, `arm_gate=1`):
  silicon measures **57.5 / 19.34 / 11.19 FPS** (17.4 / 51.7 / 89.4 ms);
  host pacing is locked at **18.0 / 18.0 / 19.0 ms** per angle =
  **55.56 / 18.52 / 10.53 FPS** (`host/probe.py`, ADR-0002 A7.5).
- Soak 180 s/mode: 0 refusals, 0 stale, 0 drops, `check_ref` 0 LSB. Full
  sign-off 600 s/mode: 33,206 / 11,108 / 6,313 frames at 55.35 / 18.52 /
  10.53 FPS, gate on all 50,627 frames, 0 drops/missed/stale, `check_ref`
  0 LSB (`host/out/arm_gate_signoff_audit.json`).
- `capture --suite` PASS (chirp, carotid 1/3/5; 0 drops, 0 missed, 0 crc_bad,
  vs-ref 0 LSB). Pulsatile carotid `--cycle 24 --frames 120`: tracker flags
  `0x23`, lumen 3.2–4.0 mm, `scan_us` 1264–1312, 0 LOW_CONTRAST/drops/missed;
  Core 1 `0x7e617996`, `frames_missed 0` after the suite.
- `rf_send` stops between frames: a mid-frame SIGTERM left the fabric busy and
  the next stream's ARM was refused as TORN, killing the daemon (A7.5).
- `--align-t0` default; aligned tracker geometry; contrast 21.2 / 20.3 / 19.7
  dB; diameters 3.94 / 3.89 / 3.92 mm at N_pw 1/3/5.
- Driver: STOP drains in-flight, START waits for IDLE; restart resync keeps an
  early s+1 credit; aliased banks skip, not TORN. Boot releases CPU1 **once**
  (ADR-0005 A1); `c1_peek --release` is manual hung-core recovery only.
- **A1–A5 (`feat/rtl-acc-fix`)**: `ACC_POOL` is the full `N_pw` compound
  (bit-exact vs `res.i_q4` at 1/3/5), `ACC0`/`ACC1` by `FRAME_SEQ & 1`, drained
  `SOFT_RESET`, `ANGLE_COS_SIN`/`LOG_MODE` latched at frame start, `IRQ_ENABLE`
  W1S + `0x0A0` W1C, `N_PW` clamped, `SLVERR` on bursts, `VERSION` `0x020100`
  (ADR-0003 amendment 2026-12-12). Fit **12,019 ALM, 22,056 FF, 177/270 M10K,
  79/84 DSP**; `clk_100` **WNS +0.356/+0.636 ns**, **WHS +0.276/+0.242 ns**
  (85/0 °C), Fmax **103.69/106.79 MHz**.
- Offline (main tree, not re-run on this branch): `check_offline.sh` green,
  pytest 203, driver 19, `us_daemon` 2157, GHDL parity 7/7 full + 7/7 scaled.
- Golden rootfs: `debian-trixie-armhf.tar` sha256
  `9a1794fa03031ce1a4a48c893504c14798977ac76c1d737d7d2172f584b5ee27`.

## Next

- Wire Core 1 + driver to `ACC0`/`ACC1` (`US_ACC_BANK_OFFSET`) and the
  `IRQ_ENABLE` set/clear pair; launch the 13 h `CPCW_TOP_SLOW=1` run.
- Extract the rebuilt tarball onto a fresh p3 and cold-boot verify (operator
  step: `mkfs.ext4`, `tar`, and the FAT `.rbf`/`boot.scr` copy are yours).

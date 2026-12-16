# Project state

> Injected into every session; keep under ~40 lines. Details belong in ADRs.

**Updated:** 2026-12-16 (A1–A5 signed off in silicon; sign-off guards closed)

## Verified working

- **A1–A5 is live** (`.rbf` `85e3e97f…`, `boot.scr` `2887e3c0…`, `core1.bin`
  crc32 `0x2d817b93`, `VERSION 0x020100`): cold boot, one CPU1 release,
  `halt_reason 0`. 600 s/mode carotid, gate on: **33,330 / 11,108 / 6,313 frames
  at 55.556 / 18.519 / 10.526 FPS** (locked 18.0 / 18.0 / 19.0 ms), 0 stale,
  0 drops, 0 missed, `wrong_n_pw 0`, `check_ref` 0 LSB — 50,751 frames. **A1
  does not move the `N_pw = 1` ceiling**; `host/probe.py` slots unchanged.
- **A1 proven from a cold boot** with no `N_pw` 3/5 frame ever run: first stream
  carotid `N_pw = 1`, `tracker_flags 0x23`, `frames_missed 0`, `scan_us 1264`,
  `check_ref` 0 LSB / PSNR inf / Pearson 1.000000.
- Live suite: `check_ref` 0 LSB + inf + 1.000000 on 1/3/5; `capture --suite`
  PASS; pulsatile lumen 3.17–4.02 (`N_pw` 3) / 3.14–4.06 mm (`N_pw` 1); final
  `c1_peek` 58,059 tracked, `frames_missed 0`, `halt_reason 0`, `drops 0`.
- **Fabric contract** (merged `7121a97`): `ACC_POOL` holds the full `N_pw`
  compound, `ACC0`/`ACC1` by `FRAME_SEQ & 1` (stride `0x126000`), drained
  `SOFT_RESET`, `ANGLE_COS_SIN`/`LOG_MODE` latched at frame start, `IRQ_ENABLE`
  W1S + `0x0A0` W1C, `N_PW` clamped, `SLVERR` on bursts. Fit **12,019 ALM,
  22,056 FF, 177/270 M10K, 79/84 DSP**; `clk_100` WNS **+0.356/+0.636 ns**,
  WHS **+0.276/+0.242 ns** (85/0 °C), Fmax **103.69/106.79 MHz**.
- Driver/Core 1: W1S/W1C only, a drain timeout escalates to the drained soft
  reset; STOP drains, START waits for IDLE; boot releases CPU1 **once**
  (ADR-0005 A1), `c1_peek --release` is manual recovery only. Track 1 (soft/doc
  only): ingest idle timer, WAIT_FRAME locked, atomic control SET, `view --csv`.
- Offline: `check_offline.sh` green — pytest 265, `us_arm_decision` 25,
  `us_daemon` 2304, `wall_tracker` 679, `core1_tick` 30, 5 fast sims. Golden
  rootfs `debian-trixie-armhf.tar` sha256 `22417de4…` (202,739,200 B).
- Sign-off guards: `capture`/`arm_gate_signoff`/`check_live` now fail on any
  mid-stream `STALE_RF`/`drops` frame; `view` HUD tags them, lumen gaps them;
  `us_daemon` seeds `n_pw_`/`debug_x2_`/`gain_shift_` from `GET_INFO`.

## Next

- `CPCW_TOP_SLOW=1` 256 × 768 A1–A5 parity: **launched 2026-12-16**
  (`/tmp/opencode/final_parity/cpcw_top_final.log`, ~13 h).
- Board unreachable this pass: host + daemon changes are offline-verified only.

# Project state

> Injected into every session; keep under ~40 lines. Details belong in ADRs.

**Updated:** 2026-12-13 (A1–A5 RTL merged with Track 1; full parity deferred)

## Verified working

- **Path A is live** (`.rbf`, `boot.scr`, `arm_gate=1`): silicon **57.5 / 19.34 /
  11.19 FPS** against locked **18.0 / 18.0 / 19.0 ms** pacing = **55.56 / 18.52 /
  10.53 FPS** (ADR-0002 A7.5); 600 s/mode sign-off 50,627 frames, gate on all,
  0 drops/missed/stale, `check_ref` 0 LSB; `capture --suite` PASS, carotid
  tracker `0x23`, contrast 21.2 / 20.3 / 19.7 dB, lumen 3.94 / 3.89 / 3.92 mm.
- **A1–A5 fabric** (merged `7121a97`, not yet in silicon): `ACC_POOL` holds the
  full `N_pw` compound, `ACC0`/`ACC1` by `FRAME_SEQ & 1` (stride `0x126000`),
  drained `SOFT_RESET`, `ANGLE_COS_SIN`/`LOG_MODE` latched at frame start,
  `IRQ_ENABLE` W1S + `0x0A0` W1C, `N_PW` clamped, `SLVERR` on bursts, `VERSION`
  `0x020100`. Fit **12,019 ALM, 22,056 FF, 177/270 M10K, 79/84 DSP**; `clk_100`
  **WNS +0.356/+0.636 ns**, **WHS +0.276/+0.242 ns** (85/0 °C), Fmax
  **103.69/106.79 MHz**.
- **Software wired to that contract**: Core 1 reads the completed bank and sets
  its IRQ with W1S; the driver is W1S/W1C only and escalates a drain timeout to
  the drained soft reset, restoring Core 1's enable bit; merged `core1.bin`
  crc32 **0x2d817b93**, 24,596 B (the feat-only build was `0x8af0555c`).
- Driver: STOP drains in-flight, START waits for IDLE; restart resync keeps an
  early s+1 credit; aliased banks skip, not TORN; boot releases CPU1 **once**
  (ADR-0005 A1), `c1_peek --release` is manual hung-core recovery only.
- Track 1 (soft/doc only): ingest idle timer counts accepted datagrams;
  WAIT_FRAME locked/single-open; daemon control SET atomic under one Core 0/1
  ROI rule (`65535 -> 0 -> 1`); capture gates missed-delta and vs-ref; `view.py
  --csv` + broken-line lumen strip; boot reloads the module, builds `c1_peek`.
- Offline: `check_offline.sh` green, pytest 244, driver 19, `us_daemon` 2286,
  GHDL 7/7 full + 7/7 scaled. Golden rootfs `debian-trixie-armhf.tar` sha256
  `9a1794fa03031ce1a4a48c893504c14798977ac76c1d737d7d2172f584b5ee27`
  (`core1.bin` `0x7e617996`, `c1_peek` `90dd65c7…`).

## Next

- `CPCW_TOP_SLOW=1` 256 × 768 A1–A5 parity is **deferred until after the live
  silicon check**.
- Rebuild rootfs/FAT with the new `core1.bin` + `cpcw.ko` + `.rbf`, cold-boot
  and re-run the soak on the A1–A5 `.sof`, then extract onto p3 (operator step).

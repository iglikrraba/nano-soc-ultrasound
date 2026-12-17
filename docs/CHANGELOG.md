# Changelog

Engineering history of the nano-soc-ultrasound system. Hardware measurements
are recorded in [`BENCH_LOG.md`](BENCH_LOG.md); architecture decisions are in
[`adr/`](adr/).

## Current status (2026-12-16)

The A1–A5 fabric (`VERSION 0x020100`) and software stack are deployed and
signed off on the DE0-Nano-SoC: 50,751 live sign-off frames at 55.556 / 18.519 /
10.526 FPS with 0 stale, 0 drops, 0 missed and 0 LSB error against
`host/ref_fixed.py`. `core1.bin` crc32 is `0x2d817b93`; the Core 1 wall tracker
is alive in 64 KiB OCRAM. The full 256 × 768 `CPCW_TOP_SLOW=1` A1–A5 GHDL
parity gate closed on 2026-12-17 with 12/12 PASS (see below).

## 2026-12-17 — full-frame parity closed

- Full 256 × 768 `CPCW_TOP_SLOW=1` A1–A5 GHDL parity finished:
  `TESTS=12 PASS=12 FAIL=0 SKIP=0`, 57,573,681 ns simulated in 42,989 s wall.
  `full_256x768_frame`: 51,366,341 ns simulated, **peak 583, max 0 LSB,
  0 bad** — the A1–A5 fabric is bit-exact over the complete frame, not only
  on scaled rows and live reduced captures.

## 2026-12-16 — whole-system audit

- Host sign-off gates hardened: `host/capture.py`, `host/arm_gate_signoff.py`
  and `host/check_live.py` now fail on any mid-stream `STALE_RF` or `drops`
  frame; `host/view.py` tags them in the HUD and breaks the lumen trace;
  `--csv` no longer truncates its file.
- `sw/hps/app/us_daemon.cpp` seeds `n_pw_`, `debug_x2_` and `gain_shift_` from
  the driver's `GET_INFO` after a service restart, so exported frames carry
  the active fabric mode instead of defaults.
- Rebuilt `us_daemon` (`sha256 e9987221…`) and the Debian trixie armhf rootfs
  (`sha256 22417de4…`, 202,739,200 B).
- Documentation synced with the fit, Core 1 CRC and sign-off state; full-frame
  parity gate launched on the final source tree.
- Board `192.168.10.2` was unreachable during this pass (no ping reply, no
  FTDI serial device enumerated), so the host/daemon changes above were
  verified offline only.

## 2026-12-13 — A1–A5 deployed and signed off in silicon

- Merged the A1–A5 RTL correctness pass and the software wiring to the banked
  accumulator and frame-start shadows.
- Deployed `.rbf` (`sha256 85e3e97f…`, 2,001,200 B), `boot.scr`
  (`2887e3c0…`), `core1.bin` (crc32 `0x2d817b93`) and `install_on_board.sh`
  (`de5f5c22…`); verified a cold boot with one CPU1 release and
  `halt_reason 0`.
- Live sign-off: 600 s per mode, 33,330 / 11,108 / 6,313 frames at
  55.556 / 18.519 / 10.526 FPS, 0 stale, 0 drops, 0 missed, `wrong_n_pw 0`,
  `check_ref` 0 LSB, PSNR ∞, Pearson 1.000000 (50,751 frames).
- `check_ref`, `capture --suite --vs-ref`, pulsatile carotid tracking
  (lumen 3.17–4.02 mm at `N_pw = 3`) and `c1_peek` (`frames_tracked 58,059`,
  `frames_missed 0`) all pass.
- Rebuilt the golden rootfs and re-hashed it against the deployed artifacts.

## 2026-12-12 — A1–A5 RTL pass and host/driver hardening

- RTL changes (A1–A5): `ACC_POOL` holds the full `N_pw` compound;
  `ACC0`/`ACC1` alternate by `FRAME_SEQ & 1` with stride `0x126000`; drained
  `SOFT_RESET`; `ANGLE_COS_SIN`/`LOG_MODE` latched at frame start;
  `IRQ_ENABLE` W1S + `0x0A0` W1C; `N_PW` clamped; `SLVERR` on bursts.
- Fit closed at 12,019 ALM, 22,056 FF, 177/270 M10K, 79/84 DSP; scaled
  `sim/cpcw_top` 12/12 PASS, every pixel comparison 0 LSB.
- Host/driver hardening: ingest idle timer, `WAIT_FRAME` comparison under
  spinlock, atomic driver control `SET`, `view --csv`.

## 2026-12-10 — overlapped accumulator/DAS schedule signed off

- ADR-0002 Amendment 7: intra-angle overlap of `F2S_1`/`F2S_2` with the DAS
  row. Deployed bitstream measures 57.5 / 19.34 / 11.19 FPS free-running;
  pacing locked at 18.0 / 18.0 / 19.0 ms per angle (55.56 / 18.52 / 10.53 FPS).
- Pre-A1–A5 full 256 × 768 GHDL parity closed: `full_256x768_frame`
  51,360,901 ns simulated, peak 583, 0 LSB, 0 bad (46,800 s wall).
- 600 s/mode live sign-off and capture suite pass; golden rootfs rebuilt.

## 2026-12-09 — Core 1 exception stack window

- ADR-0005: five banked exception-mode stack slices in the 4 KiB OCRAM stack
  window, set before the GO handshake; release stub made immutable at
  `0xFFFFFE00`.
- `c1_peek --release` documented as manual hung-core recovery; cold boot
  releases CPU1 once.

## 2026-12-06 — offline hardening

- Added `host/rf_send.c` full-rate UDP sender and `host/arm_gate_signoff.py`
  sign-off tool; ADR-0002 Amendment 5 moved the three F2S masters to 64-bit
  data; added the documentation drift guard.

## 2026-11-26 — live bit-exact parity and real-carotid tracking

- Core 1 freeze root cause fixed (CTR/CCSIDR cache discovery); wall tracker
  retuned for the real carotid ROI; live FPGA-vs-model parity reached 0 LSB
  on chirp and carotid; ADR-0004 arm gate drafted.

## 2026-11-25 — Core 1 bring-up fixes

- Core 1 IRQ enable, cached telemetry snapshot, page-0 trampoline, private
  D-cache for OCRAM, steering-aware default geometry ROM (F2).

## 2026-11-24 — autonomous sequencer and contract audit

- Default geometry/apodisation ROMs and autonomous sequencer bring the
  fabric to 0 LSB against the model; contract audit defines calibration
  frame, completed-frame `FRAME_SEQ` and arm cadence; A4 resources verified.

## 2026-11-23 — SDR PLL fix, CSR bring-up, armhf rootfs

- Corrected the SDR PLL to 400 MHz (handoff `DENOM 0 / NUMER 31`), brought
  the ratified CSR block up on silicon, built the minimal armhf rootfs.

## 2026-11-21 — boot stack

- U-Boot 2026.07 + BSP from the Platform Designer handoff, Linux 6.12.43,
  driver, device-tree overlay and compressed bitstream staged to the SD card.

## 2026-11-20 — initial DSP fit gate

- Four-multiplier DAS lane revision closes at 77/84 DSP (79/84 after the
  sequencer multiplies), confirming the lane packing model.

## 2026-11-19 — in-vivo data and verification chain

- `tue-carotid` integration, fixed-point contract ratified against
  `ref_fp64`, ARM cross-builds, GIC ordering and UDP ingest receiver.

## 2026-11-18 — project baseline

- ADR-0002 (CPWC datapath and AMP split) and ADR-0003 (CSR map, kernel ABI,
  wire format); `host/ref_fp64.py` and `host/ref_fixed.py`; PICMUS dataset
  checks; datasheet corpus extraction.

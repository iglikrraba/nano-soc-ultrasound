# Bench log

Measurements from the DE0-Nano-SoC bench (`5CSEMA4U23C6`, Terasic DE0-Nano-SoC,
192.168.10.2). The bit-exact reference for every parity number is
`host/ref_fixed.py`; the architecture of record is in `docs/architecture/` and
`docs/adr/`.

## Deployed artifact set (A1–A5, 2026-12-13)

| Artifact | Size (B) | Identity |
| --- | --- | --- |
| `nano_soc_us.rbf` | 2,001,200 | `sha256 85e3e97f…`, CSR `VERSION 0x020100` |
| `boot.scr` | 6,313 | `sha256 2887e3c0…` (64 B header + 6,249 B data) |
| `core1.bin` | 24,596 | crc32 `0x2d817b93`, `sha256 cf917cca…` |
| `c1_peek` | 488,764 | `sha256 1f978504…`, fingerprinted to the above |
| `us_beamformer.ko` | 287,788 | vermagic `6.12.43-g611cc4c36039 SMP preempt mod_unload ARMv7 p2v8` |
| `us_daemon` | 1,884,960 | `sha256 e9987221…` (rebuilt 2026-12-16) |
| `debian-trixie-armhf.tar` | 202,739,200 | `sha256 22417de4…` (rebuilt 2026-12-16) |
| `install_on_board.sh` | 4,523 | `sha256 de5f5c22…` |

## FPGA fit and timing (`5CSEMA4U23C6`)

Quartus Prime Lite 25.1std, fitter successful 2026-12-13 11:32; source
`quartus/output_files/nano_soc_us.fit.summary` and `.sta.summary`.

| Resource | Measured | Budget | Utilisation |
| --- | --- | --- | --- |
| ALMs | 12,019 | 15,880 | 76 % |
| Registers (FF) | 22,056 | 60,376 | 37 % |
| M10K blocks | 177 | 270 | 66 % |
| Block memory bits | 1,302,819 | 2,764,800 | 47 % |
| DSP blocks | 79 | 84 | 94 % |
| Pins | 104 | 314 | 33 % |

| Corner | `clk_100` WNS | `clk_100` WHS | Fmax |
| --- | --- | --- | --- |
| 85 °C | +0.356 ns | +0.276 ns | 103.69 MHz |
| 0 °C | +0.636 ns | +0.242 ns | 106.79 MHz |

TNS/THS are 0.000. The 85 °C critical path is the PLL output counter clocking
the 100 MHz datapath. The per-entity DSP proof (`64` lane + `2` row + `2`
steer + `8` Hilbert + `1` envelope + `2` sequencer = 79 of 84) is in
`docs/architecture/cpcw-datapath.md` and `quartus/output_files/nano_soc_us.fit.rpt`
(lines 8232–8332 of the 2026-12-13 fit).

## Live throughput and locked pacing

Free-running measurements on the deployed bitstream with the ADR-0004 arm gate
on:

| `N_pw` | per frame | free-running FPS | per angle | locked slot | locked FPS |
| --- | --- | --- | --- | --- | --- |
| 1 | 17.4 ms | 57.5 | 17.40 ms | 18.0 ms | 55.56 |
| 3 | 51.7 ms | 19.34 | 17.23 ms | 18.0 ms | 18.52 |
| 5 | 89.4 ms | 11.19 | 17.88 ms | 19.0 ms | 10.53 |

The raw DAS compute floor is 63.6 / 21.2 / 12.7 FPS (15.73 ms/angle); the
768 KiB accumulator does not fit the 337.5 KiB M10K budget, so compounding is
DDR3-bound. `host/probe.py` `SILICON_ANGLE_PERIOD_NS` and
`silicon_n_pw_fps()` carry the locked table; every live tool paces from it.

## Live sign-off — 2026-12-13, 600 s per mode

Carotid source, `host/rf_send` (C), ADR-0004 arm gate on, cold boot, one Core 1
release. Host: `host/out/arm_gate_signoff_audit.json`.

| `N_pw` | frames | observed FPS | stale | drops | missed | `wrong_n_pw` | `check_ref` |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 1 | 33,330 | 55.556 | 0 | 0 | 0 | 0 | 0 LSB |
| 3 | 11,108 | 18.519 | 0 | 0 | 0 | 0 | 0 LSB |
| 5 | 6,313 | 10.526 | 0 | 0 | 0 | 0 | 0 LSB |

50,751 frames total, `ARM_GATE` set on every frame, 0 stale, 0 dropped frames,
0 missed, 3 post-stop in-flight frames allowed, `tracker_flags 0x23`.
Final `c1_peek`: `frames_tracked 58,059`, `frames_missed 0`, `halt_reason 0`,
`fabric_errors 0`, `fifo_overrun 0`, `spurious_irq 0`, `drops 0`.

## Silicon-vs-model parity

`host/check_ref` compares every live 256 × 768 uint8 frame pixel-for-pixel with
`host/ref_fixed.py`:

| Mode | max abs error | mean error | PSNR | Pearson | exact fraction |
| --- | --- | --- | --- | --- | --- |
| carotid `N_pw = 1` | 0 LSB | 0.0 | ∞ dB | 1.000000 | 1.0 |
| carotid `N_pw = 3` | 0 LSB | 0.0 | ∞ dB | 1.000000 | 1.0 |
| carotid `N_pw = 5` | 0 LSB | 0.0 | ∞ dB | 1.000000 | 1.0 |

`host/capture --suite --vs-ref` also passes on chirp (`N_pw = 1`, peak 136,069)
and carotid (`N_pw` 1/3/5, peaks 33,772 / 87,075 / 99,772), 24 frames each,
0 CRC errors, 0 drops, 0 missed, distinct chirp/carotid histograms.

A1 was also proven from a cold boot before any `N_pw` 3/5 frame had ever run:
first stream carotid `N_pw = 1`, `check_ref` 0 LSB / PSNR ∞ / Pearson 1.000000,
`frames_tracked 9`, `frames_missed 0`, `scan_us 1264`, `tracker_flags 0x23`.

## Core 1 wall tracking on live pulsatile carotid

Capture: 121 frames at `N_pw = 3`, 18.52 FPS over 6.48 s, 0 drops, 0 missed
(`host/out/live_pulse.csv`; rendered in `docs/images/carotid_lumen_tracking.png`).

| Quantity | Measured range | Mean |
| --- | --- | --- |
| lumen diameter | 3.17–4.02 mm | 3.75 mm |
| anterior wall depth | 10.31–11.03 mm | 10.50 mm |
| posterior wall depth | 14.20–14.34 mm | 14.26 mm |
| Core 1 `scan_us` | 1,259–1,324 µs | 1,301 µs |

At 18.0 ms per angle the `N_pw = 3` frame budget is 54.0 ms, so Core 1 uses
2.5 % of the budget per frame. The `N_pw = 1` pulsatile capture measured lumen
3.14–4.06 mm (mean 3.43), `scan_us` 1,254–1,349 µs.

## GHDL simulation

- Scaled `sim/cpcw_top` (12 tests, `CPCW_TOP_SLOW` unset): all pass, every
  pixel comparison 0 LSB and 0 words over 1 LSB. `sim/axi3_bus` 18/18,
  `sim/smoke` 3/3, `sim/sqrt_pipe` 6/6, `sim/das_lane` 9/9,
  `sim/hilbert_log` 15/15.
- Full 256 × 768 `CPCW_TOP_SLOW=1` parity, 2026-12-10 build
  (pre-A1–A5): `full_256x768_frame` 51,360,901 ns simulated, peak 583,
  0 LSB, 0 bad; 43,263 s wall (46,800 s total, 7/7 PASS).
- Full 256 × 768 `CPCW_TOP_SLOW=1` parity, A1–A5 tree (launched 2026-12-16
  20:49 with `SIM_BUILD=sim_build_full`, finished 2026-12-17 08:45):
  **TESTS=12 PASS=12 FAIL=0 SKIP=0** — 57,573,681 ns simulated in 42,989 s
  wall (~11.9 h). `full_256x768_frame`: 51,366,341 ns simulated, 37,697 s
  wall, **peak 583, max 0 LSB, 0 bad**; `default_geom_multi_angle`:
  peak 548, max 0 LSB, 0 bad.

## Offline checks

`scripts/check_offline.sh` passes on the current tree: host pytest 266 passed,
`us_arm_decision` 25, `us_daemon` 2,304, `wall_tracker` 679, `core1_tick` 30,
five fast cocotb sims, GHDL `-Wall -Werror` analysis/elaboration and
`git diff --check`. `udp_ingest_test` passed 16/16 unskipped on this host even
with `net.core.rmem_max` = 212,992 B (the full-rate bench target raises it to
4 MiB via `setup_rt_ingest.sh`); the ARM cross-build and `uapi_abi_test` pass.

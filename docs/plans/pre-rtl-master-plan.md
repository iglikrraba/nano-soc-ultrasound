# Master Engineering Plan: nano-soc-ultrasound Pre-RTL & Integration Fixes

**Agent Execution Constraint (Ground Truth):** Follow the authority order:
`Measurement > host/ref_fixed.py > host/ref_fp64.py > docs/architecture/cpcw-datapath.md + ADR-0002 + ADR-0003 > AGENTS.md / comments`.
1. Prove the bug before fixing it — write/run a failing test before patching.
2. Interface changes require updating `docs/adr/` and `docs/architecture/` before landing code.
3. End every session by updating `docs/PROJECT_STATE.md` and `docs/journal/YYYY-MM-DD.md`.

## Phase 0 — Branch Merges & Build Verification ([BLOCKER])
- [x] 0.1 Merge `feat/sw-sync-and-cross` (`1f9817a`) into `main` (`3531525`), verify `C16.10` (`4 MiB` window + shifted selectors), remove `kSamples` rewrite in `test_probe.py` (`C16.15`).
- [x] 0.2 Merge `feat/rtl-sqrt-pipe` (`0d4d7dd`) into `main` (`ROOT_BITS=18`, `ENV_LATENCY=19`).
- [x] 0.3 Verify ARM Cross-Builds & NEON Baseline (`sw/core1` ELF = 20.3 KB `< 0xFFFFFCC0`, `us_beamformer.ko` = 231 KB, `.dtbo` = 1.1 KB verified in Step 1; complete `sw/hps/app`, `cpwc_neon.arm`, and `qemu-arm` NEON execution with newly installed `g++-arm-linux-gnueabihf` + `qemu-user`).

## Phase 1 — Architecture & Documentation Fixes
- [x] 1.1 Fix Lane Throughput Semantics (`AGENTS.md` #4, `ADR-0002` Decision 2, `D10.3`, `D16.2`): 16 parallel lanes, 1 channel/lane/clock, 16-to-1 tree emits 1 pixel every 8 clocks (`12.5 Mpix/s -> 15.73 ms/angle`), `sqrt_pipe` `LATENCY = ROOT_BITS + 1 = 18` (`LAG = 17`).
- [x] 1.2 Replace Stale 5-Multiplier List (`AGENTS.md` #4, `cpcw-datapath.md`, `ADR-0002`, `D10.4`, `D16.4`): remove `d·fs/c`; document the exact `5CSEMA4` DSP modes (`18×18`/`18×19` [2/blk capacity], `18×25`, `20×24`/`27×27` [1/blk]) **and the measured packing** (1 block/multiply for the lane's broadcast/narrow shapes), per-lane vs. shared multipliers, and the `row_apod` optimization. Final numbers in ADR-0002 Amendment 4.
- [x] 1.3 Standardize Fixed-Point Q-Format Labels, Bit Widths & Rounding Contract (`D8`, `C3`, `C16.5`, `cpcw-datapath.md`, RTL Invariant #9): unified sign-bit convention; `dx` 17b signed `Q10.6`, `|dx|` 16b `UQ10.6`, `r²` 33b `UQ21.12`, `r` 17b `UQ11.6`, `tx` 18b `Q11.6`, `env_pow` 36b `[35:0]`, `env_mag` 18b `[17:0]`; specify two's-complement arithmetic-shift rounding toward `+∞` + `interp_q4` `+0.125 LSB` tie bias.
- [x] 1.4 Fix Remaining Document Contradictions & Arithmetic Errors: `256 B = 32 beats = two 16-beat bursts` (`D2.4`); `tx_delay_offset` watermark prose (`D2.3`); ROI vs. record `sqrt` bounds (`D8.1`); parity axis (`C2`); `ref_fp64.py` docstring (`C16.16`); `111.67 MB/s` (`D12.1`); `447.6 / 450 / 472.3` ring spans (`D7.2`); `ADR-0002` Context inline strike (`D16.14`); `-0.13% / +8.19% / +16.51%` margins (`D6`); `-49 dB` code `46.5` / `2–7` codes (`C17`); `60,376` FF limit (`D3`/`D10.5`); `KEY0`/`KEY[0]`, `FRAME_SEQ`/`FRAME_COUNT`, `0x034` gap, `1.875 MiB` `udp_ingest.cpp` comment.

## Phase 2 — Fixed-Point, Mathematical & Signal-Processing Fixes
- [x] 2.1 Eliminate Fabric CORDIC & `Q1.15` Angle Error (`§15.2` vs `§15.4`, `D14`): Core 0/1 writes `Q2.21` `ANGLE_COS_SIN[0..9]` (`10 × int32`) at `0x070..0x097` (preserving `0x038..0x064`), enforce `|θ| <= 21.0°`.
- [x] 2.2 Specify Hardware Apodisation `/(z * 64)` & `z_gain` Realization: per-row `inv_z` (`S=22` vs `S=30`) + 768-entry row table (`~4 M10Ks`).
- [x] 2.3 Factor `interp_q4` (`((a<<6)+(b-a)*frac+2)>>2`), resolve `rf_i * w'` (`19b Q15.3` vs `20×16` DSP), precompute `row_apod[0..63]` per row into M10K shadow LUTs (-8 DSPs).
- [x] 2.4 Fix `sqrt_pipe.vhd` rounding overflow at `2^(2N)-1`, parameterize `isqrt()` radicand guard (`33` DAS / `36` env), clean `edges` duplicate (`fc164b8`).
- [x] 2.5 Add explicit symmetric saturation clamp (`[-131072, +131071]`) to `env_pre` and require `GAIN_SHIFT >= 5` for full-scale safety.
- [x] 2.6 Resolve Single-Pass `log2(m/peak)` Causality (Locked Option B): add `LOG_REF_PEAK` (`0x098`) + `FRAME_PEAK_ENV` (`0x09C`) CSRs for 1-frame lagged peak normalization; keep Core 1 tracking on pre-log `ACC_POOL`/envelope.
- [x] 2.7 Address Spatial Hilbert Frequency Mismatch (`0.3963 cyc/px`): test re-fitting 15-tap Type-III LS passband `[0.14, 0.43]` at 0 extra hardware cost vs. `[0.14, 0.36]`.

## Phase 3 — Ring Buffer, CSR & RTL Datapath Architecture
- [x] 3.1 Fix Cross-Slab Prefetch Impossibility & Circular `k[8:0]` / `(j+1) mod 256` Wrap (Locked Option A): two-sided monotonic per-row watermark `floor(row_max[z]) + 1 <= write_k <= floor(row_min[z]) + 511`, remove `j+1` clamp, enforce `|θ| <= 21.0°`; expand `das_lane` exported vectors (`C16.7`) to 128 channels.
- [x] 3.2 Prevent VHDL `0 * 'X' = 'X'` Poisoning on Inactive Taps: `inside_0` gates the tap before the multiplier and the accumulator (`rtl/das/das_lane.vhd`, "Inactive-tap gating (Plan 3.2)"); `rf_lane_bank` zero-initialises both Odd/Even M10K arrays so an unwritten word is defined RF, not `'X'`.
- [x] 3.3 Partition Hilbert Line Buffer & Add Flush: `rtl/mem/hilbert_linebuf.vhd` is **16 row banks × 256 × 32 bit** (16 M10K, 13 data + 3 banking headroom), one bank per output row so the 15 taps read 15 different banks on one clock, plus the `bypass` port for the `x[n+7]` centre tap. The 7-row flush (+14,336 clocks) is a sequencer action: nothing drives rows yet, so it lands with the Phase-1 row sequencer (Next task 2).
- [x] 3.4 Enforce MLAB Lane Delays & Pre-`sqrt` Pipeline Registers: three 32-word `ramstyle="MLAB"` delay RAMs per lane (`tx` 18 b, `misc` 4 b, `apod` 16 b) replace 19-deep shift chains (11,552 FFs → **17,920 MLAB bits**); `dx` registered before the multiplier, reset removed from data/product registers so PREG is usable. Fit: WNS +0.990 ns at 100 MHz.
- [x] 3.5 Execute Mandatory Pre-RTL Quartus `5CSEMA4U23C6` Skeleton Fit Gate: **9,280 ALMs (58 %) / 18,761 FFs (31 %) / 165 M10K / 17,920 MLAB / 77 of 84 DSP**, `clk_100` WNS +0.990 ns, WHS +0.188 ns, TNS/THS 0, Fmax **110.99 MHz**, 0 °C +0.917 ns. Critical path 9.01 ns. See `quartus/README.md` and ADR-0002 Amendment 4.

## Phase 4 — HPS-FPGA, DDR3 Pools, U-Boot, Core 1 Boot, GIC, DT & UDP Ingest
- [x] 4.1 Double-Buffer `RF_POOL` (`RF_A/B`) and `PIXEL_POOL` (`PIX_A/B`) inside `8 MiB` `0x3F000000` carve-out with non-aliasing `mmap` selectors (`4 MiB` window or `8 MiB` window) & atomic CSR frame latching: `0x000000`/`0x230000` RF, `0x520000`/`0x550000` PIX, `0x460000` ACC; UAPI selectors `0x400000`/`0x800000`, `uapi_abi_test` passes; frame-boundary latch specified in ADR-0003 §2.1 and re-armed explicitly by the driver.
- [x] 4.2 Enforce `F2S_0` two 16-beat bursts/row, `F2S_2` `ACC_POOL`->`PIXEL_POOL` `BVALID` barriers, and `FRAME_DONE` IRQ only after final `PIXEL_POOL` `BVALID`. `cpcw_sequencer` drives the production DMA engines; `sim/axi3_bus` 13/13 and the `sim/cpcw_top` barrier check pass.
- [x] 4.3 Specify U-Boot `.rbf` + `APPLYCFG` (from OCRAM while DDR3 idle) + `FPGAPORTRST` sequence, direct `clk_100` bridges, native `altera_pll`, and `pll_locked`-gated reset. **Done, one documented deviation:** `boot/boot.cmd:24-44` stages the RBF in DDR3 (`fatload … 0x04000000`), flushes D-cache and calls `fpga load 0`, then `bridge enable 0x7` — which restores `SYSMGR_FPGAINFGRP_MODULE` + `SDR_CTRLGRP_STATICCFG.APPLYCFG` (`socfpga_sdram_apply_static_cfg()`) + `BRGMODRST` + the NIC-301 remap *before any F2S master is started*, so the APPLYCFG precondition ("the CPU must not access SDRAM") holds. Staging in OCRAM is impossible for the image itself: the compressed RBF is 1,905,624 B against 64 KiB of OCRAM (`boot/README.md`), so the binding requirement is the idle-DDR3 window, which is met. Gates: all four HPS bridge clocks are `pll_0.outclk0` = `clk_100` (`quartus/qsys/hps_subsys.qsys:825-850`), `pll_0` is `kind="altera_pll" version="25.1"` with `gui_use_locked=true` (`:622`, `:822`), and the fabric reset is `KEY0 and pll_locked_export and h2f_reset_reset_n` released synchronously into `clk_100` through a 3-FF chain (`rtl/top/cpcw_top.vhd:566-573`).
- [x] 4.4 Fix Core 1 Boot Live-Fetch Race & BootROM `0x0` Remap Bug (Locked Option B: `0xFFFFFE00` U-Boot `WFE` stub + `DSB` + `CORE1_GO_MAGIC` + `SEV` + `ICIALLU; DSB; ISB`, stack strictly `< 0xFFFFFCC0`). Implemented as specified: `sw/core1/boot_stub.S` (WFE poll of the GO word, `ICIALLU`+`BPIALL`+`DSB`+`ISB`, branch to `0xFFFF0000`), addresses in `sw/core1/core1_boot.h:27-36`, U-Boot side in `boot/boot.cmd:46-74` (stub copied to `0xFFFFFE00`, GO word zeroed, `0xE51FF004`/`0xFFFFFE00` trampoline at `0x0` for the BootROM remap, `mpumodrst` bit 1 released), Core 0 side in `sw/hps/app/core1_loader.cpp:31-62` (`DSB` → GO magic → `DSB`+`SEV`), stack `__stack_top = 0xFFFFFC00` with a 4 KiB-headroom `ASSERT` (`sw/core1/core1_ocram.ld:41`). Covered by `make -C sw/core1/test` (566 checks incl. GIC/MMU) and `core1_load_test`. **Remaining gap:** the sequence has not yet been observed on silicon — the first item of the Milestone C checklist in `boot/README.md`.
- [x] 4.5 Fix Linux Device Tree Overlay: `sw/hps/driver/us_beamformer.dts` disables `sram@ffff0000`, `ocram-ecc@ffd08144` and `cpu@1` (with `maxcpus=1`), declares the `0x3F000000` 8 MiB `no-map` pool, enables EMAC1 at `0xFF702000`, and records `f2h_irq0[0..1]` as `<0 40 4>`, `<0 41 4>`; builds to a 1,127 B `.dtbo`.
- [x] 4.6 Harden Core 1 GIC Driver (`dsb` before `EOIR`, raw `IAR` contract in `core1_gic.h`); verify Core 0 ownership of `GICD_ICFGR4` / `ITARGETSR18` on hardware.
- [x] 4.7 Fix `udp_ingest.cpp` `C16.1`/`C16.9`/`C16.11` (`make -C sw/hps/app check` → `PASS udp_ingest: 15 cases` + `PASS core1_loader`; `sysctl net.core.rmem_max >= 4194304` + `SCHED_FIFO` target rootfs hardening pending hardware bring-up).

## Step 2 evidence (2026-11-19)

| Check | Result |
| --- | --- |
| 0.3 `sw/hps/app` | cross-builds with `CXX=arm-linux-gnueabihf-g++`; ARM ELF32, `PASS uapi_abi` under `qemu-arm` |
| 0.3 `neon_baseline` | `make arm` → `cpwc_neon.arm`; `cpwc_neon_test.arm` under `qemu-arm`: **10/10 PASS**, checksum `48df73abf7c806f0` |
| 0.3 NEON parity | ARM NEON checksum == x86-64 scalar checksum (bit-identical) |
| 0.3 driver | `us_beamformer.ko` 239,068 B; `.dtbo` 1,127 B |
| 1.1 lane semantics | 16 lanes × 1 channel/clock, 1 pixel / 8 clocks → 12.5 Mpix/s, 15.73 ms/angle; `LATENCY=18`, `LAG=17` in AGENTS, ADR-0002 A3, datapath |
| 1.2 DSP | **Measured, not estimated**: 4 lane multipliers = 64 blocks + 2 array row mults + 2 `tx_steer` (`18×25`) + 8 `hilbert_fir` + 1 `envelope` = **77/84**, 7 free; `frac·Δ` ALM shift-add and `log2_lut` = 0 DSP |
| 1.3 Q formats | `dx` 17b Q10.6, `|dx|` 16b UQ10.6, `r²` 33b UQ21.12, `r` 17b UQ11.6, `tx` 18b Q11.6, `env_pow` 36b, `env_mag` 18b; rounding ties→+∞ documented and tested |
| 1.4 contradictions | 32 beats/two bursts, 111.67 MB/s, −0.13/+8.19/+16.51 %, 60,376 FF, 0x034 closed, FRAME_SEQ/FRAME_COUNT split, parity axis = axial, docstring fixed, 21° bound |
| 2.1 angles | Q2.21 `ANGLE_COS_SIN` @0x070..0x097; integer CORDIC (worst 5.5e-7 rad); `|θ|≤21.0°` rejected not clamped |
| 2.2 `inv_z` | `S=22` adopted: 10-bit reciprocal, <1 index bin, parity **+0.18 dB** PICMUS / **+0.03 dB** carotid |
| 2.3 `row_apod` / `interp` | `row_apod` bit-exact, −8 blocks; factored interp bit-exact incl. negatives; `rf_i` Q15.3 loses **0.01 dB**, −8 blocks |
| 2.5 saturation | `env_pre` clamped `[-131072,+131071]`; wrap at `GAIN_SHIFT=0` proved then removed; `GAIN_SHIFT>=5` documented |
| 2.6 lagged peak | `LOG_REF_PEAK` 0x098 + `FRAME_PEAK_ENV` 0x09C; driver auto re-arm; parity Δ **+0.00 dB** |
| 2.7 Hilbert | `[0.14,0.43]` adopted: carotid **39.19 → 39.83 dB**, PICMUS −0.08 dB, gain@0.3963 **−0.240 → +0.143 dB** |
| 3.1 ring | `(j+1) mod 256`; watermark `floor(row_max)+1 ≤ write_k ≤ floor(row_min)+511`; 0 violations PICMUS + carotid; ±21° span 508.7/510 |
| 4.2 `F2S_2` spec | dual-stream order specified (ADR-0003 §5, datapath, AGENTS #3); RTL enforcement is still open |
| C16.7 vectors | `das_lane` 8 × 128, rel 0…510, poisoned `even[0]`, apod 0 edges, negative RF |
| regression | `uv run pytest` **106 passed**; `sim/sqrt_pipe` 6/6; `sim/smoke` 3/3; `make -C sw/hps/app check` PASS |

## Step 3 evidence (2026-11-21) — integration sync and pre-bring-up verification

| Check | Result |
| --- | --- |
| 3.5 fit gate | `quartus_sh --flow compile quartus/nano_soc_us` **fitter successful**: 9,280 ALMs (58 %), 18,761 FFs (31 %), 165 M10K (61 %), 17,920 MLAB bits, **77/84 DSP (92 %)** |
| 3.5 timing | `clk_100` **WNS +0.990 ns**, WHS +0.188 ns, TNS/THS 0.000, **Fmax 110.99 MHz**; critical path 9.01 ns |
| 3.5 artefacts | `quartus/hps_isw_handoff/hps_subsys_hps_0/` populated; `quartus/output_files/nano_soc_us.sof` written |
| 3.2/3.3/3.4 | lane tap gating + zero-init ring; 16-bank Hilbert line buffer with `x[n+7]` bypass; three 32-word MLAB delay RAMs per lane |
| DSP breakdown | 64 lane + 2 array row + 2 `tx_steer` + 8 `hilbert_fir` + 1 `envelope` = 77; `frac·Δ` and `log2_lut` = 0 DSP |
| `tx_steer` contract | 4-clock lead: the sequencer must launch `xp/z` four clocks before the `ch=0..7` group (ADR-0002 Amendment 4 §5) |

## Milestone B evidence (2026-11-24)

| Check | Result |
| --- | --- |
| real clocks | `mpuclk` 925 MHz / `mpu_periph_clk` 231.25 MHz; core1 uses `US_CORE1_CPU_HZ=925000000`, `US_CORE1_PERIPH_HZ=231250000` |
| core1 | `core1.bin` 20,816 B, `__image_end` 0xFFFF8578 (26,248 B headroom); `make -C sw/core1/test` 566 checks |
| rootfs | `systemd-sysv` in `PKGS`; tarball check asserts `sbin/init` and `sbin/reboot`; staged, tarball pending the container |
| log peak | `LOG_REF_PEAK` / `FRAME_PEAK_ENV` 18-bit raw; `log2_lut(C_REF_BITS=18, C_REF_IS_RAW=true)` |
| ROMs | 768 x 96-bit row table pre-initialised from `C_DEFAULT_GEOM`; apod LUTs zero-init and refreshed by `APOD_LOAD`; 16 M10K inferred for the LUTs, 6 for the row table |
| sequencer | N_pw walk, two-sided watermark, 4-clock `tx` lead, `BVALID`-barriered RMW, 7-row flush, single-shot arm |
| system sim | `sim/cpcw_top` 16x16: `N_pw=1` peaks 619/590 == model, **0 LSB max, 0/256 over 1 LSB**; `N_pw=3` peak 1125 == model, 0 LSB, barrier + flush PASS |
| fit | 11,926 ALM (75 %), 21,524 FF (36 %), 177/270 M10K, 79/84 DSP |
| timing | `clk_100` WNS **+0.223 ns**, TNS 0.000, WHS **+0.209 ns**, THS 0.000, Fmax 102.28 MHz |
| regressions | `axi3_bus` 13/13, `das_lane` 9/9, `hilbert_log` 15+1, `sqrt_pipe` 6/6, `smoke` 3/3, `cpcw_top` 3/3 + `check`, pytest 106, `sw/hps/app check` PASS |

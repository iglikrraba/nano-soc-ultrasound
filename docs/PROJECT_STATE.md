# Project state

> Injected into every session via `instructions`. Keep under ~40 lines. Details
> belong in ADRs and `docs/architecture/`, not here.

**Updated:** 2026-11-21

## Verified working

- Quartus 25.1std, `5CSEMA4U23C6`; A4 budget 40K LE / 15,880 ALM / 60,376 FF / 270 M10K /
  84 DSP. **`main` regenerates the fit gate exactly** (clean `qsys-generate` + full
  compile): 9,280 ALM (58 %), 18,761 FF (31 %), 165 M10K (61 %), 17,920 MLAB,
  77/84 DSP (92 %), 104 pins; `clk_100` WNS +0.990 / WHS +0.188 ns, TNS/THS 0,
  Fmax 110.99 MHz, 0 °C +0.917. `quartus/hps_isw_handoff/hps_subsys_hps_0/` and
  `.sof` (5,093,729 B) are produced. `blink_top` still proves PLL/pins (16 ALM, +7.623).
- DSP demand is measured, not estimated (ADR-0002 Amendment 4): 64 lane + 2 array row
  + 2 `tx_steer` + 8 `hilbert_fir` + 1 `envelope` = 77; `frac·Δ` ALM shift-add and
  `log2_lut` are 0 DSP. `tx_steer` is 4 clocks deep, so the Phase-1 sequencer must
  launch `xp/z` 4 clocks before the `ch=0..7` group.
- UAPI 4 MiB, selectors `0x400000`/`0x800000`; `uapi_abi_test` passes. Step 2 Q2.21
  `ANGLE_COS_SIN` + `LOG_REF_PEAK`/`FRAME_PEAK_ENV`; 19-bit Q15.3 `rf_i`; `inv_z` S=22.
- Driver re-arms each frame explicitly after the ACC/RF/PIX and peak writes (ordered
  `wmb()` + `SINGLE_SHOT` CONTROL write) and refuses a CSR major != 2;
  `us_beamformer.ko` 243,620 B against `/tmp/kbuild-cv`.
- GHDL 5.0.1 + cocotb 2.1: `sim/smoke` 3/3, `sim/sqrt_pipe` 6/6, `uv run pytest`
  106 pass, `ghdl -i`/`-m` over `rtl/ tb/` clean. Stale `tb/sqrt_pipe_harness.vhd`
  retired (superseded by `sim/sqrt_pipe/`).
- Cross-builds: `sw/core1` `__image_end = 0xFFFF5788`; `sw/hps/app` ARM ELF32; `.dtbo`
  1,127 B; `cpwc_neon_test.arm` under `qemu-arm` 10/10, checksum 48df73abf7c806f0 =
  x86-64 scalar; `make -C sw/hps/app check` (udp_ingest 15, core1_loader) PASS;
  `sw/core1/test` PASS.
- Host parity (PICMUS 192×768): 47.12/47.55/47.48 dB for N_pw 1/3/5, Pearson
  0.9995–0.9997; carotid N_pw=5: 39.83 dB, 0.9991.

## Known gaps

- `cv_bsp_generator.py` emits all four preloader headers from our handoff, but its
  `pll_config.h` gives an 80 MHz SDRAM clock (25 MHz × 32/5, then /2) against the
  400 MHz the EMIF is timed for; the board reference uses DENOM 0 / NUMER 31. Settle by
  reading CLKMGR `SDRPLL_VCO`/`DDRDQSCLK` on silicon before trusting DDR3.
- HPS `Address Command (setup)` I/O panel reports −0.394 ns; not in the timing summary.
- No permanent cocotb lane/log2/Hilbert tests. ARM binaries only under `qemu-arm`; the
  kernel driver never ran. No pixel sequencer: `xp/z` are CSR-static.

## Next three tasks

1. Settle the SDR PLL value, then build the preloader from the handoff with the
   `cv_bsp_generator.py` output in `board/terasic/de0-nano-soc/qts/`.
2. Phase-1 sequencer: launch `xp/z` 4 clocks before the `ch=0..7` group and implement
   the single-shot arm the driver now relies on.
3. Permanent cocotb `tb_das_lane`/`tb_log2_lut`/`tb_hilbert_fir`, then Phase-1 lane RTL.

## Open questions

- 1/64-sample lattice is the parity limit (~6 dB/fraction bit); 1/128 deferred.
- Tracking on Core 1 or fabric; 64 KB OCRAM enough for FreeRTOS + it? `F2S` 64- vs
  128-bit (D16.8) needs an ADR.

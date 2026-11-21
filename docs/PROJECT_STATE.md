# Project state

> Injected into every session via `instructions`. Keep under ~40 lines. Details
> belong in ADRs and `docs/architecture/`, not here.

**Updated:** 2026-11-21

## Verified working

- Quartus 25.1std, `5CSEMA4U23C6`; A4 budget 40K LE / 15,880 ALM / 60,376 FF / 270 M10K /
  84 DSP. `main` regenerates the fit gate exactly: 9,280 ALM (58 %), 18,761 FF (31 %),
  165 M10K, 17,920 MLAB, 77/84 DSP, `clk_100` WNS +0.990 / WHS +0.188 ns, 110.99 MHz.
  `hps_isw_handoff/hps_subsys_hps_0/` and `.sof` are produced.
- DSP demand is measured (ADR-0002 Am. 4): 64 lane + 2 array + 2 `tx_steer` + 8 Hilbert
  + 1 envelope = 77; `frac·Δ` and `log2_lut` are 0 DSP. `tx_steer`'s 4-clock lead is a
  sequencer contract, not a detail.
- **Boot stack** (`boot/`, built out of tree in `soc-build/`): U-Boot 2026.07 + our QSys
  BSP → `u-boot-with-spl.sfp` 930,088 B; linux-socfpga 6.12.43 → `zImage` 6,576,848 B +
  `-@` DTB 26,496 B; `us_beamformer.ko` 242,668 B (`vermagic=6.12.43-g611cc4c36039 SMP
  preempt`); RBF 1,880,440 B compressed / 4,244,820 B; `core1_stub.bin` 68 B; `boot.scr`
  4,805 B. Overlay applies with `fdtoverlay` (cpu@1/OCRAM disabled, pool + CSR node okay);
  the SPL carries our BSP word `0x000400F8` at `0xba80`.
- UAPI 4 MiB, selectors `0x400000`/`0x800000`; Step 2 Q2.21 `ANGLE_COS_SIN` + lagged
  peak; driver re-arms each frame after the pool/peak writes and gates CSR major 2.
- GHDL 5.0.1 + cocotb 2.1: `sim/smoke` 3/3, `sim/sqrt_pipe` 6/6, `pytest` 106 pass,
  `ghdl -i`/`-m` over `rtl/ tb/` clean.
- Cross-builds: `sw/core1` image 15,312 B; `sw/hps/app check` PASS (udp_ingest 15,
  core1_loader); `sw/core1/test` PASS; `cpwc_neon_test.arm` 10/10 under `qemu-arm`,
  checksum 48df73abf7c806f0 = x86-64 scalar.
- Host parity (PICMUS 192×768): 47.12/47.55/47.48 dB for N_pw 1/3/5; carotid 39.83 dB.

## Known gaps

- **SDR PLL**: the generated `pll_config.h` solves to VCO 160 MHz / SDRAM 80 MHz
  (denom 4, numer 31) while the EMIF is timed for 400 MHz; the board reference uses
  denom 0. Read `0xFFD040C0` on silicon before trusting DDR3 (`boot/README.md` has the
  two-line fix). `cv_bsp_generator.py` needed no XML/tag change.
- HPS `Address Command (setup)` I/O panel is −0.394 ns; it is not in the timing summary.
- No permanent cocotb lane/log2/Hilbert tests. Driver and ARM binaries have never run on
  hardware. No pixel sequencer: `xp/z` are CSR-static.

## Next three tasks

1. Boot the board: `SW10` = `00000` (FPP x16), preloader in the A2 partition, check UART
   and the SDR PLL read-back.
2. Phase-1 sequencer: launch `xp/z` 4 clocks before the `ch=0..7` group, and implement
   the single-shot arm the driver relies on.
3. Permanent cocotb `tb_das_lane`/`tb_log2_lut`/`tb_hilbert_fir`, then Phase-1 lane RTL.

## Open questions

- 1/64-sample lattice is the parity limit (~6 dB/fraction bit); 1/128 deferred.
- Tracking on Core 1 or fabric; 64 KB OCRAM enough for FreeRTOS + it? `F2S` 64- vs
  128-bit (D16.8) needs an ADR.

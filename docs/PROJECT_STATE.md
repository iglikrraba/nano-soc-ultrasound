# Project state

> Injected into every session via `instructions`. Keep under ~40 lines.
> Update at the end of every working session. Details belong in ADRs and
> `docs/architecture/`, not here.

**Updated:** 2026-11-19

## Verified working

- Quartus 25.1std, part `5CSEMA4U23C6`; budget against the **A4**: 40K LE / 15,880 ALM
  / 60,376 FF / 270 M10K / 84 DSP. `quartus/nano_soc_us` compiles clean: 16 ALM,
  40 registers, 1/5 PLL, 0 M10K, 0 DSP; **WNS +7.623 ns**, **WHS +0.396 ns**, TNS/THS 0.
  `FPGA_CLK1_50` = `PIN_V11`, 50 MHz → ALTPLL → 100 MHz.
- `feat/sw-sync-and-cross` + `feat/rtl-sqrt-pipe` merged (`--no-ff`). UAPI 4 MiB,
  selectors `0x400000`/`0x800000`; `uapi_abi_test` passes with no `kSamples` rewrite.
- Step 2 landed: Q2.21 `ANGLE_COS_SIN` + `LOG_REF_PEAK`/`FRAME_PEAK_ENV`
  (`US_CSR_VERSION 0x020000`), circular ring with the per-row watermark, 19-bit Q15.3
  `rf_i`, `inv_z` `S=22`, `row_apod`, clamped 36→18 envelope, Hilbert `[0.14, 0.43]`.
- GHDL 5.0.1 + cocotb 2.1: `sim/smoke` 3/3, `sim/sqrt_pipe` **6/6**; `uv run pytest`
  **106 passed**; `make -C sw/hps/app check` PASS (13 UDP cases + ABI).
- Cross-builds: `sw/core1` `__image_end = 0xFFFF5788 < 0xFFFFFCC0`; `sw/hps/app` ARM
  ELF32; `us_beamformer.ko` 239,068 B (against `/tmp/kbuild-cv`); `.dtbo` 1,127 B.
  `cpwc_neon_test.arm` under `qemu-arm`: **10/10**, checksum `48df73abf7c806f0` —
  identical to x86-64 scalar, so the NEON path is proven, not assumed.
- Host parity (PICMUS 192×768): **47.12 / 47.55 / 47.48 dB** for `N_pw` 1/3/5,
  Pearson 0.9995–0.9997. Carotid `N_pw=5`: **39.83 dB**, 0.9991.

## Known gaps

- No datapath RTL: `sqrt_pipe` is the only entity; `blink_top` the only fit, and no
  ALM/FF figure exists for a lane array. ARM binaries run under `qemu-arm`, not the
  board; the kernel driver compiles but has never run.

## Next three tasks

1. Plan 3.2–3.4: inactive-tap gating, Hilbert line-buffer banking + flush, MLAB delays.
2. Plan 3.5: mandatory Quartus `16× sqrt_pipe` skeleton fit (≤ 15,880 ALM, ≤ 60,376 FF,
   WNS ≥ 0, WHS ≥ 0) before any lane RTL.
3. Phase 1 lane RTL from the expanded `das_lane` 128-channel vectors.

## Open questions

- 1/64-sample lattice is the parity limit (~6 dB per fraction bit); 1/128 is deferred.
- Tracking on Core 1 or fabric; is 64 KB OCRAM enough for FreeRTOS + it? `F2S` 64- vs
  128-bit (D16.8) still needs an ADR.

# Project state

> Injected into every session via `instructions`. Keep under ~40 lines. Details
> belong in ADRs and `docs/architecture/`, not here.

**Updated:** 2026-11-20

## Verified working

- Quartus 25.1std, `5CSEMA4U23C6`; A4 budget 40K LE / 15,880 ALM / 60,376 FF / 270 M10K /
  84 DSP. Full skeleton `quartus/nano_soc_us` fits: 9,280 ALM, 18,761 FF, 165 M10K,
  17,920 MLAB bits, 77/84 DSP; `clk_100` WNS +0.990, WHS +0.188, TNS/THS 0, Fmax
  110.99 MHz (critical 9.01 ns: u_1 -> u·inv_z -> aperture compare -> dly_misc).
  `blink_top` still proves the PLL/pins (16 ALM, WNS +7.623, WHS +0.396).
- `feat/sw-sync-and-cross` + `feat/rtl-sqrt-pipe` merged; UAPI 4 MiB, selectors
  `0x400000`/`0x800000`; `uapi_abi_test` passes with no `kSamples` rewrite.
- Step 2: Q2.21 `ANGLE_COS_SIN` + `LOG_REF_PEAK`/`FRAME_PEAK_ENV` (0x020000), circular
  ring + watermark, 19-bit Q15.3 `rf_i`, `inv_z` S=22, `row_apod`, 36→18 envelope.
- Option 1: `Δ·frac` ALM shift-add (bit-exact; old `>>2` wrong on 16,057/16,384),
  `log2_lut` scaler split (+2 clocks), lane offsets 19/20/21, `acc_valid` aligned;
  array 80→64 multipliers, 84→77 DSP.
- GHDL 5.0.1 + cocotb 2.1: `sim/smoke` 3/3, `sim/sqrt_pipe` 6/6; `uv run pytest` 106
  pass in the main checkout (worktrees lack `data/tue_carotid/`); `make -C sw/hps/app
  check` PASS.
- Cross-builds: `sw/core1` `__image_end = 0xFFFF5788`; `sw/hps/app` ARM ELF32;
  `us_beamformer.ko` 239,068 B; `.dtbo` 1,127 B. `cpwc_neon_test.arm` under `qemu-arm`
  10/10, checksum 48df73abf7c806f0 = x86-64 scalar.
- Host parity (PICMUS 192×768): 47.12/47.55/47.48 dB for N_pw 1/3/5, Pearson
  0.9995–0.9997; carotid N_pw=5: 39.83 dB, 0.9991.

## Known gaps

- No permanent cocotb lane/log2/Hilbert tests (fit-gate proofs are throw-away VHDL in
  `build/tb/`). ARM binaries only under `qemu-arm`; the kernel driver never ran. No
  pixel sequencer: xp/z are CSR-static.

## Next three tasks

1. Land the permanent cocotb tests, encoding the 28-clock lane map and the `tx_steer`
   4-clock `xp` launch contract.
2. Phase-1 sequencer: launch `xp/z` 4 clocks before the `ch=0..7` group.
3. Phase 1 lane RTL from the expanded 128-channel vectors.

## Open questions

- 1/64-sample lattice is the parity limit (~6 dB/fraction bit); 1/128 deferred.
- Tracking on Core 1 or fabric; 64 KB OCRAM enough for FreeRTOS + it? `F2S` 64- vs
  128-bit (D16.8) needs an ADR.

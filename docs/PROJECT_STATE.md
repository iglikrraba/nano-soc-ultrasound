# Project state

> Injected into every session via `instructions`. Keep under ~40 lines. Details
> belong in ADRs and `docs/architecture/`, not here.

**Updated:** 2026-11-23

## Verified working

- Quartus 25.1std, `5CSEMA4U23C6`; budget 15,880 ALM / 60,376 FF / 270 M10K /
  84 DSP. Fit after merging the four feature branches (9 RTL fixes): **9,855 ALM
  (62 %), 19,417 FF (32 %), 165 M10K, 17,920 MLAB, 77/84 DSP**; `clk_100` WNS
  +1.095 / WHS +0.247 ns, Fmax 112.3 MHz. `.sof` + handoff regenerated.
- **CSR = ratified UAPI** (VERSION `0x00020000`; geometry 256/768/128/1792 at
  0x040/44/48/4C; SCRATCH 0x064; IRQ_STATUS 0x00C W1C; irq0→GIC 72, irq1→GIC
  73). Read mux decodes ARADDR, APOD_WR takes live WDATA, all writes WSTRB-gated;
  the 0x100+ debug block goes away in Milestone B.
- **SDR PLL 400 MHz**: `REF_CLK_FREQ` 25.0 → `MULT 31 / DIV 0`, `DENOM 0 /
  NUMER 31`; SPL carries `0x000000F8` at `0xba80` (build fails otherwise).
  MSEL `01010` = FPPx32 compressed only; `00000` = FPPx16 uncompressed (TRM 5-5).
- Boot stack: SPL 930,088 B, `zImage` 6,576,848 B, DTB 26,496 B, `.ko` 242,668 B,
  `core1.bin` 20,816 B (wall_tracker), RBF 1,905,624 B, `us_daemon` 1,552,288 B,
  `boot.scr` 4,805 B. Rootfs `debian-trixie-armhf.tar` 201,244,160 B with the
  .ko/.dtbo/core1 images and five static tools (incl. `us_daemon`); static eth0
  192.168.10.2/24, 4 MiB `rmem_max`.
- Baseline: `pytest` 106, smoke 3/3, sqrt_pipe 6/6, hilbert_log 15+1 opt-in skip,
  das_lane 9/9, axi3_bus 13/13, `app check`/`check-cross`, `core1/test` 566
  checks, `neon_baseline check`, `ghdl -i`/`-m` clean. Parity 47.12/47.55/47.48 dB.

## Known gaps

- No pixel sequencer: `FRAME_SEQ`/`FRAME_COUNT` advance on `F2S_2` completion,
  `ANGLE_SEQ` reads 0, `xp/z` are CSR-static.
- `axi3_dma_read`/`_write` are sim-only; `cpcw_top` still uses the engine stubs.
- `log2_lut` runs a 16-bit reference; LOG_REF_PEAK must widen to 18 bits/raw
  before the driver can write a raw frame peak.
- No hardware run yet; 400 MHz DDR3 unproven until `md.l 0xFFD040C0` = `0x000000F9`.
- `mmdebstrap --mode=unshare` needs `uidmap`; rootfs built in a container.
- `host/tests/test_probe.py::test_pacer_streams_two_scaled_five_angle_frames`
  is load-sensitive (200 µs slots); it flakes under heavy parallel builds.

## Next three tasks

1. Boot the board (`SW10` `01010`, A2 preloader, compressed RBF): UART, DDR3
   read-back, then `devmem 0xFF200000` = `0x00020000` before `insmod`.
2. Phase-1 sequencer: `xp/z` four clocks before the `ch=0..7` group, single-shot
   arm, frame/angle counters; delete the 0x100+ block.
3. Wire the DMA engines into `cpcw_top`, widen `log_ref` to 18 bits/raw, add
   `tb_cpcw_csr`.

## Open questions

- 1/64-sample lattice is the parity limit (~6 dB/fraction bit); 1/128 deferred.
- Tracking on Core 1 or fabric; 64 KB OCRAM enough? `F2S` 64- vs 128-bit needs an ADR.

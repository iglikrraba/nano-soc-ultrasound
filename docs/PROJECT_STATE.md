# Project state

> Injected into every session via `instructions`. Keep under ~40 lines. Details
> belong in ADRs and `docs/architecture/`, not here.

**Updated:** 2026-11-23

## Verified working

- Quartus 25.1std, `5CSEMA4U23C6`; A4 budget 40K LE / 15,880 ALM / 60,376 FF /
  270 M10K / 84 DSP. Fit: **9,792 ALM (62 %), 19,374 FF (32 %), 165 M10K,
  17,920 MLAB, 77/84 DSP**; `clk_100` WNS +0.625 / WHS +0.172 ns, Fmax
  106.67 MHz. `.sof` and `hps_isw_handoff/` regenerated.
- **SDR PLL is 400 MHz.** `altera_hps`'s `REF_CLK_FREQ` defaulted to 125 MHz
  against the board's 25 MHz `HPS_CLK1`; the tcl now says 25.0, the EMIF solver
  emits `MULT 31 / DIV 0`, `pll_config.h` is `DENOM 0 / NUMER 31` and
  `u-boot-spl.bin` carries `0x000000F8` at `0xba80` (the build fails otherwise).
  MSEL `01010` = FPPx32 **compressed only**; `00000` = FPPx16 **uncompressed
  only** (TRM 5-5 T5-1).
- **CSR matches the ratified UAPI:** VERSION `0x00020000`, geometry
  256/768/128/1792 at 0x040/44/48/4C, SCRATCH 0x064, IRQ_STATUS 0x00C W1C;
  `irq0`→GIC 72, `irq1`→GIC 73. xp/z/apod/geom/f2s sit in a provisional 0x100+
  block that Milestone B removes.
- Boot stack: SPL 930,088 B, `zImage` 6,576,848 B, DTB 26,496 B, `.ko`
  242,668 B, RBF 1,880,440 B, `boot.scr` 4,805 B. Rootfs
  `debian-trixie-armhf.tar` 199,687,680 B: ssh/kmod/iproute2/ethtool/net-tools/
  procps/ifupdown/udev, static eth0 192.168.10.2/24, 4 MiB `rmem_max`, the
  .ko/.dtbo/core1 images and four static bring-up tools.
- Baseline: `pytest` 106 pass, smoke 3/3, sqrt_pipe 6/6, `app check` PASS,
  `core1/test` PASS, `ghdl -i`/`-m` clean. Host parity 47.12/47.55/47.48 dB.

## Known gaps

- No pixel sequencer: `FRAME_SEQ`/`FRAME_COUNT` advance on `F2S_2` completion,
  `ANGLE_SEQ` reads 0, `xp/z` are CSR-static. `us_daemon` is not written.
- No hardware run yet; 400 MHz DDR3 unproven until `md.l 0xFFD040C0` reads
  `0x000000F9`.
- No permanent cocotb lane/log2/Hilbert/CSR tests.
- `mmdebstrap --mode=unshare` needs `uidmap` here; rootfs built in a container.

## Next three tasks

1. Boot the board (`SW10` `01010`, A2 preloader, compressed RBF): UART, DDR3
   read-back, then `devmem 0xFF200000` = `0x00020000` before `insmod`.
2. Phase-1 sequencer: `xp/z` four clocks before the `ch=0..7` group, the
   single-shot arm, frame/angle counters; delete the 0x100+ block.
3. Permanent cocotb `tb_cpcw_csr`, `tb_das_lane`, `tb_log2_lut`, `tb_hilbert_fir`.

## Open questions

- 1/64-sample lattice is the parity limit (~6 dB/fraction bit); 1/128 deferred.
- Tracking on Core 1 or fabric; 64 KB OCRAM enough? `F2S` 64- vs 128-bit needs an ADR.

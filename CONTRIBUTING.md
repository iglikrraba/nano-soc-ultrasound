# Contributing and development guide

This document collects the build environment, the locked architecture and RTL
invariants, the hardware safety rules, and the conventions used across the
repository. The ADRs in `docs/adr/` remain the decision record; `docs/architecture/`
carries the numeric reference; `docs/BENCH_LOG.md` records measurements.

## Toolchain

| Tool | Version / location |
| --- | --- |
| Quartus Prime Lite | 25.1std. `quartus_sh` comes from the installation's `bin/` directory; `boot/build_boot_stack.sh` reads `QUARTUS_BIN` if set (default `/media/igli/externaldrive/quarts_lite_edition/quartus/bin`) |
| GHDL | 5.0.1, mcode backend with VPI, `/usr/bin/ghdl` |
| cocotb + Python | cocotb 2.1 on Python 3.13 in the repo `uv` environment; always run through `uv run` |
| ARM toolchains | Debian `gcc-arm-linux-gnueabihf` (kernel, U-Boot, driver, HPS apps) and `gcc-arm-none-eabi` (Core 1); `device-tree-compiler`, `u-boot-tools` |
| Datasheet corpus | `docs/datasheets/` — greppable Markdown extracted from the vendor PDFs (see `docs/datasheets/README.md`) |

The paths used by the boot and build scripts default to the local bench layout
and are all environment-overridable:

| Variable | Used by | Default |
| --- | --- | --- |
| `SOCK_BUILD` | `boot/build_boot_stack.sh`, `boot/mk_rootfs.sh` | `/media/igli/externaldrive/soc-build` |
| `SOC_SOURCES` | `boot/build_boot_stack.sh` | `/media/igli/externaldrive/soc-sources` |
| `QUARTUS_BIN` | `boot/build_boot_stack.sh` | `/media/igli/externaldrive/quarts_lite_edition/quartus/bin` |
| `FREERTOS_KERNEL` | `sw/core1/Makefile` | `/media/igli/externaldrive/soc-sources/FreeRTOS-Kernel` |
| `KDIR` | `sw/hps/driver/Makefile` | `/media/igli/externaldrive/soc-sources/linux-socfpga` |
| `ROOTFS_DIR`, `ARTIFACTS`, `STAGE` | `boot/mk_rootfs.sh` | under `$SOCK_BUILD` |

SoC EDS is discontinued and is not used. The Cyclone V HPS handoff is:

1. Platform Designer produces `quartus/hps_isw_handoff/` (pin mux, IOCSR, DDR settings).
2. U-Boot's `cv_bsp_generator.py` turns that handoff into the preloader BSP.
3. The preloader, U-Boot, kernel, driver and apps are built with the Debian cross toolchains above.

There is no `bsp-editor` step; do not add one to scripts or documents.

## Build and test commands

```sh
# Analysis and elaboration. Dependency order comes from ghdl -m, not from a
# sorted file list: an alphabetical ghdl -a breaks when a package sorts late.
mkdir -p build/ghdl
ghdl -i --std=08 --workdir=build/ghdl -frelaxed $(find rtl -name '*.vhd')
ghdl -m --std=08 --workdir=build/ghdl -frelaxed tb_<name>

# Per-testbench cocotb regression (source order comes from each Makefile).
uv run make -C sim/smoke
uv run make -C sim/cpcw_top          # scaled rows, ~30 min
CPCW_TOP_SLOW=1 uv run make -C sim/cpcw_top   # full 256 x 768 frame, ~13 h

# Everything that runs offline: host pytest, C sender, sign-off self-test,
# Core 1 tests + image, driver/app checks and cross-builds, generators, fast sims.
scripts/check_offline.sh

# Core 1 FreeRTOS image (requires arm-none-eabi-gcc and FreeRTOS-Kernel)
make -C sw/core1 FREERTOS_KERNEL=/path/to/FreeRTOS-Kernel

# HPS user-space apps (host native + ARM cross checks)
make -C sw/hps/app check
make -C sw/hps/app check-cross

# Driver kbuild (target kernel headers required)
make -C sw/hps/driver KDIR=/path/to/linux-socfpga ARCH=arm \
     CROSS_COMPILE=arm-linux-gnueabihf-

# Quartus
quartus_sh --flow compile quartus/nano_soc_us
```

Quartus reports are written to `quartus/output_files/` (`nano_soc_us.map.rpt`,
`nano_soc_us.fit.summary`, `nano_soc_us.sta.summary`, `nano_soc_us.asm.rpt`); the
directory is gitignored.

## Repository layout

```
rtl/            synthesised VHDL only (packages in rtl/pkg/)
tb/             testbench entities
sim/            per-testbench Makefile + cocotb modules (sim/smoke is the harness self-test)
quartus/        .qpf/.qsf/.sdc and output_files/ (gitignored)
host/           Python reference models, probe emulator, live tools, GUI
sw/hps/         Core 0 Linux user-space + driver code
sw/core1/       Core 1 FreeRTOS application, linker script, MMU table
boot/           SD-card boot stack build scripts and runbook
docs/           architecture, ADRs, board notes, datasheet corpus, bench records
scripts/        offline gate and image generators
```

## Locked architecture invariants

Interfaces are frozen. Changing any of these is an ADR first (see ADR-0002).
Numbering is referenced from code comments. Older comments in the frozen RTL
and simulation sources still refer to the former root instruction file; this
section keeps the same numbering so those references remain unambiguous.

1. **Fabric clock 100 MHz**, one domain for the datapath. No gated clocks, no second
   datapath clock without an ADR.
2. **F2S means FPGA-to-SDRAM, not FPGA-to-HPS.** Three 64-bit AXI3 masters:
   `F2S_0` RF read, `F2S_1` CPWC int32 read, `F2S_2` pixel write. The HPS bridges are
   AXI3: max 16-beat bursts, no QoS, no AXI4 features.
3. **`BVALID` barrier between compounded angles.** The next angle's accumulator access
   is not issued until the final `BRESP` of the previous write returns. `BVALID`, not
   `WLAST`, is the completion point. `F2S_2` carries two streams (int32 `ACC_POOL`
   writes, then uint8 `PIXEL_POOL` writes); a stream switch happens only at a drained
   boundary, and `FRAME_DONE` asserts only after the final pixel `BVALID` (ADR-0003 §5).
4. **RF DAS is 16 parallel lanes, one channel contribution per lane per clock**
   (8 channels per lane). All 16 lanes collaborate on one shared pixel `(x_p, z)` over
   8 clocks, summing through a 16-to-1 tree, so the array emits **1 beamformed pixel
   every 8 clocks**: `16 lanes × 100 MHz / 128 channels = 12.5 Mpix/s → 15.73 ms/angle`.
   Each lane costs **4 DSP multipliers** (`dx²`, `|dx|·2F#`, `·1/z`, `rf_i·row_apod`);
   `frac·Δ` is a 6-term ALM shift-add and costs **0 DSP**. Measured Cyclone V packing
   is **one multiplier per block** for these shapes (broadcast `inv_z`/`two_fnum`
   operands; narrow `17×17`, `16×14`, `19×17` forms), so the array is **64 lane DSPs
   + 2 row constants = 66**. The two shared `18×25` steering multiplies (2), the
   15-tap Hilbert (8), the envelope (1) and the two `cpcw_sequencer` multiplies
   (`Mult0`/`Mult1`, 2) are the rest: **79 of 84 DSP blocks**. The fit report, not
   block arithmetic, is the sign-off number; the per-entity proof is in
   `docs/architecture/cpcw-datapath.md`. `log2_lut` uses 0 DSP. The deployed A1–A5
   fit (Quartus 25.1std, `5CSEMA4U23C6`): **12,019 ALMs (76 %), 22,056 FFs (37 %),
   177/270 M10Ks (66 %), 79/84 DSP**, `clk_100` (PLL divclk) **WNS +0.356 ns
   (85 °C) / +0.636 ns (0 °C), WHS +0.276 ns (85 °C) / +0.242 ns (0 °C), Fmax
   103.69 MHz** (106.79 MHz at 0 °C). Each lane has a **17-stage pipelined `sqrt`**
   with `LATENCY = ROOT_BITS + 1 = 18` clocks (`LAG = 17`), one result per clock, no
   stalls. `tx_steer` is 4 clocks deep, so the pixel sequencer must launch `xp/z`
   **4 clocks before** the `ch=0..7` group.
5. **RF ring is 128 M10K, int16, Odd/Even interleaved**: `512` samples × `128` channels
   (8 channels per lane), no truncation and no duplication. Even-indexed samples sit in
   the Even blocks, odd in the Odd, so an interpolation pair is always in two different
   banks and the write port never contends with the DAS read port.
6. **Post-DAS: 15-tap Hilbert** (Q1.15 coefficients) then envelope and a **`log2` LUT**,
   8-bit at 0.235 dB/LSB (CSR: 0.47 dB/LSB debug mode). The Hilbert runs **on the final
   angle only**, through a 16-row × 256-column × 32-bit M10K line buffer. No floating
   point anywhere in the fabric. Accumulators are int32: per-angle **Q26.6**,
   compounded **Q28.4**.
7. **Compounding depth is `N_pw ∈ {1, 3, 5}`**, a CSR field. 63.6 / 21.2 / 12.7 FPS
   (15.73 ms/angle) is the **raw DAS compute floor**; the 768 KiB accumulator does
   not fit the 337.5 KiB M10K budget, so compounding is DDR3-bound. The deployed
   overlapped accumulator/DAS schedule measures **57.5 / 19.34 / 11.19 FPS
   (17.4 / 51.7 / 89.4 ms)** free-running; sign-off and pacing tools use the locked
   18.0 / 18.0 / 19.0 ms slot (55.56 / 18.52 / 10.53 FPS), never the compute floor.
8. **Interrupts:** `f2h_irq0[0]` → GIC 72 → CPU1, `f2h_irq0[1]` → GIC 73 → CPU0.
   The source is a **W1C** status register and the GIC line is **level-sensitive**, so
   software clears the source to drop the line. Never configure these as edge-triggered.
9. **Core 1 boot:** U-Boot places a `WFE` loop at `0xFFFF0000` (OCRAM base) and releases
   CPU1 there. Linux is **not** used to set `cpu1startaddr`. **Core 1 never writes
   `ICDDCR`** — CPU0 owns GIC configuration. Core 1's 16 KB L1 translation table lives in
   **Non-Cacheable DDR3**.
10. **Host ingest:** MTU 1500 UDP with `recvmmsg()` over a preallocated `mmsghdr` batch.
    No jumbo frames assumed.

## RTL invariants

1. VHDL-2008. No inferred latches: a combinational process assigns every output on every path.
2. One clock per module. Any crossing uses a 2-FF synchroniser (single bit) or an async FIFO
   (buses). Every crossing gets an explicit SDC constraint; unconstrained crossings fail review.
3. Resets are synchronous, active-low, named `rst_n`.
4. `ieee.numeric_std` only. No `std_logic_arith`, no `std_logic_unsigned`.
5. No combinational feedback, no gated clocks, no `wait for` outside testbenches.
6. An entity is not complete until its cocotb testbench under `sim/<name>/` has a
   directed and a randomised test that pass.
7. AXI3 masters: 64-bit data, bursts must not cross a 4 KB boundary, `WSTRB` honoured,
   no `BVALID` before the last `WLAST`, never rely on write ordering without the barrier.
8. Core 1 has 64 KB of OCRAM *including* stack. Any change to the map updates
   `docs/architecture/memory-map.md` and the linker script in the same commit.
9. Every fixed-point signal carries its `Q` format in the port comment and matches
   `docs/architecture/cpcw-datapath.md`. One sign-bit convention: `Qm.n` is signed
   (`1 + m + n` bits, two's complement) and `UQm.n` is unsigned. Rounding is
   **two's-complement arithmetic** `shift_right(signed_val + 2**(s-1), s)`: ties go
   toward `+∞`, never away from zero and never to even. `interp_q4` carries the same
   deterministic bias as its `+2` adder (`+0.125 LSB` of the Q15.0 input).

## Engineering practices

- An interface change (AXI width, memory map, clock plan, OCRAM layout, Q format,
  CSR offset, UAPI struct, wire protocol) needs an ADR in `docs/adr/` before the code
  lands, and the affected `docs/architecture/` page in the same change.
- Cite a datasheet page for every register, base address, or HPS peripheral claim
  (`docs/datasheets/<document>/<chapter>.md`, printed page numbers). If the corpus does
  not contain it, say so rather than guessing.
- Report timing as numbers: WNS/TNS/WHS/THS in ns and Fmax in MHz. Extract the failing
  paths or utilisation row rather than pasting whole reports.
- Check every resource claim against the A4 budget before proposing it: 40K LE /
  15,880 ALM / 270 M10K (337.5 KiB) / 84 DSP blocks. "It fits" needs a number.
- Fix defects regression-first: add the failing test that reproduces the stated defect,
  then the fix, then re-run the offline gate.
- Keep the host Python environment in `uv`; do not add dependencies or tools without a
  clear need.

## Hardware safety

- Never run `quartus_pgm`, `jtagconfig --reset`, or anything that writes flash/EPCQ
  without an explicit go-ahead from the operator in the same request. State the cable,
  the image, and what you expect.
- The DE0-Nano-SoC board (192.168.10.2, serial console) is a single shared resource:
  one operator at a time. Do not flash, reset or write block devices from scripts;
  the `boot/README.md` card steps are manual operator actions.
- Do not write the SD card's FAT boot partition or raw device from automation.

## Conventions

- RTL entities: `snake_case`, role suffix where useful (`_axis`, `_fifo`, `_pkg`). One
  entity per file, filename equals entity name.
- Constants `SCREAMING_SNAKE`; generics `c_`-prefixed; ports `snake_case`.
- Testbenches: `tb_<entity>` in `sim/<name>/`, cocotb module `test_<entity>.py`.
- Commits: `<area>: <imperative summary>`, area in
  `rtl`, `tb`, `sim`, `quartus`, `sw/hps`, `sw/core1`, `host`, `boot`, `docs`, `scripts`.

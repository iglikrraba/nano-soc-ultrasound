# nano-soc-ultrasound

Real-time medical ultrasound plane-wave compounding (CPWC) on an Intel Cyclone V SE SoC.

- Board: Terasic DE0-Nano-SoC (ordering code `5CSEMA4U23C6N`)
- Device: `5CSEMA4U23C6` — Cyclone V SE A4, dual Cortex-A9
- Capacity: **40K LE / 15,880 ALM / 270 M10K (337.5 KiB) / 84 DSP blocks (168 × 18×18)**.
  This is the A4, not the 110K-LE A6 used on DE10-Nano. Budget against these numbers only.
- Core 0: Embedded Linux (HPS) · Core 1: FreeRTOS in 64 KB OCRAM at `0xFFFF0000` (AMP)
- RTL: VHDL-2008 · Sim: GHDL 5.0.1 + cocotb 2.1 · Build: Quartus Prime Lite 25.1std
- Fabric data path: **3 × 64-bit AXI3 F2S (FPGA-to-SDRAM)** masters

`docs/PROJECT_STATE.md` is part of the instructions: it is the current truth for what
builds, what is verified, and what is next. Keep it under ~40 lines.

## Toolchain — absolute paths, do not guess

| Tool | Location / note |
| --- | --- |
| Quartus | `/media/igli/externaldrive/quarts_lite_edition/quartus/bin/` |
| GHDL | `/usr/bin/ghdl` (5.0.1, mcode backend, VPI enabled) |
| cocotb + host models | repo `uv` environment (`.venv`), driven by `uv run` |
| Python | `uv run …` only — system Python is PEP 668 managed, never `pip install` |
| Datasheet corpus | `docs/datasheets/` — greppable markdown, cite printed page numbers |

**SoC EDS is discontinued and not used.** The Cyclone V HPS handoff is:

1. Platform Designer produces `hps_isw_handoff/` (pin mux, IOCSR, DDR settings).
2. U-Boot's `cv_bsp_generator.py` turns that handoff into the preloader BSP.
3. Build with Debian cross toolchains: `gcc-arm-linux-gnueabihf` (preloader/U-Boot),
   `gcc-arm-none-eabi` (FreeRTOS Core 1), plus `device-tree-compiler` and `u-boot-tools`.

There is no `bsp-editor` step. Do not add one to any script or document.

## Commands

```sh
# Analysis + elaboration. Dependency order comes from ghdl -m, never from a
# sorted file list: an alphabetical ghdl -a breaks as soon as a package sorts late.
mkdir -p build/ghdl
ghdl -i --std=08 --workdir=build/ghdl -frelaxed $(find rtl -name '*.vhd')
ghdl -m --std=08 --workdir=build/ghdl -frelaxed tb_<name>

# Regression: cocotb drives GHDL, source order comes from the Makefile.
uv run make -C sim/<testbench>

# Quartus
quartus_sh --flow compile quartus/<revision>
```

Quartus reports live in `quartus/output_files/`: `<rev>.map.rpt`, `<rev>.fit.summary`,
`<rev>.sta.summary`, `<rev>.asm.rpt`.

## Layout

```
rtl/            synthesised VHDL only (packages in rtl/pkg/)
tb/             testbench entities
sim/            per-testbench Makefile + cocotb modules (sim/smoke is the harness self-test)
quartus/        .qpf/.qsf/.sdc and output_files/ (gitignored)
host/           Python reference models, probe emulator, live tools, GUI
sw/hps/         Core 0 Linux user-space + driver code
sw/core1/       Core 1 FreeRTOS application, linker script, MMU table
docs/           architecture, ADRs, board notes, datasheet corpus, journal
```

## Locked architecture invariants

Interfaces are frozen. Changing any of these is an ADR first (see ADR-0002).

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
   (`Mult0`/`Mult1`, 2) are the rest. Exact fit proof
   (`quartus/output_files/nano_soc_us.fit.rpt:8232-8332`): `64` lane
   (`das_lane[0..15]` × `Mult0..Mult3`) + `2` row (`das_array|Mult0~8`,
   `Mult1~mac`) + `2` steer (`tx_steer|Mult0~8` ×2) + `8` Hilbert
   (`hilbert_fir` ×8) + `1` envelope + `2` `cpcw_sequencer|Mult0~mac`/
   `Mult1~8` = **79 of 84 DSP blocks** (the fit report, not the block
   arithmetic, is the sign-off number). `log2_lut` is 0 DSP. Full A1–A5 fit
   (Quartus 25.1std, `5CSEMA4U23C6`): **12,019 ALMs (76 %), 22,056 FFs (37 %),
   177/270 M10Ks, 79/84 DSP**, `clk_100` (PLL divclk) **WNS +0.356 ns (85 °C) /
   +0.636 ns (0 °C), WHS +0.276 ns (85 °C) / +0.242 ns (0 °C), Fmax
   103.69 MHz** (106.79 MHz at 0 °C). The pre-A1–A5 Path A build measured
   11,897 ALMs / WNS +0.344 ns / Fmax 103.56 MHz. Each
   lane has a **17-stage pipelined `sqrt`** with `LATENCY = ROOT_BITS + 1 = 18`
   clocks (`LAG = 17`), one result per clock, no stalls. `tx_steer` is 4 clocks
   deep, so the Phase-1 pixel sequencer must launch `xp/z` **4 clocks before**
   the `ch=0..7` group.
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
   not fit the 337.5 KiB M10K budget, so compounding is DDR3-bound. Path A
   overlaps that round trip and the deployed bitstream measures
   **57.5 / 19.34 / 11.19 FPS (17.4 / 51.7 / 89.4 ms)**; sign-off and pacing
   tools use the locked 18.0 / 18.0 / 19.0 ms slot, never the compute floor.
8. **Interrupts:** `f2h_irq0[0]` → GIC 72 → CPU1, `f2h_irq0[1]` → GIC 73 → CPU0.
   The source is a **W1C** status register and the GIC line is **level-sensitive**, so
   software clears the source to drop the line. Never configure these as edge-triggered.
9. **Core 1 boot:** U-Boot places a `WFE` loop at `0xFFFF0000` (OCRAM base) and releases
   CPU1 there. Linux is **not** used to set `cpu1startaddr`. **Core 1 never writes
   `ICDDCR`** — CPU0 owns GIC configuration. Core 1's 16 KB L1 translation table lives in
   **Non-Cacheable DDR3**.
10. **Host ingest:** MTU 1500 UDP with `recvmmsg()` over a preallocated `mmsghdr` batch.
    No jumbo frames assumed.

## RTL invariants — non-negotiable

1. VHDL-2008. No inferred latches: a combinational process assigns every output on every path.
2. One clock per module. Any crossing uses a 2-FF synchroniser (single bit) or an async FIFO
   (buses). Every crossing gets an explicit SDC constraint; unconstrained crossings fail review.
3. Resets are synchronous, active-low, named `rst_n`.
4. `ieee.numeric_std` only. No `std_logic_arith`, no `std_logic_unsigned`.
5. No combinational feedback, no gated clocks, no `wait for` outside testbenches.
6. An entity is not "done" until `tb_<entity>` has one directed and one randomised test that pass.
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

## Working rules

- **Never run `quartus_pgm`, `jtagconfig --reset`, or anything that writes flash/EPCQ without an
  explicit go-ahead from me in the same turn.** State the cable, the image, and what you expect.
- Report timing as numbers — WNS/TNS/WHS/THS in ns — never "timing looks good".
- Never paste a whole report. Extract the failing paths, the fitter errors, or the utilisation row.
- Cite a TRM page for every register, base address, or HPS peripheral claim. If the corpus does not
  contain it, say so instead of guessing.
- Any change to an interface (AXI width, memory map, clock plan, OCRAM layout, Q format) needs an
  ADR in `docs/adr/` before the code lands.
- End every session by updating `docs/PROJECT_STATE.md` and writing `docs/journal/YYYY-MM-DD.md`.
- Do not add dependencies, MCP servers, plugins, agents or skills without asking. A small tool
  surface is a feature.
- Prove the bug before fixing it: a failing test that fails for the stated reason comes first.
- Check a resource claim against the A4 budget before proposing it. "It fits" needs a number.

## Conventions

- Entities: `snake_case`, role suffix where useful (`_axis`, `_fifo`, `_pkg`). One entity per file,
  filename equals entity name.
- Constants `SCREAMING_SNAKE`; generics `c_`-prefixed; ports `snake_case`.
- Testbenches: `tb_<entity>` in `tb/`, cocotb module `test_<entity>.py`, artifacts under `sim/`.
- Commits: `<area>: <imperative summary>`, area ∈ rtl, tb, sim, quartus, sw/hps, sw/core1, host, docs, infra.

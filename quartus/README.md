# quartus/ — project, HPS subsystem, and the pre-RTL fit gate

One revision, `nano_soc_us`, for the DE0-Nano-SoC fabric. The device is the
Cyclone V SE **A4** (40K LE / 15,880 ALM / 60,376 FF / 270 M10K / 84 DSP), not
the DE10-Nano A6; every budget in this repository is against the A4.

```sh
# 1. regenerate the Platform Designer HPS subsystem (only after editing the
#    generator or its parameters)
quartus/sopc_builder/bin/qsys-script --script=quartus/qsys/make_hps_subsys.tcl
quartus/sopc_builder/bin/qsys-generate quartus/qsys/hps_subsys.qsys \
    --synthesis=VHDL --output-directory=quartus/output_files/hps_subsys

# 2. compile
quartus_sh --flow compile quartus/nano_soc_us
```

Step 2 also produces the preloader handoff in
`quartus/hps_isw_handoff/hps_subsys_hps_0/` (HPS clock manager, EMIF sequencer,
pin mux and I/O configuration) and the `.sopcinfo` next to the `.qsys`.

## What is in here

| File | Purpose |
| --- | --- |
| `nano_soc_us.qpf` | project (one revision) |
| `nano_soc_us.qsf` | device, sources, pins, I/O standards |
| `nano_soc_us.sdc` | 50 MHz input clock, `derive_pll_clocks`, uncertainty, LED/KEY cuts |
| `qsys/make_hps_subsys.tcl` | **source of truth** for the HPS subsystem (one parameter per line, with citations) |
| `qsys/hps_subsys.qsys` | generated Platform Designer system (committed so the build needs no Qsys run) |
| `hps_ddr3_pins.tcl` | HPS DDR3 I/O standards + calibrated termination, re-emitted untagged |
| `top/blink_top.vhd` | retired bring-up design; kept as the PLL/pin proof, no longer in the project |

`rtl/top/cpcw_top.vhd` is the top level: the 16-lane datapath skeleton, the
LWH2F CSR block, the three AXI3 F2S masters and the Qsys subsystem.

## HPS subsystem (`qsys/hps_subsys.qsys`)

| Block | Configuration | Source |
| --- | --- | --- |
| PLL | `altera_pll`, 50 → 100 MHz, integer-N, c0 only, `locked` exported | ADR-0002 invariant 1 |
| F2S | **3 × 64-bit AXI-3**, all clocked directly by `clk_100` | TRM 11 p.12-30 (AXI3), ADR-0002 invariant 2 |
| LWH2F | enabled, 20-bit address, `clk_100` | TRM 2 p.2-18 |
| Interrupts | `f2h_irq0` (GIC 40…71) and `f2h_irq1` (GIC 72…103) exported | `altera_hps_hw.tcl` |
| DDR3 | 2 × ISSI IS43TR16256A, 32-bit, 4 Gb/x16, 15/10/3, 400 MHz, CL 6 | board p.36, schematic sheet 04 |
| Peripherals | EMAC1 RGMII, UART0 (no flow control), SDMMC 4-bit, all on HPS I/O Set 0 | board p.33–38 |

No width adapter and no clock-crossing adapter is instantiated: every bridge
port is on `clk_100`, so the generated system is the hard macro plus its pins.

Four things this build taught, all recorded in the generator:

* `F2SDRAM_Type`/`F2SDRAM_Width` are **lists** — the list length *is* the port
  count. One entry gives one `f2h_sdram0_data`; three give three.
* A clock, reset, AXI or interrupt interface that is not exported is silently
  dropped from the generated entity. Only unconnected *conduits* auto-export.
  The first "successful" generation produced a system with no F2S ports at all
  until the exports were added after the connections.
* HPS-muxed peripherals still need top-level pins: the fitter rejects the
  design with `13176` if an HPS atom port does not reach a top-level port. The
  DE0-Nano-SoC names (`HPS_DDR3_*`, `HPS_ENET_*`, `HPS_SD_*`, `HPS_UART_*`) are
  used so the fitter places them on the dedicated bank-6/7 pins.
* `altera_pll` places the 100 MHz clock output at
  `…|PLL_OUTPUT_COUNTER|divclk`, which is what `nano_soc_us.sdc` matches; the
  SDC verifies the period instead of trusting the name.

## Pre-RTL fit gate — result (2026-11-20, Quartus 25.1std Lite)

`quartus_sh --flow compile quartus/nano_soc_us`: **fitter successful, all
`clk_100` requirements met.** The two remaining critical warnings are the
inherent ones: `169085/174073` (no `.qsf` pin map for dedicated HPS pins).

| Resource | compile #15 | now | Budget | % |
| --- | --- | --- | --- | --- |
| ALMs | 10,728 | **8,790** | 15,880 | 55 % |
| Registers (FF) | 25,528 | **18,840** | 60,376 | 31 % |
| M10K blocks | 162 | 162 | 270 | 60 % |
| Block memory bits | 1,236,992 | 1,236,992 | 2,764,800 | 45 % |
| MLAB memory bits | **0** | **17,920** | — | — |
| DSP blocks | 84 | **84** | 84 | 100 % |
| Pins | 104 | 104 | 314 | 33 % |
| PLLs | 1 | 1 | 5 | 20 % |

Memory by instance (unchanged): `rf_ring` 1,048,576 bit (128 M10K, exactly the
Odd/Even ring), `row_geom_table` 81,920 bit (8 M10K: the array is 1024 deep, not
768×80 → 6), `hilbert_linebuf` 73,728 bit (9 M10K — the fitter pruned the 7
banks whose taps the FIR never reads), `row_apod_lut` 32,768 bit (16 × 1 M10K).
The 17,920 MLAB bits are 28 of the 32 delay-line blocks: 16 lanes × two 32-word
blocks, minus 4 that the fitter packed with neighbouring MLABs.

### Timing (slow 1100 mV 85 °C model)

| Clock | WNS | TNS | WHS | THS | Fmax |
| --- | --- | --- | --- | --- | --- |
| `clk_100` (PLL divclk) | **+0.419 ns** | 0.000 ns | **+0.237 ns** | 0.000 ns | **104.37 MHz** |
| `afi_clk_write_clk` (HPS EMIF) | +1.730 ns | 0.000 | +0.143 ns | 0.000 | 717 MHz restricted |

**The datapath now closes at 100 MHz.** The `clk_100` critical path moved from
the lane geometry stage to the new `log2` scaler: `log2_lut|diff[3] →
code[2]`, i.e. `diff → ×2895 (three adders) → +2048 → >>12 → clamp`, 9.41 ns.
That is a 4 % margin, and it is the one path worth another pipeline register if
we ever want headroom rather than "met".

### What closed timing (Plan 3.4)

The 13.32 ns path was one combinational cloud:

```
ch_pitch -> x_e = x_first + ch*pitch -> dx = xp - x_e -> |dx|
         -> u = |dx| * 2F#   (DSP input)  -> u_1
```

`das_lane` now registers `dx` before the multiplier, so the clock contains
`x_e add + dx sub` on one side and `|dx| + multiply` on the other. Registering
it lengthens the radicand path by one clock, so the alignment delay moved from
`C_SQRT_LATENCY` (18) to `C_LANE_DELAY` (19) and the values that ride beside the
sqrt result keep their exact relative position.

The second half of the fix is the reset. `rst_n` on a data/product register that
the fitter wants in a DSP block forces a `~SCLR_LUT` in front of the block **and**
blocks PREG; only the `valid` pipelines carry a reset now. Measured effect on
the DSP details table: `Output Register = yes` on **58 of 84 blocks, was 6**.

### What recovered the MLABs (Plan 3.4)

The two 19-deep alignment chains became plain flip-flops because a synchronous
clear of every element is not something an MLAB can do (`Warning 11000`, and it
also rules out `altshift_taps`). They are now two **32-word MLAB RAMs per lane**
(`ramstyle = "MLAB"`, simple dual port) with only the 5-bit write pointer reset
and a read address of `wp - (c_delay_len - 1)`, which accounts for the MLAB's
synchronous read. That is 11,552 FFs → 32 MLABs, less the 38-FF read register
that stays in fabric. Choosing the RAM form over auto shift-register
replacement was deliberate: the pointer reset is explicit and the depth is a
constant (`C_LANE_DLY_DEPTH = 32`), so the delay cannot silently change with a
tool version.

### Why the DSP budget is 1.8× optimistic (measured)

`cpcw-datapath.md` budgets 2.5 blocks/lane on the assumption that two
multipliers share a block. An isolated 16-instance experiment per shape (same
device, same clock, registered inputs and outputs) measured what the fitter
actually packs:

| Shape | Instances | Blocks | Blocks/multiply |
| --- | --- | --- | --- |
| 18×18 unsigned, per-instance operand registers | 16 | 8 | **0.50** |
| 18×18 unsigned, **one shared** B register | 16 | 15 | 0.94 |
| 19×17 signed (rf_i·apod) | 16 | 15 | 0.94 |
| 17×17 signed squarer | 16 | 15 | 0.94 |
| 18×7 signed (Δ·frac) | 16 | 15 | 0.94 |
| 16×14 unsigned (|dx|·2F#) | 16 | 15 | 0.94 |

So two-per-block happens only for a full-width `18×18` **with an independent
registered operand on each half**; a broadcast operand (`inv_z`, `two_fnum` from
the CSR) or any narrower operand costs a whole block. The array's 80 multipliers
therefore take **73 blocks (4.6/lane)**, not 40, and the whole design needs
**more than 84** — proven by the fitter absorbing every block we free back into
the array, and by the compile that pushed two Hilbert taps into logic.

Hilbert pre-subtraction is still worth its four blocks: the antisymmetric pair
form `634(d14−d0) + 2103(d12−d2) + 5530(d10−d4) + 20445(d8−d6)` is bit-exact
against the 8-tap published table on the full 33-bit difference (verified over
301 vectors including full-scale int32) and took `hilbert_fir` from 12 blocks to
8. `log2_lut` went from 3 blocks to **0** by replacing 5790 = 2·15·193 with three
adders and the 13×6 interpolation product with a balanced six-term partial-product
tree (+1 clock of latency, `sim`-checked bit-exact over 59,994 samples).

### Bug found while proving the above

`cpcw_pkg.saturate()` computed `hi := not ones`, which for a **signed** value is
all zeros — so every positive input clamped to 0 and only the negative rail
survived. Proved with a probe (`saturate(to_signed(7, 51), 32)` returned 0)
before the fix; it is why `q_out`, `rf_i`, `tx` and `env_pre` were silent in
simulation. `hi` is now `'0' & ones(w-2 downto 0)`. No width or Q format
changed.

`log2_lut`'s scale (5790 = 4.2553 × 4096/3.0103, no +255 offset) does **not**
match `host/ref_fixed.py` (`log_compress_u8` uses 6.0206 dB/octave, slope 410 in
Q16, and `code = 255 + delta`). It is carried over unchanged on purpose: fixing
it changes the pixel mapping, which is a separate review, not a fit-gate change.

### Verification for this result

`ghdl -a`/`-m` clean across `rtl/` (19 entities), `sim/smoke` 3/3,
`sim/sqrt_pipe` 6/6. The two structural changes were proved with throw-away
testbenches (not added to the repo, because `tb/` is outside this change):

* 4-pair `hilbert_fir` == the pre-change 8-tap entity == the 15-tap int64
  oracle, 31 vectors, full-scale int32 included;
* `das_lane` `rd_tap` lags `tx` by exactly `C_LANE_DELAY + 3`, i.e. the MLAB
  line delays 19 clocks as declared;
* `log2_lut` == the integer oracle over 59,994 magnitudes in both dB/LSB modes.

Owed to Plan 3: a permanent `tb_das_lane`, `tb_hilbert_fir` and `tb_log2_lut`.
One pre-existing alignment defect was also observed and deliberately *not*
changed here: `tx`/`ch` and `apod`/`inside` reach the delay line from different
pipeline depths (apod/inside one clock older than tx). It is invisible to this
fit gate and needs the lane testbench to pin it down.

## Not done here

Still no DSP headroom. `das_array` needs 73 of 84 blocks, and the design's total
demand exceeds the device, so the fit reports saturation. The measured options —
each one a change to the DSP table in `cpcw-datapath.md` — are (a) the 1/64
interpolation multiply in logic: **−16 blocks, +≈130 ALM** (measured for 16
18×7 shift-adds in isolation), (b) a per-lane registered copy of `inv_z` so the
`u·inv_z` half has independent operands: −8 blocks, +288 FF, +1 clock on the
apodisation path, (c) accept saturation. (a) is the cheap one and is
bit-exact.

No flash programming, no `quartus_pgm`, no JTAG. Programming the board is an
explicit, separate go-ahead (AGENTS.md).

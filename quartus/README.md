# quartus/ — project, HPS subsystem, and the pre-RTL fit gate

One revision, `nano_soc_us`, for the DE0-Nano-SoC fabric. The device is the
Cyclone V SE **A4** (40K LE / 15,880 ALM / 60,376 FF / 270 M10K / 84 DSP), not
the DE10-Nano A6; every budget in this repository is against the A4.

```sh
# 1. regenerate the Platform Designer HPS subsystem (only after editing the
#    generator or its parameters)
cd quartus/qsys
$QUARTUS_ROOTDIR/sopc_builder/bin/qsys-script --script=make_hps_subsys.tcl
$QUARTUS_ROOTDIR/sopc_builder/bin/qsys-generate hps_subsys.qsys \
    --synthesis=VHDL --output-directory=../output_files/hps_subsys
cd ../..

# 2. compile
quartus_sh --flow compile quartus/nano_soc_us
```

The build also produces the preloader handoff in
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

## Pre-RTL fit gate — four-multiplier lane result (2026-11-20, Quartus 25.1std Lite)

`quartus_sh --flow compile quartus/nano_soc_us`: **fitter successful, all
`clk_100` requirements met.** This is the final gate: the four-multiplier
lane revision is in, `D·frac` is an ALM shift-add, and the lane alignment defect is
fixed and proved. The two remaining critical warnings are the inherent ones:
`169085/174073` (no `.qsf` pin map for dedicated HPS pins).

| Resource | compile #15 | lane revision (#16) | Budget | % |
| --- | --- | --- | --- | --- |
| ALMs | 8,790 | **9,280** | 15,880 | 58 % |
| Registers (FF) | 18,840 | **18,761** | 60,376 | 31 % |
| M10K blocks | 162 | **165** | 270 | 61 % |
| Block memory bits | 1,236,992 | **1,237,283** | 2,764,800 | 45 % |
| MLAB memory bits | 17,920 | **17,920** | — | — |
| DSP blocks | 84 | **77** | 84 | 92 % |
| Pins | 104 | 104 | 314 | 33 % |
| PLLs | 1 | 1 | 5 | 20 % |

Memory by instance: `rf_ring` 128 M10K, `row_apod_lut` 16, `hilbert_linebuf` 9,
`row_geom_table` 9, and 3 for the `rst_sync` shift register the fitter chose to
place in M10K. The +3 M10K over #15 is that reset synchroniser and the row-table
split (9 vs 8), not a new datapath memory. The 17,920 MLAB bits are unchanged:
the three 32-word alignment lines pack into two MLABs of bits per lane (`tx`
18 bit, `misc+apod` 4+16 bit), 28 blocks' worth after placement.

### Timing (slow 1100 mV 85 °C model)

| Clock | WNS | TNS | WHS | THS | Fmax |
| --- | --- | --- | --- | --- | --- |
| `clk_100` (PLL divclk) | **+0.990 ns** | 0.000 ns | **+0.188 ns** | 0.000 ns | **110.99 MHz** |
| `afi_clk_write_clk` (HPS EMIF) | +1.730 ns | 0.000 | +0.143 ns | 0.000 | 717 MHz restricted |

**10 % setup margin at 100 MHz**; the 0 °C corner is +0.917 ns, still positive.
The critical path is no longer the `log2` scaler: it is
`das_lane|u_1 -> u·inv_z (18x18 DSP) -> ndx_0 < 128 compare -> inside_0 ->
dly_misc` write data, **9.01 ns**. That product feeds the aperture compare
combinationally, which is also why its DSP block reports `Output Register = no`.
Splitting the scaler (below) removed the old 9.41 ns path; the next-longest path
in the lane is what remains.

### What the lane revision changed

`D·frac` was the one multiplier the packing measurements said would never share
a block: 16 x 18x7 signed, one block each. It is now **six shifted partial
products and a three-level adder tree**, with no `*` operator on the path, so
the fitter cannot infer a DSP:

```
rf_i = (a << 3) + round((b - a) * frac, 3)
```

with `frac` the six-bit UQ0.6 sample fraction. That is bit-exact against
`round((b-a) * (frac << 9), 12)` over the full 16-bit x 6-bit input space
(16,384 vectors, 0 mismatches), and it removed **16 multipliers**: the array
went from 80 multipliers in 73 blocks to **64 multipliers in 64 blocks**, the
design from 84 to **77 DSP blocks** (the deployed fit adds the two
`cpcw_sequencer` multiplies for 79), and the two Hilbert taps the previous fit
pushed into logic are back in DSP blocks.

The same pass split `log2_lut`'s scaler from its round/clamp. The old
`diff -> *2895 -> +2048 -> >>12 -> clamp` path was 9.41 ns; it is now two
registers (scale, then round/clamp), latency 4 -> 6 clocks, still zero DSP.
`tb_log2` checks all 4,000 magnitudes bit-exactly in both 0.235 and 0.47 dB/LSB
modes, including the negative clamp and the 255 rail.

DSP demand by entity, measured from the fit:

| Entity | Multipliers | DSP blocks |
| --- | --- | --- |
| `das_lane` (x16) | 4 per lane: dx², abs(dx)·2F#, u·inv_z, rf_i·apod | **64** |
| `das_array` row constants | z², ch·pitch | 2 |
| `tx_steer` | z·cos, dx·sin (18x25) | 2 |
| `hilbert_fir` | 4 pre-subtracted pairs | 8 |
| `envelope` | I² + Q² | 1 |
| `cpcw_sequencer` | `Mult0~mac` + `Mult1~8` | 2 |
| **Total (deployed fit)** | | **79 of 84** |

Modes in the deployed fit: 71 x two-independent-18x18, 5 x
independent-18x18-plus-36, 1 x sum-of-two-18x18, 2 x independent-27x27
(`nano_soc_us.fit.rpt:8232-8332`). `Output Register = yes` on 35 of 77 blocks
in the lane-revision fit: the lane's `u·inv_z` and `|dx|·2F#` products are
combinational into the aperture compare and the radicand adder, so they cannot
use PREG without adding a cycle there. Timing improved anyway, because the
removed 18x7 block was the one on the longest input path.

### Lane alignment: the defect the fit gate exposed

The pre-Option-1 lane had one read offset for both delay lines and pushed
`apod_1` into the same word as `ch/inside`, even though `apod_1` is four
registers deeper (`dx_0 -> ndx_0 -> ndx_1 -> LUT read -> apod_1`). The
interpolator therefore paired one contribution's samples with the previous
contribution's apodisation weight, and `acc_valid` rose two clocks before
`acc_24`.

Fixed and proved:

* three separate read offsets, `C_RD_TX = c_delay_len-2`,
  `C_RD_MISC = c_delay_len-1`, `C_RD_APOD = c_delay_len`, because `tx` is
  consumed by the registered `s_20` adder while `ch` is consumed by the ring
  bank and `apod` two stages later;
* `frac` rides with the ring data (`frac_22`, `frac_23`), so the weight and the
  samples meet at `prod_i`;
* the aperture bit is applied at the `a_g` register, exactly where the ring data
  arrives;
* `acc_valid` starts at `sqrt_v` and adds two stages for `dx_0/radix_2`, so it
  rises with the first real `acc_24`, not two clocks early.

The lane's full cycle map is in `rtl/das/das_lane.vhd` (`n+1` dx_0, `n+20`
sqrt_y, `n+22` tap/frac, `n+24` a_g, `n+26` rf_i, `n+28` acc_24) and
`C_PIPE_LAT = 28` in `cpcw_pkg`. It is measured, not inferred.

### `tx_steer`: documented, not aligned in this branch

`tx_steer` is four clocks deep (two `signed_mul_pipe` registers, the sum, the
saturating output), so `tx(t)` is the transmit leg of the pixel whose `xp` was
presented at `t-4`. The lane's contract is that `xp_q6` and `tx_q6` describe the
same pixel in the same cycle. With `xp_q6` a CSR register (the current
skeleton) the skew is invisible; it becomes real with the pixel
sequencer, which must launch `xp/z` four clocks before the `ch=0..7` group (or
delay the group by the same four). Delaying `xp` alone in `das_array` is **not**
a fix: it moves the geometry relative to the channel group and the 8-cycle pixel
accumulator. The lane side of the contract is what `tb_das_lane` proves, with
coherent `xp/tx`.

### Closing timing and recovering the MLABs

The 13.32 ns path was one combinational cloud:

```
ch_pitch -> x_e = x_first + ch*pitch -> dx = xp - x_e -> |dx|
         -> u = |dx| * 2F#   (DSP input)  -> u_1
```

`das_lane` registers `dx` before the multiplier, so the clock contains
`x_e add + dx sub` on one side and `|dx| + multiply` on the other. That
lengthened the radicand path by one clock, so the alignment delay is
`C_LANE_DELAY = C_SQRT_LATENCY + 2 = 20`, not 18.

The second half of the fix is the reset. `rst_n` on a data/product register that
the fitter wants in a DSP block forces a `~SCLR_LUT` in front of the block and
blocks PREG; only the valid pipelines carry a reset now. At the time of that fit
that moved `Output Register = yes` from 6 to 58 of 84 blocks; after the lane revision the
count is 35 of 77 for the reason above, with a better slack, so the number
follows placement rather than being a target in itself.

The 19-deep alignment chains (three streams, 38 bits per lane) became
**32-word MLAB RAMs per lane** (`ramstyle = "MLAB"`, simple dual port) with only a 5-bit write
pointer reset and read addresses `wp - (c_delay_len-2/-1/+0)`, which account for
the MLAB's synchronous read. That is 11,552 FFs -> 17,920 MLAB bits. Choosing
the RAM form over auto shift-register replacement was deliberate: the pointer
reset is explicit and the depth is a constant (`C_LANE_DLY_DEPTH = 32`), so the
delay cannot silently change with a tool version.

### Why the DSP budget was 1.8x optimistic (measured)

`cpcw-datapath.md` budgets 2.5 blocks/lane on the assumption that two
multipliers share a block. An isolated 16-instance experiment per shape (same
device, same clock, registered inputs and outputs) measured what the fitter
actually packs:

| Shape | Instances | Blocks | Blocks/multiply |
| --- | --- | --- | --- |
| 18x18 unsigned, per-instance operand registers | 16 | 8 | **0.50** |
| 18x18 unsigned, **one shared** B register | 16 | 15 | 0.94 |
| 19x17 signed (rf_i·apod) | 16 | 15 | 0.94 |
| 17x17 signed squarer | 16 | 15 | 0.94 |
| 18x7 signed (D·frac) | 16 | 15 | 0.94 |
| 16x14 unsigned (|dx|·2F#) | 16 | 15 | 0.94 |

So two-per-block happens only for a full-width `18x18` with an independent
registered operand on each half; a broadcast operand (`inv_z`, `two_fnum` from
the CSR) or any narrower operand costs a whole block. The lane revision removed the 18x7
row and the array now lands at four blocks per lane; the remaining multiplication
is exactly the 64 the fit reports.

Hilbert pre-subtraction is still worth its four blocks: the antisymmetric pair
form `634(d14-d0) + 2103(d12-d2) + 5530(d10-d4) + 20445(d8-d6)` is bit-exact
against the 8-tap published table on the full 33-bit difference and took
`hilbert_fir` from 12 blocks to 8. `log2_lut` went from 3 blocks to **0** by
replacing 5790 = 2·15·193 with three adders and the 13x6 interpolation product
with a balanced six-term partial-product tree.

### Bugs found while proving the above

`cpcw_pkg.saturate()` computed `hi := not ones`, which for a **signed** value is
all zeros, so every positive input clamped to 0 and only the negative rail
survived. Proved with a probe before the fix; it is why `q_out`, `rf_i`, `tx` and
`env_pre` were silent in simulation. `hi` is now `'0' & ones(w-2 downto 0)`.

The old interpolation scaled the fraction term by `>>2` instead of `>>3`: the
weight was doubled, so at `frac=32` (half a sample) it returned `b<<3` instead of
the midpoint `((a+b)/2)<<3`. `tb_ab2` shows 16,057 of 16,384 vectors wrong,
worst absolute error 262,140. It was invisible until a model of the whole lane
existed, because nothing drove the datapath end to end; the new form is
bit-exact.

`log2_lut`'s scale (5790 = 4.2553 x 4096/3.0103, no +255 offset) does **not**
match `host/ref_fixed.py` (`log_compress_u8` uses 6.0206 dB/octave, slope 410
in Q16, and `code = 255 + delta`). It is carried over unchanged on purpose:
fixing it changes the pixel mapping, which is a separate review.

### Verification for this result

`ghdl -a`/`-m` clean across `rtl/` (19 entities), `sim/smoke` 3/3,
`sim/sqrt_pipe` 6/6. The structural changes were proved with throw-away VHDL
testbenches under `build/tb/` (gitignored; `tb/` is outside this change):

* `tb_ab2`: shift-add == `(b-a)*(frac<<9) >> 12`, 0 of 16,384 mismatches; the
  old `>>2` form fails 16,057;
* `tb_das_lane`: a complete integer model of the lane (ring + LUT + aperture),
  600 contributions bit-exact against `acc`, latency 28 clocks. Shifting `tx`,
  `misc` or `apod` by one clock each fails the check at the first affected
  contribution (`tx`/`apod` at input 0, `misc` at input 1); delaying the
  aperture gate by one register fails at input 559, the first aperture crossing;
* `tb_log2`: 4,000 magnitudes bit-exact against the integer law in both modes,
  latency 6.

Still owed: permanent cocotb `tb_das_lane`, `tb_log2_lut` and
`tb_hilbert_fir`. The cycle map and the `tx_steer` relation above are what those
tests need to encode.

### Documentation debt — closed 2026-12-10

The lane revision changed the lane from five multipliers to four and the array from 80 to
64. `docs/architecture/cpcw-datapath.md`, ADR-0002 and `CONTRIBUTING.md` invariant 4
are now on the measured numbers (64 lane + 2 row + 2 steer + 8 Hilbert + 1
envelope + 2 sequencer = 79 of 84); this file carries the same table.

## Measured fit (A1–A5, 2026-12-13, Quartus 25.1std Lite)

`quartus_sh --flow compile quartus/nano_soc_us` with the deployed A1–A5
bitstream (CSR `VERSION 0x020100`): **fitter successful**, all `clk_100`
requirements met.

| Resource | Measured | Budget | % |
| --- | --- | --- | --- |
| ALMs | 12,019 | 15,880 | 76 % |
| Registers (FF) | 22,056 | 60,376 | 37 % |
| M10K blocks | 177 | 270 | 66 % |
| Block memory bits | 1,302,819 | 2,764,800 | 47 % |
| DSP blocks | **79** | 84 | 94 % |
| Pins | 104 | 314 | 33 % |

Timing: `clk_100` (PLL divclk) WNS **+0.356 ns** / WHS **+0.276 ns** at
85 °C, and WNS **+0.636 ns** / WHS **+0.242 ns** at 0 °C; Fmax **103.69 MHz**
(85 °C) / 106.79 MHz (0 °C), TNS/THS 0.000. The 85 °C critical path is the PLL
output counter that clocks the 100 MHz datapath. `afi_clk_write_clk` remains
comfortable (+1.727 ns setup, +0.162 ns hold). Source:
`quartus/output_files/nano_soc_us.fit.summary` and `.sta.summary` (fitter
successful 2026-12-13 11:32); the DSP-by-entity proof is
`nano_soc_us.fit.rpt:8232-8332`. The pre-A1–A5 build measured
11,897 ALMs / 21,806 FFs / WNS +0.344 ns (85 °C).

## Not done here

DSP has 5 blocks free; that is not enough for the registered `inv_z` copy the
lane-revision note considered, so the lane product stays combinational into the
aperture compare. ALMs (76 %) and DSP (94 %) are the tight resources for the
next feature. Permanent cocotb testbenches for `das_lane`, `log2_lut` and
`hilbert_fir` are still owed.

No flash programming, no `quartus_pgm`, no JTAG. Programming the board is an
explicit, separate go-ahead (`CONTRIBUTING.md`).

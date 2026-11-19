# quartus/ — project skeleton for `5CSEMA4U23C6`

One revision, `nano_soc_us`, for the DE0-Nano-SoC fabric. The device is the
Cyclone V SE **A4** (40K LE / 15,880 ALM / 270 M10K / 84 DSP), not the DE10-Nano
A6; every budget in this repository is against the A4.

```sh
quartus_sh --flow compile quartus/nano_soc_us
```

Reports land in `quartus/output_files/` (gitignored):
`nano_soc_us.map.rpt`, `.fit.summary`, `.sta.summary`, `.asm.rpt`.

## What is in here

| File | Purpose |
| --- | --- |
| `nano_soc_us.qpf` | project (one revision) |
| `nano_soc_us.qsf` | device, sources, pin and I/O-standard assignments |
| `nano_soc_us.sdc` | 50 MHz input clock, `derive_pll_clocks`, `derive_clock_uncertainty` |
| `top/blink_top.vhd` | **bring-up sanity design**, not datapath: PLL + blink + lock |

`top/blink_top.vhd` is deliberately *not* in `rtl/`: it is the proof that the
device, the pins, the PLL and the constraints agree, and it is replaced by the
`rtl/` top-level when the datapath lands (flip `TOP_LEVEL_ENTITY` and the
`VHDL_FILE` list in the `.qsf`).

## Clock plan

| Signal | Pin | Bank | Standard | Source |
| --- | --- | --- | --- | --- |
| `FPGA_CLK1_50` | `V11` | 3B | 3.3-V LVTTL | manual p.22 (Table 3-5), fitted and read back |

50 MHz → ALTPLL (c0 ×2) → **100 MHz**, the single fabric clock (ADR-0002
invariant 1). The SDC creates the 50 MHz clock on the pin and lets
`derive_pll_clocks` produce the fabric clock; it then *verifies* by period that
the derived clock is 10.000 ns and emits a `critical_warning` if it is not. On
Quartus 25.1 the derived clock is named
`pll|auto_generated|generic_pll1~PLL_OUTPUT_COUNTER|divclk`, which is an
implementation name — hence the wildcard plus the period check.

`FPGA_CLK2_50` (`Y13`, bank 4A) and `FPGA_CLK3_50` (`E11`, bank 8A, same source
as CLK1) are left unassigned until something needs a second clock. `E20`/`D20`
are HPS-dedicated and cannot host fabric I/O.

## Pin contract (current)

| Port | Pin | Bank | Standard | Note |
| --- | --- | --- | --- | --- |
| `FPGA_CLK1_50` | `V11` | 3B | 3.3-V LVTTL | 50 MHz oscillator |
| `KEY0` | `AH17` | 4A | 3.3-V LVTTL | active-low push-button, PLL reset + logic reset |
| `LED[0]` | `W15` | 5A | 3.3-V LVTTL, 8 mA, slow slew | PLL lock |
| `LED[1]` | `AA24` | 5A | ” | heartbeat |
| `LED[2]` | `V16` | 5A | ” | ” |
| `LED[3]` | `V15` | 5A | ” | ” |
| `LED[4]` | `AF26` | 5A | ” | ” |
| `LED[5]` | `AE26` | 5A | ” | ” |
| `LED[6]` | `Y16` | 5A | ” | ” |
| `LED[7]` | `AA23` | 5A | ” | 0.745 Hz blink |

Source for the pins: `de0-nano-soc-manual/03-using-the-de0-nano-soc-board.md`
p.25 (Tables 3-6 and 3-8). Banks are read back from
`output_files/nano_soc_us.pin`, not assumed. The same table is in
`docs/board/README.md`; **this directory is the source of truth**.

Everything else stays `RESERVE_ALL_UNUSED_PINS "AS INPUT TRI-STATED"`: the board
routes HPS peripherals and level shifters onto fabric pins, so an unassigned pin
must never be driven.

## Result of the sanity compile (2026-11-19, Quartus 25.1std Lite)

```
Fitter Status : Successful
Device        : 5CSEMA4U23C6   PLLs 1/5
Logic         : 16 / 15,880 ALM (< 1 %)   40 registers   0 M10K   0 DSP
Pins          : 10 / 314

Setup 100 MHz : WNS +7.623 ns   TNS 0.000
Setup  50 MHz : WNS +16.735 ns  TNS 0.000
Hold  100 MHz : WHS +0.396 ns   THS 0.000
Hold   50 MHz : WHS +1.882 ns   THS 0.000
```

0 errors, 14 warnings, all of them explained:

| Warning | Why |
| --- | --- |
| `14320` (×5), `14284`, `14285` | PLL outputs `clk[1..5]` are unused and optimised away |
| `177007` | fitter compensates every PLL clock; c0 is the only one |
| `292013` | LogicLock needs a subscription licence; Lite edition |
| `330000` | timing-driven synthesis is skipped for this trivial design |
| `18236` (×4) | `NUM_PARALLEL_PROCESSORS` unset; left to the host |

Two things worth knowing about the ALTPLL instantiation:

* The `altera_mf` component defaults set `clk0_counter => "g0"`, which Quartus
  25.1 rejects with `MGL_INTERNAL_WARNING` for every output. Setting
  `clk0_counter => "C0"` and the rest to `"UNUSED"` (plus `feedback_source =>
  "CLK0"`) removes 22 of those warnings. There is no `ip-generate` in Quartus
  Lite, so the megafunction is instantiated directly and the parameters are
  spelled out.
* The LED pad costs 6.8 ns at the slow 85 °C corner, which would be the critical
  path of the whole design. Status LEDs have no external timing contract, so the
  SDC cuts the path **to the port** (`set_false_path -to [get_ports {LED[*]}]`)
  and keeps everything up to the last register timed.

## Not done here

No flash programming, no `quartus_pgm`, no JTAG. Programming the board is an
explicit, separate go-ahead (AGENTS.md).

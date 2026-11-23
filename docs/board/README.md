# Board — Terasic DE0-Nano-SoC

Device `5CSEMA4U23C6` (ordering code `5CSEMA4U23C6N`). Everything below marked
**verify** must be confirmed against the board manual or a measurement before it
is used in RTL or a constraint file.

Citation form: `<chapter file> p.<printed page>`. Vendor PDFs are not committed;
they are converted by `docs/datasheets/extract.py` into the greppable corpus
under `docs/datasheets/`, and the page numbers below are the ones the vendor
document itself prints.

## Summary

| Item | Value | Status | Source |
| --- | --- | --- | --- |
| FPGA part | `5CSEMA4U23C6` | confirmed via Quartus `get_part_list` | — |
| Family | Cyclone V SE A4, dual Cortex-A9 | confirmed | — |
| Capacity | 40K LE / 15,880 ALM / 270 M10K (337.5 KiB) / 84 DSP (168 × 18×18) | confirmed from the device handbook; **not** the 110K-LE A6 | — |
| Configuration | onboard USB-Blaster II, JTAG mode; EPCS for AS boot | confirmed | `de0-nano-soc-manual/02-introduction-of-the-de0-nano-soc-board.md` p.8 |
| FPGA oscillators | 50 MHz clock generator (`Si5350C` per the System CD datasheet folder): `V11` (bank 3B) `FPGA_CLK1_50`, `Y13` (4A) `FPGA_CLK2_50`, `E11` (8A) `FPGA_CLK3_50` which shares `FPGA_CLK1_50`'s source | confirmed: pins from the manual, banks from the Quartus fitter | `…/03-using-the-de0-nano-soc-board.md` p.22 (Table 3-5) |
| HPS clock inputs | 2 × 25 MHz: `E20` = `HPS_CLK1`, `D20` = `HPS_CLK2` (bank 7A, dedicated HPS pins) | confirmed | `…/03-using-the-de0-nano-soc-board.md` p.22 (Table 3-5) |
| HPS DDR3 | 1 GB, 32-bit bus from two x16 devices on one address/command bus, 400 MHz target, HPS hard memory controller, bank 6 | confirmed | `…/03-using-the-de0-nano-soc-board.md` p.36 (§3.7.4, Table 3-17) |
| DDR3 device | ISSI `IS43TR16256A`, 4 Gb, 256M × 16 (512 MB) — two devices = 1 GB | confirmed; the part is only named in the System CD datasheet folder | `Datasheet/DDR3_SDRAM/43TR16256A-85120AL(ISSI).pdf` in `DE0-Nano-SoC_v.1.3.2_HWrevD0_SystemCD.zip` |
| Boot medium | microSD, x4 data lines; HPS can configure the FPGA from it | confirmed | `…/03-using-the-de0-nano-soc-board.md` p.12–13, p.38 |
| HPS peripherals wired on the board | UART (FT232R), SD/MMC, Ethernet (KSZ9031RN, RGMII), USB OTG (USB3300, ULPI) | confirmed on the board; **not yet** matched against our `.sopcinfo` | `…/03-using-the-de0-nano-soc-board.md` p.33–39 |
| Fabric↔HPS | 3 × 64-bit AXI3 **F2S (FPGA-to-SDRAM)** + lightweight (LWH2F) | design decision, ADR-0002; what the silicon allows is in the TRM (below) | `cyclone-v-trm/11-sdram-controller-subsystem.md` p.12-11, p.12-30 |
| OCRAM | 64 KB at `0xFFFF0000`–`0xFFFFFFFF`, Core 1 | confirmed from TRM | `cyclone-v-trm/12-on-chip-memory.md` p.13-1 (features), p.13-4 (Table 13-1) |
| HPS interrupt controller | GIC distributor `0xFFFED000`–`0xFFFEDFFF`, CPU interface `0xFFFEC100` | confirmed from TRM | `cyclone-v-trm/09-cortex-a9-microprocessor-unit-subsystem.md` p.10-72 (Table 10-16) |

## Clocks and resets (verified)

Three 50 MHz pins are driven by a clock generator onto the FPGA. The board
overview calls them "three 50 MHz clock sources" (manual p.8), while §3.5 says
"the two 50MHz clock signals connected to the FPGA are used as clock sources for
user logic" and Table 3-5 marks `FPGA_CLK3_50` as sharing `FPGA_CLK1_50` — so
plan for two independent 50 MHz nets, one of them routed to two pins.

| Signal | Pin | I/O bank | Note |
| --- | --- | --- | --- |
| `FPGA_CLK1_50` | `V11` | 3B | 3.3 V LVTTL per the manual |
| `FPGA_CLK2_50` | `Y13` | 4A | 3.3 V LVTTL |
| `FPGA_CLK3_50` | `E11` | 8A | shares its source with `FPGA_CLK1_50` |

Source: `de0-nano-soc-manual/03-using-the-de0-nano-soc-board.md` p.22 (Table 3-5);
banks read back from the fitter (see below).

The two HPS clock inputs are **not** usable as fabric I/O: the fitter rejects
`PIN_E20` / `PIN_D20` as "dedicated programming pin location" and the pin report
names them `HPS_CLK1` / `HPS_CLK2`. The 100 MHz fabric clock in this project is
therefore a PLL output from one of the 50 MHz board oscillators, not an external
100 MHz source.

To reproduce the bank numbers (no project needed beyond a scratch one):

```sh
quartus_sh -t bankq.tcl     # project_new + set_location_assignment, then quartus_fit
grep -E "^(clk1_50|clk2_50|clk3_50) " pinprobe.pin
# clk3_50  : E11 : input : 2.5 V : : 8A : Y
# clk1_50  : V11 : input : 2.5 V : : 3B : Y
# clk2_50  : Y13 : input : 2.5 V : : 4A : Y
```

Note the fitter's default `2.5 V` — the board drives these pins at 3.3 V, so
every constraint file must assign `3.3-V LVTTL` explicitly.

Reset buttons (manual p.20, Table 3-4): `KEY4` = `HPS_RESET_N` (cold reset to HPS,
Ethernet PHY and USB host), `KEY3` = `HPS_WARM_RST_N` (warm reset, debug domain).

### User I/O (verified)

| Signal | Pin | I/O bank | Note |
| --- | --- | --- | --- |
| `KEY[0]` | `AH17` | 4A | active-low push-button, 3.3 V |
| `KEY[1]` | `AH16` | 4A | active-low push-button, 3.3 V |
| `LED[0]` | `W15` | 5A | 3.3 V, driven directly from the FPGA |
| `LED[1]` | `AA24` | 5A | ” |
| `LED[2]` | `V16` | 5A | ” |
| `LED[3]` | `V15` | 5A | ” |
| `LED[4]` | `AF26` | 5A | ” |
| `LED[5]` | `AE26` | 5A | ” |
| `LED[6]` | `Y16` | 5A | ” |
| `LED[7]` | `AA23` | 5A | ” |

Source: `de0-nano-soc-manual/03-using-the-de0-nano-soc-board.md` p.25 (Table 3-7
for `KEY`, Table 3-8 for `LED`); banks read back from
`quartus/output_files/nano_soc_us.pin` after a fit. LEDs are **active-high**:
"driving its associated pin to a high logic level or low level to turn the LED on
or off, respectively" (same chapter, p.24).


## Configuration and boot (verified)

`MSEL[4:0]` comes from a 6-pin DIP switch, `SW10` (manual p.12–13, Tables 3-1/3-2):

| MSEL[4:0] | Mode | Meaning |
| --- | --- | --- |
| `10010` (AS) | active serial | FPGA configured from the EPCS device |
| `01010` (FPPx32, default) | fast passive parallel, 32-bit | **compressed bitstreams only** (TRM 5-5 Table 5-1: `cfgwdth 1`, `cdratio 8`); HPS/U-Boot `fpga load` with `nano_soc_us.rbf` |
| `01000` | fast passive parallel, 32-bit | uncompressed only (`cfgwdth 1`, `cdratio 1`) |
| `00000` | fast passive parallel, 16-bit | **uncompressed only** (`cfgwdth 0`, `cdratio 1`); `nano_soc_us_uncompressed.rbf` |
| `00010` | fast passive parallel, 16-bit | compressed only (`cfgwdth 0`, `cdratio 4`) |

Compression is part of the MSEL encoding, not a property of the file: the FPGA
manager's configuration-scheme table (TRM FPGA Manager p.5-5, Table 5-1) lists a
separate `MSEL[4:0]` row for each compression/cfgwdth/cdratio combination, and
U-Boot's `fpgamgr_program_init()` derives `CFGWDTH` and `CDRATIO` from the MSEL
pins at runtime. `01010` is both the board's factory default and the only value
that pairs with the compressed 1.88 MB `nano_soc_us.rbf`.

The HPS itself boots from the microSD socket (x4 data, manual p.38, Table 3-18:
`HPS_SD_CLK` `B8`, `HPS_SD_CMD` `D14`, `HPS_SD_DATA[3:0]` `B9/B11/C13/B6`).

## HPS peripherals wired on the board (verified)

| Peripheral | PHY / bridge | Host-side pins | Source |
| --- | --- | --- | --- |
| UART0 | FT232R USB bridge, no hardware flow control | `HPS_UART_RX` `A22`, `HPS_UART_TX` `B21` | manual p.35–36 (Table 3-16) |
| Ethernet | Micrel `KSZ9031RN`, RGMII, 10/100/1000 | `HPS_ENET_*`, e.g. `TX_DATA[0]` `A16`, `RX_CLK` `J12`, `GTX_CLK` `J15`, `MDIO` `E16` | manual p.33–34 (Table 3-14) |
| microSD | x4 data | see above | manual p.38 (Table 3-18) |
| USB OTG | SMSC `USB3300`, ULPI, Type-AB micro-USB | `HPS_USB_CLKOUT` `G4`, `HPS_USB_DATA[0]` `C10`, `STP` `C5`, `NXT` `D5` | manual p.39 (Table 3-19) |

TRM base addresses for the same blocks (chapter 2 peripheral region, p.2-18 and
p.2-19): `EMAC0` `0xFF700000`, `EMAC1` `0xFF702000`, `SDMMC` `0xFF704000`,
`UART0` `0xFFC02000`. See `cyclone-v-trm/address-map.tsv` for the full table.

## Fabric↔HPS bridges — what the TRM fixes and what we choose

- The MPFE exposes **ten command ports**; the FPGA owns ports 0–5 and each AXI
  port consumes a read/write **pair**, so at most **three** AXI F2S ports exist
  (`cyclone-v-trm/11-sdram-controller-subsystem.md` p.12-11, Table 12-4).
- "The AXI port uses an AXI-3 interface. Each configured AXI port consists of the
  signals listed in the following table. Because the AXI protocol allows
  simultaneous read and write commands to be issued, two SDRAM control ports are
  required to form an AXI interface." — same chapter, p.12-30 (Table 12-18).
- Data width is a Platform Designer setting, 32/64/128/256 bits (Avalon-MM signal
  table p.12-29; the AXI port signals follow on p.12-30). Our 3 × 64-bit choice is
  an ADR-0002 decision, not a silicon constraint.
- "The SDRAM address space is up to 4 GB. The entire address space can be accessed
  through the FPGA-to-HPS SDRAM interface from the FPGA fabric."
  (`cyclone-v-trm/01-introduction-to-the-hard-processor-system.md` p.2-17).

## Pin and IO notes

- Record every pin assignment here *and* in `quartus/*.qsf`; the `.qsf` is the source of truth.
- Board-level level shifters and the Arduino/GPIO headers limit IO standards — verify before assigning.
- Pins `E20` and `D20` are HPS-dedicated clock inputs; the fitter will not place
  fabric I/O there.
- The HPS DDR3 pins live in HPS I/O bank 6 and are owned by the HPS hard memory
  controller; they must never appear in a fabric `.qsf`
  (schematic sheet "04 FPGA IO Bank 6 (HPS DDR3)").

## Still to verify

- Our `.sopcinfo` peripheral list against the table above (which HPS blocks are
  actually enabled in the Platform Designer system).
- JTAG IDCODE and first `.sof` load with the board attached — no entries in the
  bring-up log yet.
- DDR3 timing parameters: the manual gives only "target speed is 400 MHz"; the
  real values come from `hps_isw_handoff/` after the first Platform Designer build.

## Bring-up log

Append dated entries when hardware behaviour is observed (JTAG IDCODE, first
`.sof` load, first UART byte, first DMA completion). Observations only; no
speculation.

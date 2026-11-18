# Board — Terasic DE0-Nano-SoC

Device `5CSEMA4U23C6`. Everything below marked **verify** must be confirmed
against the board manual or a measurement before it is used in RTL or a
constraint file.

| Item | Value | Status |
| --- | --- | --- |
| FPGA part | `5CSEMA4U23C6` | confirmed via Quartus `get_part_list` |
| Family | Cyclone V SE A4, dual Cortex-A9 | confirmed |
| Capacity | 40K LE / 15,880 ALM / 270 M10K (337.5 KiB) / 84 DSP (168 × 18×18) | confirmed from the device handbook; **not** the 110K-LE A6 |
| Configuration | onboard USB-Blaster II, JTAG | udev rule `92-usbblaster.rules` present; cable untested |
| FPGA oscillator | 50 MHz | verify (pin + bank) |
| HPS DDR3 | 1 GB | verify size and timing parameters |
| Boot medium | microSD | verify |
| HPS peripherals in use | UART, SD/MMC, Ethernet, USB | verify against our `.sopcinfo` |
| Fabric↔HPS | 3 × 64-bit AXI3 **F2S (FPGA-to-SDRAM)** + lightweight (LWH2F) | design decision, ADR-0002 |
| OCRAM | 64 KB, Core 1 | confirmed from TRM; budget owned by `docs/architecture/memory-map.md` |

## Pin and IO notes

- Record every pin assignment here *and* in `quartus/*.qsf`; the `.qsf` is the source of truth.
- Board-level level shifters and the Arduino/GPIO headers limit IO standards — verify before assigning.

## Bring-up log

Append dated entries when hardware behaviour is observed (JTAG IDCODE, first
`.sof` load, first UART byte, first DMA completion). Observations only; no
speculation.

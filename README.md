# nano-soc-ultrasound

Real-time medical ultrasound plane-wave reconstruction (CPWC) with physiological
tracking on an Intel Cyclone V SE SoC (Terasic DE0-Nano-SoC, `5CSEMA4U23C6`).

Device capacity is the **A4**: 40K LE / 15,880 ALM / 270 M10K (337.5 KiB) /
84 DSP blocks (168 × 18×18). The 110K-LE figure belongs to the DE10-Nano A6 and is
not available here — every resource claim is checked against the A4 numbers.

Heterogeneous split:

| Core | Runs | Memory |
| --- | --- | --- |
| Core 0 (Cortex-A9) | Embedded Linux — acquisition, UI, storage | HPS DDR3 |
| Core 1 (Cortex-A9) | FreeRTOS — hard-real-time control, physiological tracking | 64 KB OCRAM |
| FPGA fabric | Beamforming / CPWC datapath, **3 × 64-bit AXI3 F2S** masters | M10K + DSP |

`F2S` is **FPGA-to-SDRAM**: `F2S_0` RF read, `F2S_1` CPWC int32 read, `F2S_2` pixel
write, with a `BVALID` barrier between compounded angles.

## Start here

- `AGENTS.md` — toolchain paths, locked architecture invariants, working rules
- `docs/PROJECT_STATE.md` — what currently builds and what is next
- `docs/adr/0002-cpcw-and-amp-architecture.md` — the frozen datapath and AMP split
- `docs/architecture/cpcw-datapath.md` — numbers, formats, and pipeline stages
- `docs/datasheets/` — greppable vendor documentation (see its README)

## Repository layout

```
rtl/      synthesised VHDL (packages in rtl/pkg/)
tb/       testbench entities
sim/      per-testbench Makefile + cocotb modules (sim/smoke is the harness self-test)
quartus/  .qpf/.qsf/.sdc and output_files/
host/     Python reference models, probe emulator, live tools, GUI
sw/hps/   Core 0 Linux user-space + driver
sw/core1/ Core 1 FreeRTOS application, linker script, MMU table
docs/     architecture, ADRs, board notes, datasheet corpus, journal
```

## Status

**Milestone C — A1–A5 signed off in silicon.** The datapath is built, fitted on the
`5CSEMA4U23C6` (12,019 ALM / 22,056 FF / 177/270 M10K / 79-84 DSP, `clk_100`
WNS +0.356 ns (85 °C) / +0.636 ns (0 °C)), and bit-exact against `host/ref_fixed.py`
on live silicon at `N_pw` 1/3/5: 0 LSB over 50,751 sign-off frames with the ADR-0004
arm gate on. The HPS/AMP stack boots and streams, with one Core 1 release per cold
boot (`core1.bin` crc32 `0x2d817b93`). Next is the full 256 × 768 `CPCW_TOP_SLOW=1`
GHDL parity gate. `docs/PROJECT_STATE.md` is the authority for what builds and what
is next.

## Environment

- Quartus Prime Lite 25.1std (`/media/igli/externaldrive/quarts_lite_edition/quartus`)
- GHDL 5.0.1 (mcode, VPI) + cocotb 2.1 via the repo `uv` environment
- ARM cross toolchains via Debian `apt` (SoC EDS is discontinued and unused)
- OpenCode v2 project config in `opencode.jsonc`

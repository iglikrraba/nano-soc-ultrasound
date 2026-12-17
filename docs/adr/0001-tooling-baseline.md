# 0001 — Tooling and development baseline

- **Status:** accepted
- **Date:** 2026-11-18
- **Deciders:** project owner
- **Affects:** docs, infra

## Context

Before writing RTL we fixed the host toolchain so that build and simulation
commands are the same on every developer machine and in CI.

Environment as measured on 2026-11-18:

| Component | Version / state |
| --- | --- |
| Quartus Prime Lite | 25.1std.0 Build 1129; `get_part_list -family "Cyclone V"` includes `5CSEMA4U23C6` |
| GHDL | 5.0.1 (Debian), mcode backend, VPI enabled (`libghdlvpi`) |
| cocotb | 2.1.0 on Python 3.13.5; smoke test ran and passed on this host |
| Python | 3.13.5, PEP 668 managed; `uv` available, `pipx` absent |
| Docker / Podman / Bun | 29.10.0 (daemon up) / absent / absent |
| Verilog tools | iverilog, verilator, gtkwave all absent |
| ARM toolchain | absent at the time; installed later via Debian `apt` |
| JTAG | `jtagconfig` reports no hardware; `92-usbblaster.rules` installed |
| Host | 12 cores, 62 GB RAM, ext4 |

> **Update 2026-11-18:** SoC EDS is discontinued and is not required. The
> supported HPS handoff is Platform Designer `hps_isw_handoff/` → U-Boot
> `cv_bsp_generator.py` → Debian `apt` toolchains. See ADR-0002.

## Decision

1. **Quartus 25.1std Lite is the build tool.** No downgrade to 17.1/20.1 is
   needed because the part is in the 25.1 device list. Re-verify after any
   Quartus update, since Cyclone V is a legacy family. Exotic flows are plain
   `quartus_sh -t` Tcl files checked into `quartus/`.
2. **Vendor documentation is a greppable Markdown corpus** under
   `docs/datasheets/`. PDFs are not committed; `docs/datasheets/extract.py`
   regenerates the corpus from the vendor originals and citations use printed
   page numbers.
3. **Project records are git-tracked documentation:** `docs/ARCHITECTURE.md`,
   the ADRs in `docs/adr/`, `docs/CHANGELOG.md` for engineering history and
   `docs/BENCH_LOG.md` for hardware measurements.
4. **The repository lives at a path without spaces or `&`**, because spaces
   and `&` break GHDL `-P`, cocotb Makefiles, Quartus Tcl and npm scripts in
   different ways.
5. **Host simulation uses GHDL 5.0.1 + cocotb 2.1** in the repository `uv`
   environment; Python is always invoked through `uv run`, never installed into
   the system interpreter (PEP 668).

## Consequences

- Anything unusual in Quartus goes through a `.tcl` file instead of an
  interactive REPL, which is scriptable and reviewable.
- We own report parsing. Keep it shallow (fit summary, STA summary, map errors)
  and point to the full reports instead of duplicating them.
- Core 1 and HPS builds need the Debian ARM toolchains installed; SoC EDS and
  `bsp-editor` are not part of the flow.
- GHDL analysis is the substitute for IDE diagnostics and must be run
  explicitly (`ghdl -i` / `ghdl -m`, never a sorted `ghdl -a` list).

## Rejected options

| Option | Why not |
| --- | --- |
| Keeping the path with spaces and `&` | Guarantees quoting bugs in GHDL `-P`, cocotb Makefiles and Quartus Tcl for the life of the project |
| SoC EDS / `bsp-editor` | Discontinued; the Platform Designer handoff with `cv_bsp_generator.py` and Debian toolchains is the supported path |
| Quartus 17.1 / 20.1 | Cyclone V is in the 25.1 device list; no downgrade is needed |
| Vendoring vendor PDFs | Large binaries in git; the Markdown corpus and `extract.py` are enough for register lookups |

## Evidence

- `quartus_sh -t` script calling `get_part_list -family "Cyclone V"` returns a list containing `5CSEMA4U23C6`.
- Throwaway venv + counter DUT + cocotb test on GHDL: `TESTS=1 PASS=1`.
- `docs/datasheets/extract.py` regenerates the chapter files, `registers.tsv` and `address-map.tsv`.

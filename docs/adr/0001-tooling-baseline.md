# 0001 — Tooling and agent-configuration baseline

- **Status:** accepted
- **Date:** 2026-11-18
- **Deciders:** project owner + agent
- **Affects:** docs, infra

## Context

Before writing RTL we fixed the host toolchain and the OpenCode v2 setup, so that
build/sim/flash commands are the same for the human, the agent, and CI.

Environment as measured on 2026-11-18:

| Component | Version / state |
| --- | --- |
| OpenCode | v2.3.0; `cli.json` native v2, `opencode.jsonc` was legacy-v1 shape |
| Quartus Prime Lite | 25.1std.0 Build 1129; `get_part_list -family "Cyclone V"` includes `5CSEMA4U23C6` |
| GHDL | 5.0.1 (Debian), mcode backend, VPI enabled (`libghdlvpi`) |
| cocotb | 2.1.0 on Python 3.13.5 — smoke test ran and passed on this host |
| Python | 3.13.5, PEP 668 managed; `uv` available, `pipx` absent |
| Docker / Podman / Bun | 29.10.0 (daemon up) / absent / absent |
| Verilog tools | iverilog, verilator, gtkwave all absent |
| ARM toolchain | absent — no `arm-none-eabi-gcc`, no SoC EDS / `bsp-editor` |
| JTAG | `jtagconfig` reports no hardware; `92-usbblaster.rules` installed |
| Host | 12 cores, 62 GB RAM, ext4, 107 GB free |

> **Update 2026-11-18 (later):** the missing ARM toolchain is an install, not a design
> problem. SoC EDS is discontinued and is not required; the supported HPS handoff is
> Platform Designer `hps_isw_handoff/` → U-Boot `cv_bsp_generator.py` → Debian `apt`
> toolchains. See ADR-0002.

## Decision

1. **FPGA/Quartus integration is a project-local OpenCode plugin**, not an MCP.
   Incremental: `fpga_doctor`, `ghdl_lint`, `sim_run` first; `quartus_compile` and
   `exec_tcl` after the first real synthesis. Plugin is a plain object
   (`{ id, setup }`) with no npm dependencies, so no Bun and no v1 SDK.
2. **Vendor documentation is a greppable Markdown corpus** under `docs/datasheets/`.
   `pdf-reader` MCP stays configured but disabled; enable only for figures.
   The context7 MCP is kept; `@upstash/context7-opencode` is not installed because
   it duplicates the MCP already connected.
3. **Long-project memory is git-tracked documentation**, not a memory plugin:
   `AGENTS.md` + `docs/architecture/` + ADRs + `docs/PROJECT_STATE.md` + journal.
   Auto compaction is enabled with a 24k-token retention tail.
4. **The repository lives at a path without spaces or `&`**
   (`/media/igli/externaldrive/nano-soc-ultrasound`), with the original descriptive
   path kept as a symlink. Spaces and `&` break GHDL `-P`, cocotb Makefiles, Quartus
   Tcl and npm scripts in different ways.
5. **Quartus 25.1std Lite is the build tool.** No downgrade to 17.1/20.1 is needed,
   because the part is in the 25.1 device list. This is worth re-verifying after any
   Quartus update, since Cyclone V is a legacy family.

## Consequences

- The agent has no interactive Tcl REPL; anything exotic goes through `exec_tcl`
  running a `.tcl` file. Acceptable: it is scriptable and reviewable.
- We own report parsing. Keep it shallow (fit summary, STA summary, map errors) and
  return paths to the full reports instead of parsing everything.
- Core 1 work is blocked until an ARM toolchain and the HPS boot flow are chosen;
  tracked in `docs/PROJECT_STATE.md`, not in this ADR.
- No LSP diagnostics exist in OpenCode v2. GHDL analysis is the substitute and must
  be run by the plugin tool, not assumed.

## Rejected options

| Option | Why not |
| --- | --- |
| `weft-mcp`, `fpga-mcp-servers`, `quartus-lite-mcp` | Not published: 404 on both npm and PyPI |
| PyPI `fpga-mcp` (wmm246) | Requires a `quartus_sh` Tcl TCP server kept alive on :9998; no GHDL/cocotb; 816 tools to discover; programming tools share the surface with everything else |
| Vendoring an unpublished MCP | Maintenance cost with no upstream |
| `opencode-agent-memory` | Project memory blocks are gitignored, so decisions would not be reviewable; adds `@huggingface/transformers` for journal search. Revisit at month 2 if re-discovery becomes measurable |
| `@upstash/context7-opencode` | Registers a second copy of an MCP that is already connected, plus a web-dev-oriented trigger list |
| Keeping the path with spaces and `&` | Guarantees quoting bugs in three toolchains for the life of the project |

## Evidence

- `quartus_sh -t` script calling `get_part_list -family "Cyclone V"` → list containing `5CSEMA4U23C6`.
- Throwaway venv + counter DUT + cocotb test on GHDL → `TESTS=1 PASS=1`.
- `npm view` / `pypi.org/pypi/<name>/json` for the three named MCPs → 404.
- `opencode mcp list` → context7, gh_grep, pdf-reader, playwright connected.

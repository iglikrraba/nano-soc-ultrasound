# Datasheet corpus

Vendor PDFs are converted once to greppable Markdown, so a register lookup is one
`grep` instead of pulling pages through a PDF tool. Figures and timing diagrams are
the exception — render those on demand (see below).

The PDFs themselves are never committed. They live in the shared, gitignored folder
`/media/igli/externaldrive/nano-soc-ultrasound/data/pdfs/` and are re-extracted by
`extract.py`, so the corpus can always be rebuilt from the vendor originals.

## Layout

```
docs/datasheets/
  extract.py                    the only writer of this tree
  cyclone-v-trm/
    00-front-matter.md          cover + contents + chapter 1 revision log
    01-introduction-to-the-hard-processor-system.md
    02-clock-manager.md
    ...
    30-a-booting-and-configuration.md
    registers.tsv               name <TAB> address <TAB> chapter <TAB> printed-page <TAB> pdf-page
    address-map.tsv             module <TAB> start <TAB> end <TAB> chapter <TAB> printed-page <TAB> description
  de0-nano-soc-manual/
    01-de0-nano-soc-development-kit.md
    03-using-the-de0-nano-soc-board.md
    ...
```

Naming: `NN-<slug>.md`. For the TRM, `NN` is the chapter number minus one (chapter 1
is folded into `00-front-matter.md`); appendices follow the last chapter, so
`30-a-booting-and-configuration.md` is appendix A. For the DE0-Nano-SoC manual, `NN`
is the chapter number, which starts at 1.

## Regenerating

```sh
python3 docs/datasheets/extract.py              # both documents
python3 docs/datasheets/extract.py --only trm   # Cyclone V HPS TRM only
```

The script reads the PDF outline for chapter boundaries, writes one file per
chapter, then rebuilds `registers.tsv` and `address-map.tsv` from the address-map
tables. Nothing in this tree is hand-edited.

## Provenance and page numbers

Every chapter file starts with a provenance header:

```html
<!-- source: cv_5v4.pdf | pdf pages 770-846 | printed pages 12-1 to 12-77 | revision 5v4 (2020.02.28, Quartus Prime 20.1) -->
```

and every page is preceded by a marker such as `<!-- p.12-41 (pdf 810) -->`, so a
passage can be cited without counting pages.

**Citations use printed page numbers** — the number the vendor document prints in
its own header or footer — because the PDF page offset differs per chapter (and, in
the DE0 manual, the footer is one behind the PDF page). The marker gives both.

## registers.tsv

One row per register, sorted by address:

```
# name	address	chapter	printed-page	pdf-page
rstmgr.permodrst	0xFFD05014	03-reset-manager.md	4-25	153
sdr.ctrlcfg	0xFFC25000	11-sdram-controller-subsystem.md	12-45	810
emac0.MAC_Configuration	0xFF700000	17-ethernet-media-access-controller.md	18-137	1260
```

`name` is `<module instance>.<register>`; `printed-page` is where the register's bit
fields are documented. Coverage is the chapters we actually touch: clock manager,
reset manager, system manager, HPS–FPGA bridges, Cortex-A9 MPU (incl. the GIC),
SDRAM controller and EMAC. Add a chapter by appending it to
`TRM.register_chapters` in `extract.py` and re-running.

Caveat: registers whose bit fields live in a shared block (for example the GIC
distributor, or the OCRAM ECC controls) are described in ARM or Altera documents
that are not part of this corpus. Their base addresses are in `address-map.tsv`;
the field-level detail is not.

## address-map.tsv

Base address and size of every HPS peripheral window (TRM chapter 2) plus the MPU
submodule windows (chapter 10) and the on-chip memory ranges (chapter 13). This is
where `OCRAM 0xFFFF0000`, `GIC 0xFFFEC100` and `Interrupt Distributor` `0xFFFED000`
come from.

## Rules

- Cite `chapter file + printed page` for every register, base address, or peripheral claim.
- Never paraphrase a register field from memory; quote the table row.
- Re-extract a chapter (do not hand-edit) when the document revision changes, then re-check
  `registers.tsv`.
- `registers.tsv` and `address-map.tsv` are generated, not hand-maintained.

## Figures and timing diagrams

Text extraction drops them. When a waveform or block diagram has to be *seen*,
enable the `pdf-reader` MCP in `opencode.jsonc` (it is disabled by default), render
the page or region, then disable it again. Do not leave it enabled for text lookups.

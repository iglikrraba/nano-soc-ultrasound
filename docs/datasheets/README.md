# Datasheet corpus

Vendor PDFs are converted once to greppable Markdown, so a register lookup is one
`grep` instead of pulling pages through a PDF tool. Figures and timing diagrams are
the exception — render those on demand (see below).

## Layout

```
docs/datasheets/
  cyclone-v-trm/
    00-changelog-and-toc.md
    01-introduction.md
    ...
    registers.tsv            # name <TAB> address <TAB> chapter <TAB> pdf-page
  cyclone-v-datasheet/
  de0-nano-soc-manual/
```

Naming: `NN-<slug>.md`, where `NN` follows the PDF chapter order.

## Converting a chapter

```sh
# 1. Find the page range from the table of contents.
pdftotext -layout -f 1 -l 40 cv_5v4.pdf - | less

# 2. Convert that range into one chapter file.
pdftotext -layout -f 1234 -l 1250 cv_5v4.pdf docs/datasheets/cyclone-v-trm/12-sdmmc-controller.md
```

Every converted file starts with a provenance header so citations stay valid
after a re-extraction:

```html
<!-- source: cv_5v4.pdf | pdf pages 1234-1250 | printed pages 1180-1196 | revision 5v4 -->
```

Record the printed-vs-PDF page offset per chapter; TRM citations use **printed**
page numbers.

## Rules

- Cite `chapter file + printed page` for every register, base address, or peripheral claim.
- Never paraphrase a register field from memory; quote the table row.
- Re-extract a chapter (do not hand-edit) when the document revision changes, then re-check `registers.tsv`.
- `registers.tsv` is generated, not hand-maintained: one row per register, sorted by address.

## Figures and timing diagrams

Text extraction drops them. When a waveform or block diagram has to be *seen*,
enable the `pdf-reader` MCP in `opencode.jsonc` (it is disabled by default), render
the page or region, then disable it again. Do not leave it enabled for text lookups.

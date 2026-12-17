# Datasheet corpus

The extracted Cyclone V HPS TRM and DE0-Nano-SoC manual chapters live in the
companion repository
[nano-soc-ultrasound-datasheets](https://github.com/iglikrraba/nano-soc-ultrasound-datasheets)
(path layout inside it: `docs/datasheets/cyclone-v-trm/` and
`docs/datasheets/de0-nano-soc-manual/`, including `registers.tsv` and
`address-map.tsv`).

Kept in this repository:

- `extract.py` — regenerates the corpus from the vendor PDFs (which stay in
  the gitignored `data/pdfs/` folder; they are never committed)
- the citation convention: chapter file + printed page number, e.g.
  `cyclone-v-trm/09-cortex-a9-microprocessor-unit-subsystem.md p.10-72`

Run the extractor locally when you need the corpus; do not commit the
generated chapters here.

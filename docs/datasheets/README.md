# Datasheet corpus

The extracted Cyclone V HPS TRM and DE0-Nano-SoC manual chapters are
**generated locally and not published to GitHub** — the vendor PDFs are not
redistributed, and 12 MB of extracted text would drown the engineering
content of this repository. What is kept here is the generator and the
citation convention:

- `extract.py` — converts the vendor PDFs (in the gitignored `data/pdfs/`)
  into greppable Markdown chapters under `docs/datasheets/cyclone-v-trm/`
  and `docs/datasheets/de0-nano-soc-manual/`, plus `registers.tsv` and
  `address-map.tsv` indexes
- citations everywhere in this repository use printed page numbers in the
  form `cyclone-v-trm/<chapter>.md p.<printed page>`

To regenerate the corpus on your own checkout:

```sh
mkdir -p data/pdfs   # place the vendor PDFs there (cv_5v4.pdf, DE0-Nano-SoC manual)
python3 docs/datasheets/extract.py
```

The generated chapters are local working material; they are not committed.

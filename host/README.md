# host/ — Phase 0 Python

Reference models, dataset reader and probe emulator. The fabric is the implementation
of record; this package exists to *prove* the fabric before it exists, and to have a
ground truth afterwards.

## Environment

One `uv` environment at the repository root, shared with cocotb:

```sh
uv sync                 # .venv from pyproject.toml + uv.lock
uv run pytest           # host/tests
uv run make -C sim/smoke
```

Never `pip install` into the system interpreter (PEP 668). `uv.lock` is committed; the
`.venv` is not.

## Modules (as they land)

| Module | Purpose |
| --- | --- |
| `inspect_picmus.py` | Dataset key/shape dump, `t0_delays` model check, delay-sign verification |
| `ref_fp64.py` | float64 delay-and-sum + compounding, the ground truth |
| `ref_fixed.py` | bit-exact mirror of the fabric Q formats, for vectors |
| `dataset.py` | `tue-carotid` HDF5 reader, `(n_ax, n_el)` int16 |
| `probe.py` | MTU-1500 UDP probe emulator feeding the HPS receiver |
| `plot.py` | B-mode and envelope plots for review, `Agg` only |

## Datasets

`zea` (0.1.9) resolves on Python 3.13, but `uv pip install --dry-run zea` pulls
**56 packages**, including `keras`, `scikit-image` and `scikit-learn`. We need none of
them to read an HDF5 file, so `zea` is **not** a dependency: datasets are read with
`h5py`, which is.

Keep data out of git — `*.h5`, `*.hdf5`, `*.npy` and `data/` are already ignored.

PICMUS experimental RF (the delay-sign verification set) is fetched to
`data/picmus/contrast_speckle_expe_dataset_rf.hdf5` from
`https://huggingface.co/datasets/zeahub/picmus` (106 MB, `curl -L`). It is
Blosc-compressed (filter 32001), so reading it needs the filter plugin. Do not add it to
`pyproject.toml`; use the ephemeral overlay:

```sh
uv run --with hdf5plugin python -m host.inspect_picmus
```

## Conventions

- Every array carries its units and axis order in the docstring; `(n_ax, n_el)` means
  depth-first, as stored.
- A reference model is only useful if it states the exact Q format it emulates
  (`docs/architecture/cpcw-datapath.md`).
- Float64 first, fixed-point second, RTL third. A mismatch is investigated in that order.

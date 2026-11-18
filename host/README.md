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

## Modules

| Module | Purpose |
| --- | --- |
| `dataset.py` | `zea` HDF5 reader (PICMUS + `tue-carotid`): geometry, angles, `t0_delays`, RF cube |
| `inspect_picmus.py` | dataset dump, `t0_delays` model check, transmit-sign and time-base tests |
| `ref_fp64.py` | float64 delay-and-sum + compounding, the ground truth, and CNR/gCNR metrology |
| `ref_fixed.py` | integer-only mirror of the fabric datapath (Q formats, ring window, Hilbert, log LUT) + cocotb vectors |
| `probe.py` | MTU-1500 UDP probe emulator, frame pacer and reference receiver/reassembler |
| `plot.py` | B-mode and envelope plots for review, `Agg` only *(next)* |

Shipped and measured:

```sh
uv run python -m host.inspect_picmus    # host/out/picmus_sign_test.png   (~45 s)
uv run python -m host.ref_fp64          # host/out/picmus_ref_fp64.png    (~30 s)
uv run python -m host.ref_fixed         # host/out/picmus_fp64_vs_fixed.png (~15 s)
uv run python -m host.ref_fixed --vectors   # host/out/vectors/ for cocotb
uv run python -m host.probe --self-test --angles 5   # loopback a PICMUS frame
uv run pytest                           # host/tests, 80 tests          (~2 min)
```

`ref_fixed` is the specification of record for the Q formats and is judged against
`ref_fp64`; the RTL is judged against `ref_fixed`. Parity on PICMUS 192 × 768
(5–35 mm, `dz` 39.06 µm): 47.5 dB display PSNR, 0.9997 Pearson, cyst contrast within
0.05 dB, for `N_pw` 1/3/5 and for all 75 angles. `--vectors` writes deterministic
`.npz` + little-endian `.bin` stage vectors (`isqrt`, `das_lane`, `hilbert_log`) plus a
manifest with formats and SHA-256s, so a cocotb test can compare VHDL bit-for-bit.

## Probe emulator (`host/probe.py`)

The wire format is a fixed 32-byte little-endian header + a byte range of the angle's
sample-major `(n_ax, n_el)` int16 buffer, capped at 1,472 B payload (MTU 1500, no jumbo
frames). 458,752 B per 1,792-sample angle is **312 datagrams**, 1,560 per 5-angle
frame; the whole packet table is in the module docstring. `Q2.21` `cosθ`/`sinθ` ride in
every datagram, so a lost packet never loses the angle coefficients.

* `FramePacer` schedules **angle slots** at 15.73 ms — 25.17 M sample-channels / 1.6 G/s
  — so a frame is `N_pw` slots and 63.6 / 21.2 / 12.7 FPS at `N_pw` = 1 / 3 / 5 is
  derived, not assumed. Deadlines are absolute `t0 + slot·period`; the last 200 µs of
  each wait is a spin, the rest `time.sleep`.
* `ProbeReceiver` reassembles by **coverage**: merged byte spans must reach
  `n_ax·n_el·2`, and a gap is reported as a byte range. A sequence counter cannot be
  trusted after a wrap, a duplicate is counted, and a reversed stream still reassembles.
* `uv run python -m host.probe --self-test` sends one frame to 127.0.0.1 and prints the
  datagram count, jitter and whether it came back bit-identical.

The Python receiver costs ~70 µs per datagram (~15k/s), so a loopback run cannot hold a
15.73 ms slot while a 5-angle frame needs ~20k/s; `send_frame(burst=…, burst_gap_s=…)`
throttles it in the tests, and the tests state that explicitly. The HPS receiver is
`recvmmsg()` over a preallocated batch and is the design point.


## Datasets

`zea` (0.1.9) resolves on Python 3.13, but `uv pip install --dry-run zea` pulls
**56 packages**, including `keras`, `scikit-image` and `scikit-learn`. We need none of
them to read an HDF5 file, so `zea` is **not** a dependency: `host/dataset.py` reads the
on-disk layout with `h5py`.

`hdf5plugin` **is** a dependency: the zea exports are Blosc-compressed (HDF5 filter
32001) and plain `h5py` fails with "can't open directory (/usr/local/lib/plugin)".
`uv sync` registers the filter; no `--with hdf5plugin` overlay is needed.

Keep data out of git — `*.h5`, `*.hdf5`, `*.npy` and `data/` are already ignored.

PICMUS experimental RF (the convention oracle) is fetched to
`data/picmus/contrast_speckle_expe_dataset_rf.hdf5` from
`https://huggingface.co/datasets/zeahub/picmus` (106 MB, `curl -L`).

Two conventions were settled against it and are locked in
`docs/architecture/cpcw-datapath.md`: the transmit delay is an **arrival time**
(`+(x_p sinθ + z_p cosθ)/c`), and the RF record starts at the **wavefront crossing
z = 0**, so `initial_times` is *not* added to the delay.

## Conventions

- Every array carries its units and axis order in the docstring; `(n_ax, n_el)` means
  depth-first, as stored.
- A reference model is only useful if it states the exact Q format it emulates
  (`docs/architecture/cpcw-datapath.md`).
- Float64 first, fixed-point second, RTL third. A mismatch is investigated in that order.

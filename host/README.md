# host/ — reference models and live tools

Reference models, dataset reader, probe emulator and the bench tools. The fabric is
the implementation of record; this package exists to *prove* the fabric before it
existed, and to have a ground truth afterwards. One C file lives here too — the
full-rate RF sender — because CPython cannot pace a 5-angle frame at 10.53 FPS.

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
| `dataset.py` | `zea` HDF5 reader (PICMUS + `tue-carotid`): geometry, angles, `t0_delays`, RF cube, and the plane-wave filter for mixed focused/PW captures |
| `inspect_picmus.py` | dataset dump, `t0_delays` model check, transmit-sign and time-base tests |
| `carotid.py` | in-vivo check on `tue-carotid`: 149-event split, delay law, ring window, `ref_fixed` vs `ref_fp64` |
| `ref_fp64.py` | float64 delay-and-sum + compounding, the ground truth, and CNR/gCNR metrology |
| `ref_fixed.py` | integer-only mirror of the fabric datapath (Q formats, ring window, Hilbert, log LUT) + cocotb vectors |
| `probe.py` | MTU-1500 UDP probe emulator, frame pacer and reference receiver/reassembler |
| `replay.py` | stream chirp or `tue-carotid` RF into the board's ingest, paced, with the matching control packet. `--align-t0` (default) re-references each carotid angle to the fabric's delay model; `--no-align-t0` reproduces the legacy byte stream |
| `view.py` | live B-mode viewer (threaded reader, 1:1 mm, walls + ROI, Save PNG); `--no-gui` HUD |
| `capture.py` | capture + gate: no `STALE_RF` after the first fresh frame (any at all under the ADR-0004 arm gate), then either one stale frame (legacy driver) or only the already-armed in-flight frames (gate); CRC ok, `drops == 0` on every frame after the first, distinct chirp/carotid histograms, archived PNGs |
| `check_ref.py` | live FPGA-vs-`ref_fixed` parity: max/mean LSB, PSNR, Pearson, diff PNG |
| `arm_gate_signoff.py` | ADR-0004 live sign-off: gate active, no `STALE_RF`, no frame carrying `drops` after the first, no CRC errors or `frames_missed` delta, frame rate vs the locked paced 55.56/18.52/10.53, quiet after the sender stops, and `check_ref` parity at 0 LSB |
| `rf_send.c` | full-rate UDP RF sender in C (`make -C host`); same `us::RfPktHdr` wire format as `probe.py`, so N_pw 3/5 are fabric-limited, not interpreter-limited |
| `wall_tracker_check.py` | run the real `sw/core1/wall_tracker.c` over real carotid Q28.4 `ACC` |
| `plot.py` | B-mode and envelope plots for review, `Agg` only *(next)* |

Shipped and measured:

```sh
uv run python -m host.inspect_picmus    # host/out/picmus_sign_test.png   (~45 s)
uv run python -m host.ref_fp64          # host/out/picmus_ref_fp64.png    (~30 s)
uv run python -m host.ref_fixed         # host/out/picmus_fp64_vs_fixed.png (~15 s)
uv run python -m host.carotid           # host/out/carotid_fp64_vs_fixed.png (~40 s)
uv run python -m host.ref_fixed --vectors   # host/out/vectors/ for cocotb
uv run python -m host.probe --self-test --angles 5   # loopback a carotid frame
make -C host                            # build host/rf_send (C)
uv run python -m host.arm_gate_signoff --self-test   # assertions only, no board
uv run pytest                           # host/tests, all green          (~3 min)
```

Live board (one TCP client at a time; run sequentially):

```sh
uv run python -m host.view --host 192.168.10.2 --n-pw 3 --show-roi
uv run python -m host.replay --source carotid --n-pw 5 --loop
uv run python -m host.capture --suite --outdir host/out
uv run python -m host.check_ref --source carotid --n-pw 1
uv run python -m host.arm_gate_signoff --host 192.168.10.2   # ADR-0004, 10 min/mode
uv run python -m host.wall_tracker_check --frames 0-29 --n-pw 1,3,5
```

`ref_fixed` is the specification of record for the Q formats and is judged against
`ref_fp64`; the RTL is judged against `ref_fixed`. Parity on PICMUS 192 × 768
(5–35 mm, `dz` 39.06 µm): 47.5 dB display PSNR, 0.9997 Pearson, cyst contrast within
0.05 dB, for `N_pw` 1/3/5 and for all 75 angles. `--vectors` writes deterministic
`.npz` + little-endian `.bin` stage vectors (`isqrt`, `das_lane`, `hilbert_log`) plus a
manifest with formats and SHA-256s, so a cocotb test can compare VHDL bit-for-bit.

## Probe emulator (`host/probe.py`)

The wire format is **`us::RfPktHdr` from `sw/hps/app/udp_ingest.hpp`**, mirrored byte
for byte: a 32-byte **network-order** header (`'USRF'`, version, flags, `frame_seq`,
`angle`, `n_pw`, `pkt_index`, `pkt_count`, `payload_len`, `byte_offset`, `n_ax`,
`n_el`) plus a 1,440-byte byte range of the angle's sample-major int16 buffer. 32 +
1,440 = 1,472 B of UDP payload on a 1,500-byte MTU, so one 1,792-sample angle is
**319 datagrams**, 1,595 per 5-angle frame, the last datagram 832 B. The Q2.21
`cosθ`/`sinθ` pair is *not* in the datagram: the driver programs the per-angle CSR.

`host/tests/test_probe.py` treats the C++ header as the contract: it compiles a
translation unit against the real header and compares `sizeof`, every `offsetof` and
every constant, then builds `udp_ingest` and streams real quantised frames into it.

* `FramePacer` schedules **angle slots** at 15.73 ms by default — 25.17 M
  sample-channels / 1.6 G/s, the raw DAS compute floor, i.e. 63.6 / 21.2 / 12.7 FPS.
  Every live tool overrides that with `probe.silicon_angle_period_ns`: the locked
  **18.0 / 18.0 / 19.0 ms** per-angle slot = 55.56 / 18.52 / 10.53 FPS at
  `N_pw` = 1 / 3 / 5, which is what the deployed bitstream sustains with DDR3
  compounding (free-running 57.5 / 19.34 / 11.19). Deadlines are absolute on
  `time.perf_counter_ns()`
  (`t0 + slot·period`); the last 200 µs of each wait is a spin, the rest `time.sleep`.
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

`tue-carotid` (the target, in vivo) is fetched to
`data/tue_carotid/7_long_bifur_R_0000.hdf5` (4.4 GB, right carotid longitudinal
bifurcation). It is **not** a single-acquisition file: 149 transmit events per frame,
128 focused at 19.7 mm plus 21 plane waves at 0° … ±18°. `open_zea` filters on
`focus_distances` (`tx="auto"` keeps the plane waves when a track mixes the two), and
its `t0_delays` are leading-edge referenced, so a per-angle constant rides along that
is deliberately not applied. Both facts are measured, not assumed, by
`uv run python -m host.carotid`.

Two conventions were settled against PICMUS and are locked in
`docs/architecture/cpcw-datapath.md`: the transmit delay is an **arrival time**
(`+(x_p sinθ + z_p cosθ)/c`), and the RF record starts at the **wavefront crossing
z = 0**, so `initial_times` is *not* added to the delay. The in-vivo file agrees: with
`−x` the image collapses into transmit streaks and 11 % of taps clip.

## Conventions

- Every array carries its units and axis order in the docstring; `(n_ax, n_el)` means
  depth-first, as stored.
- A reference model is only useful if it states the exact Q format it emulates
  (`docs/architecture/cpcw-datapath.md`).
- Float64 first, fixed-point second, RTL third. A mismatch is investigated in that order.

"""Inspect a zea-format PICMUS HDF5 and settle its two convention questions.

PICMUS is a *verification* dataset, not the pipeline target (that is `tue-carotid`):
Verasonics L11-4v, 5.208 MHz, 75 plane waves, float32 RF. It is used here because it
is small, public, and has two anechoic cysts at known depths, so a wrong delay sign
or a wrong RF time base is a visible smear instead of a subtle contrast loss.

Run:

    uv run python -m host.inspect_picmus [path.hdf5]

Checks performed:
  1. keys, shapes, dtypes;
  2. `t0_delays[a, e] == initial_times[a] + x_e * sin(theta_a) / c` (exact fit);
  3. transmit-delay sign: `+(x_p sinθ + z_p cosθ)/c` vs its negation;
  4. RF time base: `delay_offset = +initial_times[a]`, `0`, `-initial_times[a]`,
     scored by anechoic-cyst CNR / gCNR and mean coherent envelope.

Measured on this file (2026-11-18): the two cysts sit at z = 15.2 mm and z = 42.9 mm
on the centre line, with a -6 dB radius of 2.4 mm. The `+` sign and a zero offset
win by a wide margin; see `docs/architecture/cpcw-datapath.md`.

Output PNG goes to `host/out/` (gitignored).
"""

from __future__ import annotations

import sys
from pathlib import Path

import numpy as np

from host.dataset import open_zea
from host.ref_fp64 import (
    PICMUS,
    BeamformConfig,
    Grid,
    analytic_channels,
    beamform,
    envelope_db,
    picmus_metrics,
)


def describe(path: Path) -> None:
    import h5py

    with h5py.File(path, "r") as f:
        print(f"file: {f.filename}")
        for attr, value in f.attrs.items():
            print(f"  @{attr} = {str(value)[:70]}")
        print("\nkeys:")
        f.visititems(
            lambda name, obj: print(
                f"  {'DSET' if hasattr(obj, 'shape') else 'GRP '} {name:58s}"
                + (f" {obj.shape} {obj.dtype}" if hasattr(obj, "shape") else "")
            )
        )


def report_geometry(ds) -> None:
    print("\ngeometry:")
    print(f"  probe {ds.probe}  fs {ds.fs / 1e6:.3f} MHz  fc {ds.fc / 1e6:.3f} MHz  c {ds.c}")
    print(f"  elements {ds.n_el}  x [{ds.element_x[0] * 1e3:+.2f}, "
          f"{ds.element_x[-1] * 1e3:+.2f}] mm  pitch {ds.pitch * 1e3:.4f} mm")
    print(f"  angles {ds.n_ang}  theta [{np.degrees(ds.angles.min()):+.2f}, "
          f"{np.degrees(ds.angles.max()):+.2f}] deg")
    print(f"  samples {ds.n_ax}  record {ds.duration * 1e6:.1f} us  "
          f"depth {ds.max_depth * 1e3:.1f} mm  dtype {ds.samples.dtype}")


def check_t0(ds) -> None:
    """t0 must be a pure arrival-time field: init[a] + x_e sin(theta_a)/c."""
    pred = ds.initial_times[:, None] + ds.element_x[None, :] * np.sin(ds.angles)[:, None] / ds.c
    resid = np.abs(pred - ds.t0_delays).max()
    half = np.abs(ds.element_x).max()
    init_pred = half * np.abs(np.sin(ds.angles)) / ds.c
    init_resid = np.abs(init_pred - ds.initial_times).max()
    print("\nt0_delays model t0 = initial_times + x*sin(theta)/c:")
    print(f"  max residual {resid * 1e9:.6f} ns over {ds.t0_delays.shape}")
    print(f"  initial_times = (L/2)|sin theta|/c, max residual {init_resid * 1e9:.6f} ns")
    print(f"  range {ds.t0_delays.min() * 1e6:.3f} .. {ds.t0_delays.max() * 1e6:.3f} us")
    if resid > 1e-9 or init_resid > 1e-9:
        raise SystemExit("t0_delays does not follow the expected arrival-time model")


def check_tx_sign(ds, grid: Grid, analytic) -> dict:
    """+1 = arrival time (correct), -1 = compensation (foil)."""
    print("\ntransmit sign:")
    imgs = {}
    for sign in (+1, -1):
        stats: dict = {}
        cfg = BeamformConfig(tx_sign=sign)
        img = beamform(ds, grid, cfg=cfg, analytic=analytic, stats=stats)
        imgs[sign] = np.abs(img)
        v = imgs[sign] / imgs[sign].mean()
        print(f"  {sign:+d}: mean {imgs[sign].mean():10.3f}  speckle contrast {v.std():.3f}  "
              f"p99/p50 {np.percentile(imgs[sign], 99) / np.percentile(imgs[sign], 50):7.2f}")
    ratio = np.median(imgs[+1] / imgs[-1])
    print(f"  +1/-1 median ratio {ratio:.3f}  (a correct reconstruction is brighter)")
    return imgs


def check_offset(ds, grid: Grid, analytic) -> list[dict]:
    """Three-way test: is sample 0 the TX trigger (+init), z=0 (0), or -init?"""
    init = np.asarray(ds.initial_times)
    modes = (
        ("+initial_times", init),
        ("0 (adopted)", None),
        ("-initial_times", -init),
    )
    rows = []
    for label, off in modes:
        cfg = BeamformConfig(offset="zero" if off is None else off)
        env = np.abs(beamform(ds, grid, cfg=cfg, analytic=analytic))
        rows.append({"mode": label, "env": env, "metrics": picmus_metrics(env, grid)})

    ref = rows[1]["env"].mean()
    print("\nRF time base (75 angles, coherently compounded):")
    for r in rows:
        print(f"  {r['mode']:15s} mean_env {r['env'].mean() / ref:6.3f}x  "
              f"speckle_snr {r['env'].mean() / r['env'].std():5.2f}  "
              + "  ".join(
                  f"c{i}: CNR {m['cnr_db']:6.2f} dB gCNR {m['gcnr']:.3f} "
                  f"contrast {m['contrast_db']:6.2f} dB"
                  for i, m in enumerate(r["metrics"])
              ))
    best = max(rows, key=lambda r: np.mean([m["gcnr"] for m in r["metrics"]]))
    print(f"  winner by mean gCNR: {best['mode']}")
    if best["mode"] != "0 (adopted)":
        raise SystemExit("unexpected winner: re-check the delay law or the geometry")
    return rows


def main(argv: list[str]) -> int:
    path = Path(argv[1]) if len(argv) > 1 else PICMUS
    if not path.exists():
        raise SystemExit(f"not found: {path}\nsee host/README.md for the download URL")

    describe(path)
    ds = open_zea(path)
    report_geometry(ds)
    check_t0(ds)
    for note in ds.notes:
        print(f"  note: {note}")

    analytic = analytic_channels(ds)

    # Whole-image grid for the sign test.
    sign_grid = Grid.from_roi(
        ds.element_x.min() * 1e3, ds.element_x.max() * 1e3, 96,
        6.0, min(52.0, ds.max_depth * 1e3 - 2.0), 192,
    )
    sign_imgs = check_tx_sign(ds, sign_grid, analytic)

    # Cyst-centred grid for the time-base test: both cysts plus background.
    cyst_grid = Grid.from_roi(-8.0, 8.0, 97, 10.0, 48.0, 191)
    rows = check_offset(ds, cyst_grid, analytic)

    import matplotlib

    matplotlib.use("Agg")
    import matplotlib.pyplot as plt

    out = Path("host/out/picmus_sign_test.png")
    out.parent.mkdir(parents=True, exist_ok=True)
    fig, axs = plt.subplots(1, 3, figsize=(16, 6))
    extent = [sign_grid.z[0] * 1e3, sign_grid.z[-1] * 1e3,
              sign_grid.x[0] * 1e3, sign_grid.x[-1] * 1e3]
    for ax, sign, label in (
        (axs[0], +1, "t0 as arrival"),
        (axs[1], -1, "t0 as compensation"),
    ):
        ax.imshow(envelope_db(sign_imgs[sign]), cmap="gray", vmin=-60, vmax=0,
                  extent=extent, aspect="equal")
        ax.set_title(label)
        ax.set_xlabel("z [mm]")
        ax.set_ylabel("x [mm]")
    axs[0].set_xlim(5, 55)

    labels = [r["mode"] for r in rows]
    width = 0.8 / len(labels)
    for k, r in enumerate(rows):
        axs[2].bar(np.arange(2) + k * width, [m["gcnr"] for m in r["metrics"]],
                   width, label=labels[k])
    axs[2].set_xticks(np.arange(2) + width * (len(labels) - 1) / 2)
    axs[2].set_xticklabels([f"cyst {i}" for i in range(2)])
    axs[2].set_ylabel("gCNR")
    axs[2].set_ylim(0, 1)
    axs[2].set_title("RF time base: gCNR (higher is better)")
    axs[2].legend(loc="lower left")
    fig.tight_layout()
    fig.savefig(out, dpi=110)
    print(f"\nwrote {out}")
    print("expect: two anechoic cysts (z = 15.2 and 42.9 mm) with the + sign, "
          "streaks with -, and gCNR > 0.9 only for the zero offset")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv))

"""Inspect a zea-format PICMUS HDF5 and verify the delay-law sign convention.

PICMUS is a *verification* dataset, not the pipeline target (that is `tue-carotid`):
Verasonics L11-4v, 5.208 MHz, 75 plane waves, float32 RF. It is used here because it
is small, public, and has anechoic cysts at a known depth, so a wrong delay sign is
visible as a smear instead of a subtle contrast loss.

Run with the Blosc filter available, without adding it to the project dependencies:

    uv run --with hdf5plugin python -m host.inspect_picmus [path.hdf5]

Checks performed:
  1. keys, shapes, dtypes;
  2. `t0_delays[a, e] == initial_times[a] + x_e * sin(theta_a) / c` (exact fit);
  3. beamform a coarse grid with both transmit-delay signs and score them.

Output PNG goes to `host/out/` (gitignored).
"""

from __future__ import annotations

import sys
from pathlib import Path

import numpy as np

DEFAULT = Path("data/picmus/contrast_speckle_expe_dataset_rf.hdf5")


def open_h5(path: Path):
    import h5py

    try:
        import hdf5plugin  # noqa: F401  (registers filter 32001 = Blosc)
    except ImportError:
        raise SystemExit(
            "this file is Blosc-compressed; run as\n"
            "    uv run --with hdf5plugin python -m host.inspect_picmus"
        )
    return h5py.File(path, "r")


def describe(f) -> None:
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


def geometry(f) -> dict:
    g = lambda p: f[p][()]
    scan = "tracks/track_0/scan/"
    d = {
        "fs": float(g(scan + "sampling_frequency")),
        "fc": float(g(scan + "center_frequency")),
        "c": float(g(scan + "sound_speed")),
        "x": g("probe/probe_geometry")[:, 0].astype(np.float64),
        "theta": g(scan + "polar_angles").astype(np.float64),
        "t0": g(scan + "t0_delays").astype(np.float64),
        "init": g(scan + "initial_times").astype(np.float64),
        "probe": g("probe/name").decode(),
    }
    print("\ngeometry:")
    print(f"  probe {d['probe']}  fs {d['fs']/1e6:.3f} MHz  fc {d['fc']/1e6:.3f} MHz  c {d['c']}")
    print(f"  elements {d['x'].size}  x [{d['x'][0]*1e3:+.2f}, {d['x'][-1]*1e3:+.2f}] mm  "
          f"pitch {np.diff(d['x']).mean()*1e3:.4f} mm")
    print(f"  angles {d['theta'].size}  theta [{np.degrees(d['theta'].min()):+.2f}, "
          f"{np.degrees(d['theta'].max()):+.2f}] deg")
    return d


def check_t0(d: dict) -> None:
    """t0 must be a pure arrival-time field: init[a] + x_e sin(theta_a)/c."""
    pred = d["init"][:, None] + d["x"][None, :] * np.sin(d["theta"])[:, None] / d["c"]
    resid = np.abs(pred - d["t0"]).max()
    half = np.abs(d["x"]).max()
    init_pred = half * np.abs(np.sin(d["theta"])) / d["c"]
    init_resid = np.abs(init_pred - d["init"]).max()
    print("\nt0_delays model t0 = initial_times + x*sin(theta)/c:")
    print(f"  max residual {resid*1e9:.6f} ns over {d['t0'].shape}")
    print(f"  initial_times = (L/2)|sin theta|/c, max residual {init_resid*1e9:.6f} ns")
    print(f"  range {d['t0'].min()*1e6:.3f} .. {d['t0'].max()*1e6:.3f} us")
    if resid > 1e-9 or init_resid > 1e-9:
        raise SystemExit("t0_delays does not follow the expected arrival-time model")


def beamform(rf: np.ndarray, d: dict, sign: int, angles, nx=96, nz=192):
    from scipy.signal import hilbert

    # Flatten the ~1/n^2 TGC decay so both images are displayed on equal terms.
    n = np.arange(rf.shape[1], dtype=np.float32)
    gain = ((n + 40.0) / 40.0) ** 2
    ana = hilbert(rf * gain[None, :, None], axis=1).astype(np.complex64)

    x, c, fs = d["x"], d["c"], d["fs"]
    X = np.linspace(x[0], x[-1], nx)
    Z = np.linspace(0.005, 0.060, nz)
    XP, ZP = np.meshgrid(X, Z, indexing="ij")
    xp, zp = XP.ravel(), ZP.ravel()

    rx = np.sqrt((xp[:, None] - x[None, :]) ** 2 + zp[:, None] ** 2) / c
    acc = np.zeros(xp.size, dtype=np.complex64)
    for a in angles:
        tx = sign * (xp * np.sin(d["theta"][a]) + zp * np.cos(d["theta"][a])) / c
        idx = np.clip(np.rint((rx + tx[:, None]) * fs).astype(np.int32), 0, rf.shape[1] - 1)
        acc += ana[a][idx, np.arange(x.size)[None, :]].sum(axis=1)
    return np.abs(acc).reshape(XP.shape), X, Z


def main(argv: list[str]) -> int:
    path = Path(argv[1]) if len(argv) > 1 else DEFAULT
    if not path.exists():
        raise SystemExit(f"not found: {path}\nsee docs/journal/2026-11-18.md for the URL")

    import matplotlib

    matplotlib.use("Agg")
    import matplotlib.pyplot as plt

    with open_h5(path) as f:
        describe(f)
        d = geometry(f)
        check_t0(d)
        rf = f["tracks/track_0/data/raw_data"][0, :, :, :, 0].astype(np.float32)

    angles = list(range(rf.shape[0]))
    print(f"\nraw_data {rf.shape} float32  ({rf.nbytes/1e6:.0f} MB as loaded)")

    imgs, axes = {}, {}
    for sign, label in ((+1, "t0 = arrival (+x sin/c)"), (-1, "t0 = compensation")):
        imgs[sign], X, Z = beamform(rf, d, sign, angles)
        v = imgs[sign] / imgs[sign].mean()
        print(f"  {label:26s} mean {imgs[sign].mean():10.3f}  speckle contrast {v.std():.3f}  "
              f"p99/p50 {np.percentile(imgs[sign], 99) / np.percentile(imgs[sign], 50):7.2f}")

    ratio = imgs[+1] / imgs[-1]
    print(f"  correct/wrong median ratio {np.median(ratio):.3f}")
    # A correct reconstruction keeps speckle contrast near the single-angle value and
    # resolves the anechoic cysts; the wrong sign collapses into a fan of streaks.

    out = Path("host/out/picmus_sign_test.png")
    out.parent.mkdir(parents=True, exist_ok=True)
    fig, axs = plt.subplots(1, 3, figsize=(15, 6))
    extent = [X[0] * 1e3, X[-1] * 1e3, Z[-1] * 1e3, Z[0] * 1e3]
    for ax, (sign, label) in zip(axs[:2], ((+1, "t0 as arrival"), (-1, "t0 as compensation"))):
        ax.imshow(20 * np.log10(imgs[sign] / imgs[sign].max() + 1e-3),
                  cmap="gray", vmin=-40, vmax=0, extent=extent, aspect="auto")
        ax.set_title(label)
        ax.set_xlabel("x [mm]")
        ax.set_ylabel("z [mm]")
    axs[2].imshow(20 * np.log10(ratio + 1e-6), cmap="bwr", vmin=-20, vmax=20,
                  extent=extent, aspect="auto")
    axs[2].set_title("+1 / -1 [dB]")
    plt.tight_layout()
    plt.savefig(out, dpi=110)
    print(f"\nwrote {out}")
    print("expect: two anechoic cysts near z = 30 mm with the +1 sign, streaks with -1")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv))

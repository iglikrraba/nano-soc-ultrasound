"""Verify the fabric's assumptions on the real *in-vivo* ``tue-carotid`` capture.

`tue-carotid` is the first acquired dataset that is neither a phantom nor a
simulation: ``7_long_bifur_R_0000.hdf5`` is a right-carotid longitudinal
bifurcation from a ``verasonics_l11_5v`` linear probe. It is also the file that
disagrees with every single-acquisition export in two ways, and both are checked
here before anything is believed:

1. **149 transmit events, not 75 or 1.** 128 are focused at 19.7 mm; 21 are plane
   waves at 0° … ±18° in 1.8° steps. ``focus_distances`` is the discriminator
   (``0``/``+inf`` = plane wave), ``host/dataset.py`` filters on it.
2. **``t0_delays`` are leading-edge referenced.** Every row is offset so the
   earliest element fires at 0, which for a plane wave costs a per-angle constant
   of 0 … 3.18 µs. Delay *differences* still match ``x·sinθ/c`` to 0.02 sample, so
   the constant is harmless — and it is **not** applied. The offset would move the
   image by up to 2.5 mm per angle and destroy compounding.

What is then measured on a real frame (frame 0, 21 plane waves, 1,792-sample slice):

* the record is 2,176 samples (69.6 µs, 53.6 mm) and the fabric slice is 1,792
  (57.3 µs, 44.2 mm); the 5–35 mm ROI keeps its 9.15 mm ring-window tail;
* the 128-row depth slab spans **450 of 510** ring samples at 31.25 MHz with the
  ±18° tilt included, and a 192-row slab spans 550 and would clip — the measured
  reason the slab is 128 rows;
* ``ref_fixed`` against ``ref_fp64`` on 192 × 768 × ``N_pw`` ∈ {1, 3, 5}.

Command line (writes ``host/out/carotid_fp64_vs_fixed.png``, ~40 s)::

    uv run python -m host.carotid [path.hdf5] [--frame N]
"""

from __future__ import annotations

import sys
import warnings
from pathlib import Path

import numpy as np

from host import ref_fixed as fx
from host import ref_fp64 as fp
from host.dataset import open_zea

CAROTID = Path("data/tue_carotid/7_long_bifur_R_0000.hdf5")
N_AX_SLICE = 1792          # fabric slice; the record itself is 2,176 samples
SLAB_ROWS = 128            # ring refill granularity (ADR-0002 / datapath doc)
RING_SAMPLES = 512         # 256 even + 256 odd, per channel per angle
GRID_X, GRID_Z = 192, 768
Z0, Z1 = 5.0, 35.0         # ratified ROI, mm

__all__ = ["carotid_angles", "main"]


def carotid_angles(ds, degrees=(-16.0, -8.0, 0.0, 8.0, 16.0)) -> list[int]:
    """Indices of the stored angles nearest the requested ones (the parity set).

    ``tue-carotid`` stores 1.8° steps up to ±18°, so these land on −16.2, −7.2, 0,
    +7.2 and +16.2° — the same “nearest stored angle” rule the PICMUS parity test
    uses, so the two are comparable.
    """
    out = []
    for deg in degrees:
        i = int(np.argmin(np.abs(np.degrees(ds.angles) - deg)))
        if i not in out:
            out.append(i)
    return out


def _discriminate_sign(ds, grid, picks) -> list[tuple[str, float, float, float]]:
    """Sharpness and clipping for the four delay-law hypotheses.

    A wrong transmit sign does not merely blur the image: the delay goes negative,
    taps clip at the record start and the frame collapses into transmit streaks
    (mean |∂env/∂z| falls by an order of magnitude, clipped taps go to ~10 %). A
    mean-envelope test would be *fooled* here, because the pile-up is brighter than
    the anatomy — this is why the metric is a sharpness ratio and the clip fraction.
    """
    cases = [
        ("+x, no offset (adopted)", dict(tx_sign=1, offset="zero")),
        ("−x (foil)", dict(tx_sign=-1, offset="zero")),
        ("+x, +initial_times", dict(tx_sign=1, offset="initial_times")),
        ("+x, +t0_centre", dict(tx_sign=1, offset="t0_centre")),
    ]
    rows = []
    for name, kw in cases:
        stats: dict = {}
        cfg = fp.BeamformConfig(analytic="image", normalize=False, **kw)
        with warnings.catch_warnings():
            warnings.simplefilter("ignore")
            img = fp.beamform(ds, grid, angles=picks, cfg=cfg, stats=stats)
        env = np.abs(img)
        sharp = float(np.abs(np.diff(env, axis=1)).mean() / env.mean())
        rows.append((name, sharp, stats["clipped_fraction"], float(env.mean())))
    return rows


def main(argv: list[str]) -> int:
    path = Path(argv[1]) if len(argv) > 1 and not argv[1].startswith("-") else CAROTID
    frame = 0
    if "--frame" in argv:
        frame = int(argv[argv.index("--frame") + 1])
    if not path.exists():
        raise SystemExit(f"not found: {path}\nsee host/README.md for the dataset URL")

    all_ds = open_zea(path, frame=frame, tx="all")
    print(f"{path.name}  frame {frame}")
    print(f"  probe {all_ds.probe}  fs {all_ds.fs / 1e6:.2f} MHz  "
          f"fc {all_ds.fc / 1e6:.4f} MHz  c {all_ds.c:.0f} m/s  "
          f"pitch {all_ds.pitch * 1e6:.0f} µm")
    n_pw = int(all_ds.is_plane_wave.sum())
    n_focus = int(all_ds.is_focused.sum())
    print(f"  raw_data ({all_ds.n_ang}, {all_ds.n_ax}, {all_ds.n_el}) int16: "
          f"{n_focus} focused + {n_pw} plane wave")
    for note in all_ds.notes:
        print(f"  note: {note}")

    pw = all_ds.plane_waves()
    ds = pw.slice_samples(N_AX_SLICE)
    print(f"  plane waves: {ds.n_ang} angles, "
          f"{np.degrees(ds.angles.min()):+.1f}° … {np.degrees(ds.angles.max()):+.1f}°, "
          f"slice {ds.n_ax} of {all_ds.n_ax} samples = {ds.duration * 1e6:.2f} µs "
          f"= {ds.max_depth * 1e3:.2f} mm one-way")

    # -- §1 recorded delay law ------------------------------------------------
    err = ds.t0_model_error()[ds.is_plane_wave]
    raw = ds.t0_model_error(remove_constant=False)[ds.is_plane_wave]
    model = (
        ds.initial_times[:, None]
        + ds.element_x[None, :] * np.sin(ds.angles)[:, None] / ds.c
    )
    offset = (ds.t0_delays - model).mean(axis=1)
    spread = ds.t0_delays.max(axis=1) - ds.t0_delays.min(axis=1)
    print("\n  t0_delays against initial_times + x·sinθ/c:")
    print(f"    max residual after removing the per-angle constant "
          f"{err.max() * 1e12:.2f} ps = {err.max() * ds.fs:.3f} samples")
    print(f"    per-angle constant {offset.min() * 1e6:+.3f} … {offset.max() * 1e6:+.3f} µs "
          f"(leading-edge reference; not applied)")
    print(f"    element spread over one angle {spread.min() * ds.fs:.1f} … "
          f"{spread.max() * ds.fs:.1f} samples — this is the tilt the ring must hold")

    # -- §2 ring window on the real delays ------------------------------------
    grid = fp.Grid.from_roi(
        ds.element_x.min() * 1e3, ds.element_x.max() * 1e3, GRID_X, Z0, Z1, GRID_Z,
    )
    picks = carotid_angles(ds)
    print(f"\n  grid {grid.shape[0]}×{grid.shape[1]}  z {Z0}–{Z1} mm  "
          f"dz {np.mean(np.diff(grid.z)) * 1e6:.2f} µm  "
          f"(λ/4 {ds.c / (4 * ds.fc) * 1e6:.2f} µm at {ds.fc / 1e6:.2f} MHz)")
    print(f"  angles {[round(float(np.degrees(ds.angles[i])), 1) for i in picks]}")
    for rows in (SLAB_ROWS, 192):
        span = fx.theoretical_delay_spans(
            ds, grid, angles=picks, slab_rows=rows)["worst_span"]
        verdict = "fits" if span <= 510 else "OVERFLOWS the 512-sample ring"
        print(f"    {rows:3d}-row slab: {span:6.1f} / 510 samples  {verdict}")

    # -- §3 delay-law discrimination -----------------------------------------
    print("\n  delay-law hypotheses (sharpness = mean|∂env/∂z| / mean env):")
    for name, sharp, clip, mean in _discriminate_sign(ds, grid, picks):
        print(f"    {name:24s} sharpness {sharp:.4f}  clipped {clip:6.2%}  "
              f"mean env {mean:.4g}")

    # -- §4 fp64 vs fixed -----------------------------------------------------
    cfg = fx.FixedConfig()
    fcfg = fp.BeamformConfig(analytic="image", normalize=False, interpolation="linear")
    geo = fx.prepare_geometry(ds, grid, cfg)
    print(f"\n  geometry in {geo.seconds:.1f} s, |r| max {int(geo.r_q6.max())} Q6 "
          f"= {int(geo.r_q6.max()) / 64:.1f} samples (17-bit root: "
          f"{(1 << fx.ROOT_BITS) - 1} max)")
    pad = 8
    results = {}
    for npw in (1, 3, 5):
        sub = [picks[2]] if npw == 1 else (picks[1:4] if npw == 3 else picks)
        fixed = fx.beamform_fixed(ds, grid, angles=sub, cfg=cfg, geometry=geo)
        with warnings.catch_warnings():
            warnings.simplefilter("ignore")
            img64 = fp.beamform(ds, grid, angles=sub, cfg=fcfg) * geo.gain[None, :]
        d64 = np.round(fp.log_compress(np.abs(img64) * 32767.0) * 255.0)
        d_fx = fixed.display.astype(np.float64)
        psnr = fx.psnr_db(d_fx[:, pad:-pad], d64[:, pad:-pad])
        pear = fx.pearson(d_fx[:, pad:-pad], d64[:, pad:-pad])
        results[npw] = fixed
        print(f"  N_pw {npw}: PSNR {psnr:5.2f} dB  Pearson {pear:.4f}  "
              f"ring {fixed.ring.worst_span:3d}/510 (margin "
              f"{fixed.ring.worst_margin:3d})  clipped taps "
              f"{fixed.stats['clipped_taps']}  "
              f"das peak {fixed.stats['das_peak_counts']:+d}")

    # -- figure ---------------------------------------------------------------
    import matplotlib

    matplotlib.use("Agg")
    import matplotlib.pyplot as plt

    fixed5 = results[5]
    with warnings.catch_warnings():
        warnings.simplefilter("ignore")
        img64 = fp.beamform(ds, grid, angles=picks, cfg=fcfg) * geo.gain[None, :]
    d64 = np.round(fp.log_compress(np.abs(img64) * 32767.0) * 255.0)
    d_fx = fixed5.display.astype(np.float64)
    err_img = np.abs(d_fx - d64) * 10.0

    out = Path("host/out/carotid_fp64_vs_fixed.png")
    out.parent.mkdir(parents=True, exist_ok=True)
    fig, ax = plt.subplots(1, 3, figsize=(13.5, 5.2))
    vmin, vmax = float(d64.min()), float(d64.max())
    for a, img, title, lim in (
        (ax[0], d64, "ref_fp64", (vmin, vmax)),
        (ax[1], d_fx, "ref_fixed", (vmin, vmax)),
        (ax[2], err_img, "|error| × 10", (0.0, float(max(err_img.max(), 1.0)))),
    ):
        im = a.pcolormesh(grid.z * 1e3, grid.x * 1e3, img, cmap="gray",
                          vmin=lim[0], vmax=lim[1], shading="auto")
        a.set_title(title)
        a.set_xlabel("z [mm]")
        a.set_ylabel("x [mm]")
        fig.colorbar(im, ax=a)
    fig.suptitle(
        f"tue-carotid frame {frame} · 5 PW angles · ring "
        f"{fixed5.ring.worst_span}/510", fontsize=10)
    fig.tight_layout()
    fig.savefig(out, dpi=120)
    print(f"\n  wrote {out}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv))

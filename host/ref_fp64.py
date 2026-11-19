"""float64 delay-and-sum reference beamformer and image-quality metrology.

This is the ground truth of the project: IEEE-754 float64 delays, continuous
apodisation, and no fixed-point quantisation. ``ref_fixed.py`` (later) mirrors the
fabric's Q formats and is judged against this file, and the RTL is judged against
``ref_fixed``. A disagreement is investigated in that order — float64 first.

Conventions (see ``docs/architecture/cpcw-datapath.md``):

* delay to sample for pixel ``p``, element ``e``, plane-wave angle ``θ``::

      tau = (|p - e| + z_p cosθ + x_p sinθ) / c - offset[a]

* ``offset[a] == 0``. The stored RF time base has sample 0 at the wavefront crossing
  ``z = 0``; ``initial_times[a]`` is the non-negative element firing offset and is
  **not** applied. The three-way test in ``host/inspect_picmus.py`` measures this:
  mean coherent envelope **1.00** at zero offset vs **0.038** / **0.033** with
  ``+initial_times`` / ``−initial_times`` (26× lower), and cyst-0 gCNR **0.983** vs
  **0.355** / **0.427**. Quoting those four numbers matters — an earlier revision of
  this file carried 6.8× and "0.87 vs 0.28", which match no measured row.
* transmit: positive θ travels toward +x.
* dynamic receive aperture: ``|x_p - x_e| <= z_p / (2 F#)``, Hanning weighted.
* envelope: analytic signal along the axial direction, ``|.|``.

Axis order: ``samples`` is ``(n_ang, n_ax, n_el)``; an image is ``(nx, nz)`` with
``x`` fastest. All inputs and outputs are SI (metres, seconds, hertz).

Command line (writes ``host/out/picmus_ref_fp64.png``)::

    uv run python -m host.ref_fp64 [path.hdf5]
"""

from __future__ import annotations

import sys
import time
import warnings
from dataclasses import dataclass
from pathlib import Path

import numpy as np

__all__ = [
    "Grid",
    "Cyst",
    "BeamformConfig",
    "beamform",
    "analytic_channels",
    "envelope_db",
    "log_compress",
    "roi_disc",
    "roi_annulus",
    "cnr_db",
    "gcnr",
    "contrast_db",
    "speckle_snr",
    "picmus_metrics",
    "PICMUS_CYSTS",
]

PICMUS = Path("data/picmus/contrast_speckle_expe_dataset_rf.hdf5")


# --------------------------------------------------------------------------- grid
@dataclass(frozen=True)
class Grid:
    """Beamforming grid. ``x`` lateral, ``z`` axial, both metres, both increasing."""

    x: np.ndarray
    z: np.ndarray

    def __post_init__(self) -> None:
        if self.x.ndim != 1 or self.z.ndim != 1:
            raise ValueError("grid axes must be 1-D")
        if self.x.size < 2 or self.z.size < 2:
            raise ValueError("grid needs at least 2 points per axis")
        if np.any(np.diff(self.x) <= 0) or np.any(np.diff(self.z) <= 0):
            raise ValueError("grid axes must be strictly increasing")

    @classmethod
    def from_roi(
        cls,
        x0_mm: float,
        x1_mm: float,
        nx: int,
        z0_mm: float,
        z1_mm: float,
        nz: int,
    ) -> "Grid":
        return cls(
            x=np.linspace(x0_mm * 1e-3, x1_mm * 1e-3, nx),
            z=np.linspace(z0_mm * 1e-3, z1_mm * 1e-3, nz),
        )

    @property
    def shape(self) -> tuple[int, int]:
        return (self.x.size, self.z.size)

    def mesh(self) -> tuple[np.ndarray, np.ndarray]:
        """``(XP, ZP)`` broadcastable to ``(nx, nz)``."""
        return np.meshgrid(self.x, self.z, indexing="ij")

    def flat(self) -> tuple[np.ndarray, np.ndarray]:
        XP, ZP = self.mesh()
        return XP.ravel(), ZP.ravel()


@dataclass(frozen=True)
class Cyst:
    """A circular anechoic region: centre and radius in metres."""

    x: float
    z: float
    r: float


# Measured from the reference image itself (-6 dB extent, so the radius is inflated
# by the elevational slice thickness relative to the physical cyst).
PICMUS_CYSTS = (
    Cyst(0.40e-3, 15.20e-3, 2.40e-3),
    Cyst(0.50e-3, 42.90e-3, 2.42e-3),
)


# ---------------------------------------------------------------------- beamformer
@dataclass(frozen=True)
class BeamformConfig:
    """Beamformer options. Defaults are the reference configuration.

    interpolation
        ``"nearest"`` (crude, for fast exploratory images), ``"linear"`` (2-tap,
        the fabric's interpolator) or ``"cubic"`` (4-tap Catmull-Rom, a=-0.5).
    offset
        ``"zero"`` (correct, verified), ``"initial_times"`` (the rejected
        alternative, kept for regression tests) or an ``(n_ang,)`` array in seconds.
    analytic
        ``"channel"``: Hilbert along depth per channel before DAS (highest
        fidelity). ``"image"``: real DAS, then Hilbert along depth of the
        compounded image (what the fabric does).
    """

    f_number: float | None = 1.5
    apodization: str = "hann"  # "hann" | "boxcar" | "none"
    interpolation: str = "linear"  # "nearest" | "linear" | "cubic"
    normalize: bool = True
    offset: str | np.ndarray = "zero"
    analytic: str = "channel"  # "channel" | "image"
    tx_sign: int = 1  # +1 = arrival-time convention (verified); -1 is the foil
    block: int = 8192

    def __post_init__(self) -> None:
        if self.apodization not in ("hann", "boxcar", "none"):
            raise ValueError(f"unknown apodization {self.apodization!r}")
        if self.interpolation not in ("nearest", "linear", "cubic"):
            raise ValueError(f"unknown interpolation {self.interpolation!r}")
        if self.analytic not in ("channel", "image"):
            raise ValueError(f"unknown analytic mode {self.analytic!r}")
        if self.tx_sign not in (1, -1):
            raise ValueError("tx_sign must be +1 or -1")
        if self.f_number is not None and self.f_number <= 0:
            raise ValueError("f_number must be positive or None")


def analytic_channels(ds, dtype=np.complex64) -> np.ndarray:
    """Hilbert transform along depth for every angle and channel.

    ``(n_ang, n_ax, n_el)`` complex — the per-channel analytic RF used by the
    reference beamformer. This is a copy; it is ~128 MB for PICMUS.
    """
    from scipy.signal import hilbert

    return hilbert(np.asarray(ds.samples, dtype=np.float32), axis=1).astype(dtype)


def _offset_seconds(ds, cfg: BeamformConfig) -> np.ndarray:
    if isinstance(cfg.offset, str):
        if cfg.offset == "zero":
            return np.zeros(ds.n_ang)
        if cfg.offset == "initial_times":
            return np.asarray(ds.initial_times, dtype=np.float64)
        if cfg.offset == "t0_centre":
            return np.asarray(ds.t0_delays[:, ds.n_el // 2], dtype=np.float64)
        raise ValueError(f"unknown offset mode {cfg.offset!r}")
    off = np.asarray(cfg.offset, dtype=np.float64)
    if off.shape != (ds.n_ang,):
        raise ValueError(f"offset array must be ({ds.n_ang},), got {off.shape}")
    return off


def _apod_weights(
    dx: np.ndarray,       # (block, n_el) |x_p - x_e| [m]
    z: np.ndarray,        # (block,) pixel depth [m]
    cfg: BeamformConfig,
) -> np.ndarray:
    if cfg.apodization == "none" or cfg.f_number is None:
        w = np.ones_like(dx)
    else:
        half = z / (2.0 * cfg.f_number)
        inside = dx <= half[:, None]
        if cfg.apodization == "boxcar":
            w = inside.astype(np.float64)
        else:
            w = np.where(inside, 0.5 * (1.0 + np.cos(np.pi * dx / half[:, None])), 0.0)
    if cfg.normalize:
        total = w.sum(axis=1, keepdims=True)
        safe = total > 1e-12
        w = np.where(safe, w / np.where(safe, total, 1.0), 0.0)
        # No element inside the aperture (very shallow pixels): use the nearest one.
        if not np.all(safe):
            nearest = np.argmin(dx, axis=1)
            rows = np.flatnonzero(~safe.ravel())
            w[rows, :] = 0.0
            w[rows, nearest[rows]] = 1.0
    return w.astype(np.float32)


def beamform(
    ds,
    grid: Grid,
    angles=None,
    cfg: BeamformConfig | None = None,
    *,
    analytic: np.ndarray | None = None,
    stats: dict | None = None,
) -> np.ndarray:
    """Delay-and-sum + coherent compounding; returns the complex image ``(nx, nz)``.

    Pass ``analytic=analytic_channels(ds)`` to reuse the Hilbert across several
    calls. ``stats``, if given, is filled with ``clipped_fraction``,
    ``n_angles`` and ``seconds``.
    """
    cfg = cfg or BeamformConfig()
    idx_ang = np.arange(ds.n_ang) if angles is None else np.asarray(angles, dtype=np.intp)
    t_start = time.perf_counter()

    channel_mode = cfg.analytic == "channel"
    if channel_mode:
        src = analytic if analytic is not None else analytic_channels(ds)
    else:
        src = np.asarray(ds.samples, dtype=np.float32)

    offset = _offset_seconds(ds, cfg)[idx_ang]
    xe = np.asarray(ds.element_x, dtype=np.float64)
    c, fs = ds.c, ds.fs
    n_smp = ds.n_ax
    npix = grid.shape[0] * grid.shape[1]
    acc = np.zeros(npix, dtype=np.complex128 if channel_mode else np.float64)
    clipped = 0
    gathered = 0
    el = np.arange(ds.n_el)
    xp_all, zp_all = grid.flat()

    for start in range(0, npix, cfg.block):
        stop = min(start + cfg.block, npix)
        xp = xp_all[start:stop]
        zp = zp_all[start:stop]

        dx = np.abs(xp[:, None] - xe[None, :])
        rx = np.sqrt(dx * dx + (zp * zp)[:, None]) / c
        w = _apod_weights(dx, zp, cfg)

        for ai, a in enumerate(idx_ang):
            th = ds.angles[a]
            tx = cfg.tx_sign * (zp * np.cos(th) + xp * np.sin(th)) / c
            s = (rx + (tx - offset[ai])[:, None]) * fs
            base = np.floor(s)
            frac = (s - base).astype(np.float32)
            n0 = base.astype(np.int64)

            if cfg.interpolation == "nearest":
                n0 = np.rint(s).astype(np.int64)
                frac = np.zeros_like(frac)

            tap_lo = 1 if cfg.interpolation == "cubic" else 0
            tap_hi = 2 if cfg.interpolation == "cubic" else int(cfg.interpolation == "linear")
            clipped += int(((n0 - tap_lo) < 0).sum() + ((n0 + tap_hi) > n_smp - 1).sum())
            gathered += n0.size
            np.clip(n0, 0, n_smp - 1, out=n0)

            field = src[a]
            if cfg.interpolation == "nearest":
                v = field[n0, el[None, :]]
            elif cfg.interpolation == "linear":
                i0 = np.clip(n0 + 1, 0, n_smp - 1)
                v = field[n0, el[None, :]] * (1.0 - frac) + field[i0, el[None, :]] * frac
            else:  # Catmull-Rom, a = -0.5, interpolating between n0 and n0 + 1
                im1 = np.clip(n0 - 1, 0, n_smp - 1)
                i1 = np.clip(n0 + 1, 0, n_smp - 1)
                i2 = np.clip(n0 + 2, 0, n_smp - 1)
                f = frac
                f2, f3 = f * f, f * f * f
                am1 = -0.5 * f3 + f2 - 0.5 * f
                a0 = 1.5 * f3 - 2.5 * f2 + 1.0
                a1 = -1.5 * f3 + 2.0 * f2 + 0.5 * f
                a2 = 0.5 * f3 - 0.5 * f2
                v = (
                    field[im1, el[None, :]] * am1
                    + field[n0, el[None, :]] * a0
                    + field[i1, el[None, :]] * a1
                    + field[i2, el[None, :]] * a2
                )

            acc[start:stop] += (v * w).sum(axis=1)

    acc = acc.reshape(grid.shape)
    if not channel_mode:
        from scipy.signal import hilbert

        acc = hilbert(acc, axis=1)
    else:
        acc = acc.astype(np.complex64)

    if stats is not None:
        stats["clipped_fraction"] = clipped / max(gathered, 1)
        stats["n_angles"] = int(idx_ang.size)
        stats["seconds"] = time.perf_counter() - t_start
    if clipped:
        warnings.warn(
            f"{clipped / max(gathered, 1):.2%} of delay taps fell outside the record; "
            f"the grid reaches beyond the acquired depth",
            RuntimeWarning,
            stacklevel=2,
        )
    return acc


# ----------------------------------------------------------------------- metrology
def roi_disc(grid: Grid, x: float, z: float, r: float) -> np.ndarray:
    XP, ZP = grid.mesh()
    return (XP - x) ** 2 + (ZP - z) ** 2 <= r * r


def roi_annulus(grid: Grid, x: float, z: float, r0: float, r1: float) -> np.ndarray:
    XP, ZP = grid.mesh()
    d2 = (XP - x) ** 2 + (ZP - z) ** 2
    return (d2 >= r0 * r0) & (d2 <= r1 * r1)


def cnr_db(a: np.ndarray, b: np.ndarray) -> float:
    """Contrast-to-noise ratio between two regions, in dB.

    ``20 log10(|mean_b - mean_a| / sqrt(var_a + var_b))`` on amplitudes. Both
    variances sit in the denominator, so a noisier background lowers the score.
    """
    if a.size < 2 or b.size < 2:
        raise ValueError("each region needs at least 2 samples")
    denom = np.sqrt(a.var() + b.var())
    if denom == 0:
        return float("inf")
    return float(20.0 * np.log10(abs(b.mean() - a.mean()) / denom))


def gcnr(a: np.ndarray, b: np.ndarray, bins: int = 128) -> float:
    """Generalised CNR: 1 - histogram overlap, in ``[0, 1]``, scale invariant.

    ``gCNR = 1 - sum_k min(p_a[k], p_b[k])`` with a common bin grid.
    """
    if a.size < 2 or b.size < 2:
        raise ValueError("each region needs at least 2 samples")
    lo = min(a.min(), b.min())
    hi = max(a.max(), b.max())
    if hi == lo:
        return 0.0
    edges = np.linspace(lo, hi, bins + 1)
    pa, _ = np.histogram(a, edges)
    pb, _ = np.histogram(b, edges)
    pa = pa / max(pa.sum(), 1)
    pb = pb / max(pb.sum(), 1)
    return float(1.0 - np.minimum(pa, pb).sum())


def contrast_db(a: np.ndarray, b: np.ndarray) -> float:
    """Mean-amplitude contrast of region ``a`` against region ``b``, in dB."""
    return float(20.0 * np.log10(max(a.mean(), 1e-30) / max(b.mean(), 1e-30)))


def speckle_snr(values: np.ndarray) -> float:
    """Mean / standard deviation of a speckle region (Rayleigh: ~1.91)."""
    return float(values.mean() / max(values.std(), 1e-30))


def envelope_db(env: np.ndarray, dynamic_range_db: float = 60.0) -> np.ndarray:
    """Envelope to decibels relative to its peak, clipped to ``dynamic_range_db``."""
    peak = float(np.max(env))
    if peak <= 0:
        return np.full_like(env, -dynamic_range_db, dtype=np.float64)
    return np.clip(20.0 * np.log10(np.maximum(env, peak * 1e-12) / peak), -dynamic_range_db, 0.0)


def log_compress(env: np.ndarray, dynamic_range_db: float = 60.0) -> np.ndarray:
    """Envelope to ``0..1`` display units over a 60 dB window (0 dB = peak)."""
    db = envelope_db(env, dynamic_range_db)
    return (db + dynamic_range_db) / dynamic_range_db


def picmus_metrics(
    env: np.ndarray,
    grid: Grid,
    cysts=PICMUS_CYSTS,
    *,
    inner: float = 0.5,
    bg_inner: float = 1.4,
    bg_outer: float = 2.5,
) -> list[dict]:
    """CNR / gCNR / contrast for each cyst, using concentric ROIs.

    ``inner`` is a fraction of the measured -6 dB radius; the background is an
    annulus from ``bg_inner`` to ``bg_outer`` radii.
    """
    out = []
    for cyst in cysts:
        inside = roi_disc(grid, cyst.x, cyst.z, cyst.r * inner)
        bg = roi_annulus(grid, cyst.x, cyst.z, cyst.r * bg_inner, cyst.r * bg_outer)
        a, b = env[inside], env[bg]
        out.append(
            {
                "x": cyst.x,
                "z": cyst.z,
                "cnr_db": cnr_db(a, b),
                "gcnr": gcnr(a, b),
                "contrast_db": contrast_db(a, b),
                "speckle_snr": speckle_snr(b),
                "n_in": int(inside.sum()),
                "n_bg": int(bg.sum()),
            }
        )
    return out


# ------------------------------------------------------------------------- command
def main(argv: list[str]) -> int:
    from host.dataset import open_zea

    path = Path(argv[1]) if len(argv) > 1 else PICMUS
    if not path.exists():
        raise SystemExit(f"not found: {path}\nsee host/README.md for the download URL")

    ds = open_zea(path)
    print(f"{path.name}: {ds.probe}  n_ang {ds.n_ang}  n_ax {ds.n_ax}  n_el {ds.n_el}")
    print(f"  fs {ds.fs / 1e6:.3f} MHz  fc {ds.fc / 1e6:.3f} MHz  c {ds.c:.0f} m/s  "
          f"depth {ds.max_depth * 1e3:.1f} mm  angles ±{np.degrees(np.abs(ds.angles).max()):.1f}°")
    for note in ds.notes:
        print(f"  note: {note}")

    grid = Grid.from_roi(
        ds.element_x.min() * 1e3, ds.element_x.max() * 1e3, 192,
        6.0, min(50.0, ds.max_depth * 1e3 - 1.0), 384,
    )
    analytic = analytic_channels(ds)
    stats: dict = {}
    img = beamform(ds, grid, analytic=analytic, stats=stats)
    env = np.abs(img)
    print(f"  beamformed {grid.shape[0]}x{grid.shape[1]} x {ds.n_ang} angles in "
          f"{stats['seconds']:.1f} s, clipped {stats['clipped_fraction']:.3%}")

    metrics = picmus_metrics(env, grid)
    for i, m in enumerate(metrics):
        print(f"  cyst{i} ({m['x'] * 1e3:+.2f}, {m['z'] * 1e3:5.2f}) mm  "
              f"CNR {m['cnr_db']:6.2f} dB  gCNR {m['gcnr']:.3f}  "
              f"contrast {m['contrast_db']:6.2f} dB  bg speckle SNR {m['speckle_snr']:.2f}")

    import matplotlib

    matplotlib.use("Agg")
    import matplotlib.pyplot as plt

    out = Path("host/out/picmus_ref_fp64.png")
    out.parent.mkdir(parents=True, exist_ok=True)
    fig, ax = plt.subplots(figsize=(8.5, 6.5))
    im = ax.pcolormesh(
        grid.z * 1e3, grid.x * 1e3, envelope_db(env),
        cmap="gray", vmin=-60, vmax=0, shading="auto",
    )
    fig.colorbar(im, ax=ax, label="dB re peak")
    ax.set_xlabel("z [mm]")
    ax.set_ylabel("x [mm]")
    ax.set_title(
        f"PICMUS ref_fp64 · {ds.n_ang} angles · F#{BeamformConfig().f_number} Hann · "
        f"gCNR {metrics[0]['gcnr']:.2f}/{metrics[1]['gcnr']:.2f}"
    )
    for m in metrics:
        ax.add_patch(plt.Circle((m["z"] * 1e3, m["x"] * 1e3), 1.2, fill=False,
                                edgecolor="tab:orange", lw=1.0))
    fig.tight_layout()
    fig.savefig(out, dpi=120)
    print(f"  wrote {out}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv))

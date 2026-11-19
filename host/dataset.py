"""Reader for ``zea`` HDF5 plane-wave datasets (PICMUS, ``tue-carotid``).

The ``zea`` package itself is not a dependency (56 packages for an HDF5 file); this
module reads the on-disk layout directly with ``h5py``.

Layout this reader understands, per track:

    tracks/track_0/data/raw_data        (n_frames, n_ang, n_ax, n_el, 1)  RF
    tracks/track_0/scan/sampling_frequency, center_frequency, sound_speed
    tracks/track_0/scan/polar_angles    (n_ang,)  radians
    tracks/track_0/scan/initial_times   (n_ang,)  seconds
    tracks/track_0/scan/t0_delays       (n_ang, n_el)  seconds
    tracks/track_0/scan/focus_distances (n_ang,)  metres, optional
    probe/probe_geometry                (n_el, 3)  metres
    probe/name, probe/element_width

Axis order of ``samples`` is ``(n_ang, n_ax, n_el)``: angle, sample (depth, slowest),
element (contiguous). That is the fabric's memory order — one depth slice is 128
contiguous int16 = one 256 B AXI beat group.

Units are SI throughout: metres, seconds, hertz, radians.

The RF time base is **sample 0 = wavefront at z = 0**; ``initial_times`` is the
non-negative element firing offset, not an acquisition delay. Beamforming therefore
uses no per-angle offset. See ``docs/architecture/cpcw-datapath.md`` and the
three-way test in ``host/inspect_picmus.py``.

Mixed acquisitions
------------------
A clinical ``zea`` track may interleave focused and plane-wave transmits in one
``raw_data`` axis. ``tue-carotid`` does: 149 events = 128 focused (0.0197 m) + 21
plane waves (0°…±18°). ``focus_distances`` is the discriminator — ``0`` or ``+inf``
is a plane wave, a positive finite value is a focused transmit, a negative value is
a diverging (virtual-source) transmit. Those rows are *not* interchangeable: the
delay law assumes ``z·cosθ + x·sinθ``, which a focused transmit does not obey.
``open_zea(..., tx=…)`` filters, and ``Dataset.is_plane_wave`` exposes the mask.
"""

from __future__ import annotations

from dataclasses import dataclass, field, replace
from pathlib import Path

import numpy as np

RAW_PATH = "tracks/track_{track}/data/raw_data"
SCAN_PATH = "tracks/track_{track}/scan"

DEFAULT_SOUND_SPEED = 1540.0

__all__ = ["Dataset", "open_zea", "DEFAULT_SOUND_SPEED"]


def _scalar(f, path: str, default: float | None = None) -> float:
    if path in f:
        return float(f[path][()])
    if default is None:
        raise KeyError(f"{path} missing and no default given")
    return float(default)


def _decode(value) -> str:
    return value.decode() if isinstance(value, bytes) else str(value)


@dataclass(frozen=True)
class Dataset:
    """One plane-wave acquisition: geometry, timing and the RF cube.

    Attributes
    ----------
    name
        Dataset or file name, for plots and error messages.
    probe
        Probe name as recorded by the vendor (``verasonics_l11_4v`` …).
    fs, fc, c
        Sample rate [Hz], centre frequency [Hz], sound speed [m/s].
    element_x
        ``(n_el,)`` element lateral positions [m], monotonically increasing.
    angles
        ``(n_ang,)`` plane-wave steering angles [rad], as stored.
    t0_delays
        ``(n_ang, n_el)`` transmit arrival time at each element [s].
    initial_times
        ``(n_ang,)`` transmit firing offset [s] — ``(L/2)|sinθ|/c`` for a symmetric
        array. **Not** an RF acquisition delay.
    samples
        ``(n_ang, n_ax, n_el)`` raw RF in the file's native dtype (float32 for
        PICMUS, int16 for the carotid set), sample-major.
    focus_distances
        ``(n_ang,)`` transmit focus distance [m] as recorded, or ``None`` when the
        file has no such dataset. ``0`` and ``+inf`` mark plane waves.
    notes
        Human-readable record of any derived (rather than read) field.
    """

    name: str
    probe: str
    fs: float
    fc: float
    c: float
    element_x: np.ndarray
    angles: np.ndarray
    t0_delays: np.ndarray
    initial_times: np.ndarray
    samples: np.ndarray
    focus_distances: np.ndarray | None = None
    notes: tuple[str, ...] = field(default_factory=tuple)

    def __post_init__(self) -> None:
        if self.samples.ndim != 3:
            raise ValueError(f"samples must be (n_ang, n_ax, n_el), got {self.samples.shape}")
        n_ang = self.samples.shape[0]
        for name in ("angles", "initial_times"):
            arr = getattr(self, name)
            if arr.shape != (n_ang,):
                raise ValueError(f"{name} must be ({n_ang},), got {arr.shape}")
        if self.t0_delays.shape != (n_ang, self.samples.shape[2]):
            raise ValueError(
                f"t0_delays must be ({n_ang}, {self.samples.shape[2]}), "
                f"got {self.t0_delays.shape}"
            )
        if self.element_x.shape != (self.samples.shape[2],):
            raise ValueError(
                f"element_x must be ({self.samples.shape[2]},), got {self.element_x.shape}"
            )
        if self.fs <= 0 or self.c <= 0 or self.fc <= 0:
            raise ValueError("fs, fc and c must be positive")
        if self.focus_distances is not None and self.focus_distances.shape != (n_ang,):
            raise ValueError(
                f"focus_distances must be ({n_ang},), got {self.focus_distances.shape}"
            )

    # -- derived quantities ------------------------------------------------------
    @property
    def n_ang(self) -> int:
        return self.samples.shape[0]

    @property
    def n_ax(self) -> int:
        return self.samples.shape[1]

    @property
    def n_el(self) -> int:
        return self.samples.shape[2]

    @property
    def pitch(self) -> float:
        return float(np.diff(self.element_x).mean())

    @property
    def aperture(self) -> float:
        return float(np.ptp(self.element_x))

    @property
    def duration(self) -> float:
        """Recorded time span per channel [s]."""
        return self.n_ax / self.fs

    @property
    def max_depth(self) -> float:
        """One-way depth reached by a wavefront-at-zero record [m]."""
        return self.c * self.duration / 2

    @property
    def dt(self) -> float:
        return 1.0 / self.fs

    def rf(self, angle: int, dtype=np.float64) -> np.ndarray:
        """One angle's RF as ``(n_ax, n_el)`` in ``dtype`` (a copy)."""
        return np.asarray(self.samples[angle], dtype=dtype)

    # -- transmit classification -------------------------------------------------
    @property
    def is_plane_wave(self) -> np.ndarray:
        """``(n_ang,)`` bool: which transmits the plane-wave delay law applies to.

        ``True`` when ``focus_distances`` says ``0`` or ``+inf``. With no
        ``focus_distances`` dataset every transmit is treated as a plane wave, which
        is what PICMUS and every single-acquisition export is.
        """
        if self.focus_distances is None:
            return np.ones(self.n_ang, dtype=bool)
        fd = np.asarray(self.focus_distances, dtype=np.float64)
        return (fd == 0.0) | np.isposinf(fd)

    @property
    def is_focused(self) -> np.ndarray:
        """``(n_ang,)`` bool: negative (diverging) or positive finite focus."""
        if self.focus_distances is None:
            return np.zeros(self.n_ang, dtype=bool)
        fd = np.asarray(self.focus_distances, dtype=np.float64)
        return np.isfinite(fd) & (fd != 0.0)

    @property
    def is_mixed(self) -> bool:
        """Both focused and plane-wave transmits in one ``raw_data`` axis."""
        return bool(self.is_plane_wave.any() and self.is_focused.any())

    def t0_model_error(self, *, remove_constant: bool = True) -> np.ndarray:
        """``(n_ang,)`` max ``|t0_delays - model|`` in seconds.

        The model is ``initial_times + x·sinθ/c``. ``remove_constant`` subtracts the
        per-angle mean of the residual first: a vendor may store the transmit delays
        referenced to the *leading element* (``tue-carotid`` does — every value is
        offset so the earliest element fires at 0), which is a constant per angle and
        does not change any delay *difference*. Focused transmits have no plane-wave
        model, so compare only the plane-wave rows.
        """
        model = (
            np.asarray(self.initial_times, np.float64)[:, None]
            + np.asarray(self.element_x, np.float64)[None, :]
            * np.sin(np.asarray(self.angles, np.float64))[:, None]
            / self.c
        )
        err = np.asarray(self.t0_delays, np.float64) - model
        if remove_constant:
            err = err - err.mean(axis=1, keepdims=True)
        return np.abs(err).max(axis=1)

    # -- views ------------------------------------------------------------------
    def slice_samples(self, n_ax: int) -> "Dataset":
        """Truncate the record to the first ``n_ax`` samples per channel."""
        if not 0 < n_ax <= self.n_ax:
            raise ValueError(f"n_ax must be in 1..{self.n_ax}, got {n_ax}")
        return replace(
            self,
            samples=self.samples[:, :n_ax, :],
            notes=self.notes + (f"sliced to {n_ax} of {self.n_ax} samples",),
        )

    def select_angles(self, index) -> "Dataset":
        """Subset the angles (used by fast tests); keeps angle order as indexed."""
        idx = np.asarray(index, dtype=np.intp)
        return replace(
            self,
            samples=self.samples[idx],
            angles=self.angles[idx],
            t0_delays=self.t0_delays[idx],
            initial_times=self.initial_times[idx],
            focus_distances=(
                None if self.focus_distances is None else self.focus_distances[idx]
            ),
            notes=self.notes + (f"angle subset of {idx.size}",),
        )

    def plane_waves(self) -> "Dataset":
        """The plane-wave transmits only, in file order.

        Raises if the file has none, rather than silently beamforming a focused
        transmit with the plane-wave delay law.
        """
        mask = self.is_plane_wave
        if not mask.all():
            if not mask.any():
                raise ValueError(f"{self.name}: no plane-wave transmits to select")
            return self.select_angles(np.flatnonzero(mask))
        return self


def open_zea(
    path: str | Path,
    *,
    track: int = 0,
    frame: int = 0,
    c: float | None = None,
    tx: str = "auto",
) -> Dataset:
    """Read one frame of one track from a ``zea``-format HDF5 file.

    ``tx`` selects which transmit events to keep:

    ``"auto"``
        Plane waves only when the track mixes focused and plane-wave transmits
        (``tue-carotid``: 128 focused + 21 PW); everything when it does not.
    ``"plane_wave"``
        Plane waves only (``focus_distances`` 0 or ``+inf``); raises if there are
        none.
    ``"all"``
        The whole ``raw_data`` axis, mixed or not. The caller then owns the mask
        (``Dataset.is_plane_wave``); a focused transmit through the plane-wave
        delay law is a wrong image, not a rounding error.

    Missing ``t0_delays`` / ``initial_times`` are derived from the plane-wave model
    (``t0 = initial + x·sinθ/c``, ``initial = (L/2)|sinθ|/c``) and recorded in
    ``Dataset.notes``. Everything else must be present.
    """
    import h5py

    if tx not in ("auto", "plane_wave", "all"):
        raise ValueError(f"tx must be 'auto', 'plane_wave' or 'all', got {tx!r}")

    try:  # registers the Blosc filter (32001) used by zea exports
        import hdf5plugin  # noqa: F401
    except ImportError as exc:  # pragma: no cover - declared dependency
        raise ImportError("h5py needs hdf5plugin to read Blosc-compressed zea files") from exc

    path = Path(path)
    with h5py.File(path, "r") as f:
        scan = SCAN_PATH.format(track=track)
        if scan not in f:
            raise KeyError(f"{path}: no {scan} group")

        fs = _scalar(f, f"{scan}/sampling_frequency")
        notes: list[str] = []
        if f"{scan}/sound_speed" in f:
            c_file = _scalar(f, f"{scan}/sound_speed")
        else:
            c_file = DEFAULT_SOUND_SPEED
            if c is None:
                notes.append(f"sound_speed missing; defaulted to {DEFAULT_SOUND_SPEED} m/s")
        c_used = c if c is not None else c_file
        if f"{scan}/center_frequency" in f:
            fc = _scalar(f, f"{scan}/center_frequency")
        elif "probe/probe_center_frequency" in f:
            fc = _scalar(f, "probe/probe_center_frequency")
        else:
            raise KeyError(f"{path}: no centre frequency in scan/ or probe/")
        angles = np.asarray(f[f"{scan}/polar_angles"][()], dtype=np.float64)

        raw = f[RAW_PATH.format(track=track)]
        data = raw[frame] if raw.ndim == 5 else raw[()]
        while data.ndim > 3 and data.shape[-1] == 1:
            data = data[..., 0]
        while data.ndim > 3 and data.shape[0] == 1:
            data = data[0]
        if data.ndim != 3:
            raise ValueError(f"{path}: raw_data reduces to {data.shape}, expected 3 axes")
        data = np.ascontiguousarray(data)

        geometry = np.asarray(f["probe/probe_geometry"][()], dtype=np.float64)
        if geometry.ndim != 2 or geometry.shape[1] < 2:
            raise ValueError(f"{path}: probe_geometry must be (n_el, 3), got {geometry.shape}")
        element_x = geometry[:, 0].copy()
        probe = _decode(f["probe/name"][()]) if "probe/name" in f else path.stem

        if abs(element_x.mean()) > 1e-6:
            notes.append(
                f"array centre at x = {element_x.mean() * 1e3:+.3f} mm; "
                "delay law references the recorded coordinates"
            )
        if f"{scan}/t0_delays" in f:
            t0 = np.asarray(f[f"{scan}/t0_delays"][()], dtype=np.float64)
        else:
            t0 = None
        if f"{scan}/initial_times" in f:
            init = np.asarray(f[f"{scan}/initial_times"][()], dtype=np.float64)
        else:
            init = None
        focus = (
            np.asarray(f[f"{scan}/focus_distances"][()], dtype=np.float64)
            if f"{scan}/focus_distances" in f
            else None
        )
        if init is None:
            init = np.abs(element_x).max() * np.abs(np.sin(angles)) / c_used
            notes.append("initial_times derived as (L/2)|sinθ|/c")
        if t0 is None:
            t0 = init[:, None] + element_x[None, :] * np.sin(angles)[:, None] / c_used
            notes.append("t0_delays derived as initial_times + x·sinθ/c")
        if c is not None and c != c_file:
            notes.append(f"sound speed overridden to {c} m/s")

    if data.shape[0] != angles.size:
        raise ValueError(f"raw_data has {data.shape[0]} angles, polar_angles {angles.size}")

    ds = Dataset(
        name=path.name,
        probe=probe,
        fs=fs,
        fc=fc,
        c=c_used,
        element_x=element_x,
        angles=angles,
        t0_delays=t0,
        initial_times=init,
        samples=data,
        focus_distances=focus,
        notes=tuple(notes),
    )
    ds = _describe_transmits(ds)
    if tx == "all":
        return ds
    if tx == "plane_wave" or (tx == "auto" and ds.is_mixed):
        return ds.plane_waves()
    return ds


def _describe_transmits(ds: Dataset) -> Dataset:
    """Annotate the transmit mix and check the recorded ``t0_delays``.

    The check is on *differences*: the delay law only ever uses ``t0[e] - t0[e']``,
    so a per-angle constant (a vendor's leading-edge reference) is harmless and is
    reported as such. A nonzero residual means the recorded delays do not follow
    ``x·sinθ/c``, which is the plane-wave law the fabric implements.
    """
    if ds.focus_distances is None:
        return ds
    notes = list(ds.notes)
    n_pw = int(ds.is_plane_wave.sum())
    n_focus = int(ds.is_focused.sum())
    if ds.is_mixed:
        notes.append(
            f"{ds.n_ang} transmits: {n_focus} focused "
            f"(focus {np.unique(ds.focus_distances[ds.is_focused])[:3]} m) + "
            f"{n_pw} plane wave"
        )
    pw = ds.is_plane_wave
    err = ds.t0_model_error()[pw]
    if err.size and err.max() > 2.0 / ds.fs:
        notes.append("t0_delays do not follow x·sinθ/c (max residual "
                     f"{err.max() * 1e9:.1f} ns); the plane-wave delay law does not apply")
        return replace(ds, notes=tuple(notes))
    model = (
        ds.initial_times[:, None]
        + ds.element_x[None, :] * np.sin(ds.angles)[:, None] / ds.c
    )
    offset = (np.asarray(ds.t0_delays, np.float64) - model)[pw]
    if offset.size:
        common = float(np.median(offset))
        if abs(common) > 1.0 / ds.fs:
            notes.append(
                f"t0_delays carry a per-angle constant offset (median "
                f"{common * 1e9:+.1f} ns, a leading-edge TX reference); "
                "delay differences match the model and the offset is not applied"
            )
    return replace(ds, notes=tuple(notes))


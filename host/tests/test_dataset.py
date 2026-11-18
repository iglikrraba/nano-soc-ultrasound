"""Reader tests: zea layout, both schemas, derived fields, PICMUS invariants."""

from __future__ import annotations

from pathlib import Path

import numpy as np
import pytest

from host.dataset import Dataset, open_zea

PICMUS_PATH = Path("data/picmus/contrast_speckle_expe_dataset_rf.hdf5")

needs_picmus = pytest.mark.skipif(
    not PICMUS_PATH.exists(), reason="PICMUS rf file not present (see host/README.md)"
)


# --------------------------------------------------------------- synthetic files
def _write_zea(path: Path, *, five_d: bool, with_t0: bool, dtype, n_frames=2) -> dict:
    """Write a minimal zea-layout file; return the numbers used to build it."""
    import h5py

    n_ang, n_ax, n_el = 3, 96, 8
    fs, fc, c = 20.0e6, 5.0e6, 1540.0
    pitch = 0.3e-3
    xe = (np.arange(n_el) - (n_el - 1) / 2) * pitch
    angles = np.deg2rad([-10.0, 0.0, 10.0])
    initial = np.abs(xe).max() * np.abs(np.sin(angles)) / c
    t0 = initial[:, None] + xe[None, :] * np.sin(angles)[:, None] / c
    rng = np.random.default_rng(7)
    data = rng.standard_normal((n_frames, n_ang, n_ax, n_el))
    if np.issubdtype(dtype, np.integer):
        data = np.round(data * 1000).astype(dtype)
    else:
        data = data.astype(dtype)

    with h5py.File(path, "w") as f:
        scan = f.create_group("tracks/track_0/scan")
        scan["sampling_frequency"] = fs
        scan["center_frequency"] = fc
        scan["sound_speed"] = c
        scan["polar_angles"] = angles.astype(np.float32)
        if with_t0:
            scan["initial_times"] = initial.astype(np.float32)
            scan["t0_delays"] = t0.astype(np.float32)
        if five_d:
            f["tracks/track_0/data/raw_data"] = data[..., None]
        else:
            # zea's other layout: one frame, channel axis last, no frame axis
            f["tracks/track_0/data/raw_data"] = data[0][..., None]
        f["probe/name"] = np.bytes_(b"unit_test_array")
        geom = np.zeros((n_el, 3), dtype=np.float32)
        geom[:, 0] = xe
        f["probe/probe_geometry"] = geom
    return dict(n_ang=n_ang, n_ax=n_ax, n_el=n_el, fs=fs, fc=fc, c=c,
                angles=angles, initial=initial, t0=t0, data=data)


def test_picmus_schema_5d_float32(tmp_path: Path) -> None:
    ref = _write_zea(tmp_path / "picmus_like.hdf5", five_d=True, with_t0=True, dtype=np.float32)
    ds = open_zea(tmp_path / "picmus_like.hdf5", frame=1)

    assert isinstance(ds, Dataset)
    assert ds.samples.shape == (ref["n_ang"], ref["n_ax"], ref["n_el"])
    assert ds.samples.dtype == np.float32
    assert ds.fs == pytest.approx(ref["fs"])
    assert ds.fc == pytest.approx(ref["fc"])
    assert ds.c == pytest.approx(ref["c"])
    assert ds.probe == "unit_test_array"
    assert ds.pitch == pytest.approx(0.3e-3)
    np.testing.assert_allclose(ds.angles, ref["angles"], atol=1e-7)
    np.testing.assert_allclose(ds.t0_delays, ref["t0"], atol=1e-12)
    np.testing.assert_allclose(ds.initial_times, ref["initial"], atol=1e-12)
    np.testing.assert_allclose(ds.samples, ref["data"][1], atol=0)
    assert ds.notes == ()  # nothing derived
    assert ds.max_depth == pytest.approx(ref["c"] * ref["n_ax"] / ref["fs"] / 2)


def test_carotid_schema_4d_int16_derives_t0(tmp_path: Path) -> None:
    ref = _write_zea(tmp_path / "carotid_like.hdf5", five_d=False, with_t0=False, dtype=np.int16)
    ds = open_zea(tmp_path / "carotid_like.hdf5", frame=0)

    assert ds.samples.shape == (ref["n_ang"], ref["n_ax"], ref["n_el"])
    assert ds.samples.dtype == np.int16
    np.testing.assert_allclose(ds.t0_delays, ref["t0"], atol=1e-12)
    np.testing.assert_allclose(ds.initial_times, ref["initial"], atol=1e-12)
    assert any("initial_times derived" in n for n in ds.notes)
    assert any("t0_delays derived" in n for n in ds.notes)


def test_missing_scan_group_is_an_error(tmp_path: Path) -> None:
    import h5py

    with h5py.File(tmp_path / "empty.hdf5", "w") as f:
        f["probe/name"] = np.bytes_(b"x")
    with pytest.raises(KeyError):
        open_zea(tmp_path / "empty.hdf5")


def test_slice_and_angle_subset(tmp_path: Path) -> None:
    _write_zea(tmp_path / "a.hdf5", five_d=True, with_t0=True, dtype=np.float32)
    ds = open_zea(tmp_path / "a.hdf5")
    short = ds.slice_samples(64)
    assert short.samples.shape == (ds.n_ang, 64, ds.n_el)
    assert short.n_ax == 64
    assert ds.n_ax == 96  # original untouched
    sub = ds.select_angles([0, 2])
    assert sub.n_ang == 2
    np.testing.assert_allclose(sub.angles, ds.angles[[0, 2]])
    assert sub.t0_delays.shape == (2, ds.n_el)
    with pytest.raises(ValueError):
        ds.slice_samples(0)
    with pytest.raises(ValueError):
        ds.slice_samples(ds.n_ax + 1)


def test_dataset_rejects_bad_shapes(tmp_path: Path) -> None:
    ref = _write_zea(tmp_path / "b.hdf5", five_d=True, with_t0=True, dtype=np.float32)
    base = dict(
        name="x", probe="p", fs=ref["fs"], fc=ref["fc"], c=ref["c"],
        element_x=np.zeros(ref["n_el"]),
        angles=ref["angles"],
        t0_delays=ref["t0"],
        initial_times=ref["initial"],
        samples=ref["data"][0],
    )
    Dataset(**base)  # sanity: the valid construction does not raise
    with pytest.raises(ValueError):
        Dataset(**{**base, "angles": ref["angles"][:2]})
    with pytest.raises(ValueError):
        Dataset(**{**base, "t0_delays": ref["t0"][:, :4]})


# ------------------------------------------------------------------ real PICMUS
@needs_picmus
def test_picmus_geometry_and_t0_model() -> None:
    ds = open_zea(PICMUS_PATH)
    assert ds.n_ang == 75
    assert ds.n_el == 128
    assert ds.n_ax == 3328
    assert ds.fs == pytest.approx(20.832e6)
    assert ds.fc == pytest.approx(5.208e6)
    assert ds.c == pytest.approx(1540.0)
    assert ds.pitch == pytest.approx(0.300e-3, rel=1e-3)
    assert np.degrees(np.abs(ds.angles).max()) == pytest.approx(16.0, abs=1e-3)

    pred = ds.initial_times[:, None] + ds.element_x[None, :] * np.sin(ds.angles)[:, None] / ds.c
    assert np.abs(pred - ds.t0_delays).max() < 1e-9  # seconds
    init = np.abs(ds.element_x).max() * np.abs(np.sin(ds.angles)) / ds.c
    assert np.abs(init - ds.initial_times).max() < 1e-9
    # sample 0 is at the wavefront, not at the TX trigger: initial_times <= record
    assert ds.initial_times.max() < ds.duration

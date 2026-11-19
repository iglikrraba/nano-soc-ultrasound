"""Reader tests: zea layout, both schemas, derived fields, PICMUS invariants."""

from __future__ import annotations

import warnings
from pathlib import Path

import numpy as np
import pytest

from host.dataset import Dataset, open_zea

PICMUS_PATH = Path("data/picmus/contrast_speckle_expe_dataset_rf.hdf5")

needs_picmus = pytest.mark.skipif(
    not PICMUS_PATH.exists(), reason="PICMUS rf file not present (see host/README.md)"
)


# --------------------------------------------------------------- synthetic files
def _write_zea(path: Path, *, five_d: bool, with_t0: bool, dtype, n_frames=2,
               focus=None) -> dict:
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
        if focus is not None:
            scan["focus_distances"] = np.asarray(focus, dtype=np.float32)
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
    # Every transmit is a plane wave: no focus_distances dataset, mask is all True.
    assert ds.is_plane_wave.all() and not ds.is_focused.any() and not ds.is_mixed


# ------------------------------------------------------------- mixed transmits
def test_mixed_focused_and_plane_wave_capture_is_filtered(tmp_path: Path) -> None:
    """149-event style track: focused rows must never reach the plane-wave law."""
    _write_zea(tmp_path / "mixed.hdf5", five_d=True, with_t0=True, dtype=np.int16,
               focus=[0.0197, 0.0, np.inf])

    everything = open_zea(tmp_path / "mixed.hdf5", tx="all")
    assert everything.n_ang == 3
    assert everything.is_mixed
    assert list(everything.is_focused) == [True, False, False]
    assert list(everything.is_plane_wave) == [False, True, True]
    assert any("1 focused" in n and "2 plane wave" in n for n in everything.notes)

    # "auto" keeps the plane waves when the track mixes the two.
    automatic = open_zea(tmp_path / "mixed.hdf5")
    assert automatic.n_ang == 2
    np.testing.assert_allclose(automatic.angles, everything.angles[[1, 2]])
    np.testing.assert_allclose(automatic.t0_delays, everything.t0_delays[[1, 2]])
    assert not automatic.is_mixed

    explicit = open_zea(tmp_path / "mixed.hdf5", tx="plane_wave")
    np.testing.assert_allclose(explicit.samples, everything.samples[[1, 2]])
    subset = everything.plane_waves()
    np.testing.assert_allclose(subset.samples, everything.samples[[1, 2]])
    np.testing.assert_allclose(subset.focus_distances, [0.0, np.inf])

    with pytest.raises(ValueError, match="tx must be"):
        open_zea(tmp_path / "mixed.hdf5", tx="focused")


def test_a_focused_only_track_has_no_plane_waves(tmp_path: Path) -> None:
    _write_zea(tmp_path / "focused.hdf5", five_d=True, with_t0=True, dtype=np.int16,
               focus=[0.0197, 0.0197, 0.0197])
    ds = open_zea(tmp_path / "focused.hdf5", tx="all")
    assert ds.is_focused.all() and not ds.is_mixed
    with pytest.raises(ValueError, match="no plane-wave"):
        open_zea(tmp_path / "focused.hdf5", tx="plane_wave")
    # "auto" leaves an all-focused track alone (nothing is silently dropped).
    assert open_zea(tmp_path / "focused.hdf5").n_ang == 3


def test_focus_distances_must_match_the_angle_axis(tmp_path: Path) -> None:
    ref = _write_zea(tmp_path / "bad.hdf5", five_d=True, with_t0=True, dtype=np.int16,
                     focus=[0.0, 0.0, 0.0])
    with pytest.raises(ValueError, match="focus_distances"):
        Dataset(
            name="x", probe="p", fs=ref["fs"], fc=ref["fc"], c=ref["c"],
            element_x=np.zeros(ref["n_el"]), angles=ref["angles"],
            t0_delays=ref["t0"], initial_times=ref["initial"],
            samples=ref["data"][0], focus_distances=np.zeros(2),
        )


# ------------------------------------------------------------- real tue-carotid
CAROTID_PATH = Path("data/tue_carotid/7_long_bifur_R_0000.hdf5")
needs_carotid = pytest.mark.skipif(
    not CAROTID_PATH.exists(), reason="tue-carotid file not present (see host/README.md)")


@pytest.fixture(scope="module")
def carotid_all():
    return open_zea(CAROTID_PATH, tx="all")


@needs_carotid
def test_carotid_is_128_focused_plus_21_plane_waves(carotid_all) -> None:
    ds = carotid_all
    assert ds.samples.shape == (149, 2176, 128)
    assert ds.fs == pytest.approx(31.25e6)
    assert ds.fc == pytest.approx(7.8125e6)
    assert ds.probe == "verasonics_l11_5v"
    assert int(ds.is_focused.sum()) == 128 and int(ds.is_plane_wave.sum()) == 21
    # The focused block comes first and is focused at 19.7 mm on the centre line.
    assert np.all(np.isfinite(ds.focus_distances[:128]))
    assert np.unique(ds.focus_distances[:128]) == pytest.approx([0.019712], abs=1e-6)
    assert np.all(ds.focus_distances[128:] == 0.0)
    assert np.all(ds.angles[:128] == 0.0)
    np.testing.assert_allclose(
        np.degrees(ds.angles[128:]),
        [0.0] + [s * a for a in (1.8, 3.6, 5.4, 7.2, 9.0, 10.8, 12.6, 14.4, 16.2, 18.0)
                 for s in (1, -1)],
        atol=1e-5,
    )


@needs_carotid
def test_carotid_plane_waves_obey_the_delay_law_up_to_a_constant(carotid_all) -> None:
    """The record's t0 is leading-edge referenced; the *differences* are the law."""
    ds = carotid_all.plane_waves()
    assert ds.n_ang == 21 and not ds.is_mixed
    err = ds.t0_model_error()[ds.is_plane_wave]
    assert err.max() < 1.0 / ds.fs, f"delay law residual {err.max() * 1e9:.1f} ns"
    # Without removing the constant the offset is the whole tilt minus initial_times:
    # 3.82 µs of leading-edge reference at 18° against the 0.64 µs trigger offset.
    raw = ds.t0_model_error(remove_constant=False)
    expected = (np.abs(ds.element_x).max() * np.sin(np.radians(18.0)) / ds.c
                - ds.initial_times.min())
    assert raw.max() == pytest.approx(expected, rel=1e-3)
    assert any("leading-edge" in n for n in ds.notes)
    # The tilt one angle must fit the ring: 238.9 samples at ±18°, and the spread is
    # exactly the array span times |sinθ| — the leading-edge offset is common-mode.
    spread = (ds.t0_delays.max(axis=1) - ds.t0_delays.min(axis=1)) * ds.fs
    expected_spread = (np.ptp(ds.element_x) * np.abs(np.sin(ds.angles)) / ds.c) * ds.fs
    np.testing.assert_allclose(spread, expected_spread, atol=0.5)
    assert spread.max() == pytest.approx(238.9, abs=0.5)


@needs_carotid
def test_carotid_record_and_the_1792_sample_slice(carotid_all) -> None:
    ds = carotid_all.plane_waves()
    assert ds.n_ax == 2176
    assert ds.duration == pytest.approx(69.632e-6)
    assert ds.max_depth * 1e3 == pytest.approx(53.62, abs=0.01)
    sliced = ds.slice_samples(1792)
    assert sliced.n_ax == 1792 and sliced.samples.shape == (21, 1792, 128)
    assert sliced.duration * 1e6 == pytest.approx(57.344, abs=1e-3)
    assert sliced.max_depth * 1e3 == pytest.approx(44.155, abs=0.002)
    assert any("sliced to 1792 of 2176" in n for n in sliced.notes)


@needs_carotid
def test_carotid_ring_window_spans_on_the_real_delays(carotid_all) -> None:
    """128 rows fit the 512-sample ring, 192 do not — measured on in-vivo delays."""
    from host import ref_fixed as fx
    from host import ref_fp64 as fp

    ds = carotid_all.plane_waves().slice_samples(1792)
    grid = fp.Grid.from_roi(ds.element_x.min() * 1e3, ds.element_x.max() * 1e3,
                            64, 5.0, 35.0, 768)
    picks = [18, 8, 0, 7, 17]        # −16.2°, −7.2°, 0°, +7.2°, +16.2°
    assert np.allclose(np.degrees(ds.angles[picks]),
                       [-16.2, -7.2, 0.0, 7.2, 16.2], atol=1e-4)
    fine = fx.theoretical_delay_spans(ds, grid, angles=picks, slab_rows=128)
    assert fine["samples_per_row"] == pytest.approx(1.585, abs=0.01)
    assert fine["worst_span"] == pytest.approx(450.0, abs=2.0)
    assert fine["worst_span"] <= 510
    coarse = fx.theoretical_delay_spans(ds, grid, angles=picks, slab_rows=192)
    assert coarse["worst_span"] > 510, "192 rows must overflow, or the slab claim is wrong"
    # Every fixed row is inside 511 samples even at ±18°.
    assert fine["worst_row_spread"] < 511


@needs_carotid
def test_carotid_fixed_matches_fp64_on_a_real_frame(carotid_all) -> None:
    from host import ref_fixed as fx
    from host import ref_fp64 as fp

    ds = carotid_all.plane_waves().slice_samples(1792)
    grid = fp.Grid.from_roi(-19.05, 19.05, 32, 5.0, 35.0, 768)
    picks = [8, 0, 7]
    cfg = fx.FixedConfig()
    geo = fx.prepare_geometry(ds, grid, cfg)
    fixed = fx.beamform_fixed(ds, grid, angles=picks, cfg=cfg, geometry=geo)
    stats: dict = {}
    with warnings.catch_warnings():
        # The +x corner at 35 mm with a ±18° tilt clips ~0.003 % of taps: the
        # documented corner of the 1,792-sample slice, not a grid mistake.
        warnings.simplefilter("ignore", RuntimeWarning)
        img64 = fp.beamform(
            ds, grid, angles=picks, cfg=fp.BeamformConfig(
                analytic="image", normalize=False, interpolation="linear"),
            stats=stats,
        ) * geo.gain[None, :]
    assert stats["clipped_fraction"] < 1e-3
    d64 = np.round(fp.log_compress(np.abs(img64) * 32767.0) * 255.0)
    d_fx = fixed.display.astype(np.float64)
    assert fixed.stats["clipped_taps"] == 0
    assert fixed.ring.worst_span <= 510
    assert fx.psnr_db(d_fx[:, 8:-8], d64[:, 8:-8]) > 37.0
    assert fx.pearson(d_fx[:, 8:-8], d64[:, 8:-8]) > 0.998
    # The 17-bit root is needed at 31.25 MHz: the array-edge range exceeds uint16.
    assert int(geo.r_q6.max()) > 0xFFFF
    assert int(geo.r_q6.max()) < (1 << fx.ROOT_BITS)


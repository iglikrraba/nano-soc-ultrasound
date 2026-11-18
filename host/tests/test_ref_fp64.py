"""float64 beamformer tests: delay law, interpolator order, metrology, PICMUS.

The synthetic point-target test is the load-bearing one: it generates RF from the
forward model (plane wave in, point echo out) so a sign error, an off-by-one sample
convention or a broken apodisation window moves the envelope peak away from the
scatterer and the test fails.
"""

from __future__ import annotations

import warnings
from pathlib import Path

import numpy as np
import pytest

from host.dataset import Dataset, open_zea
from host.ref_fp64 import (
    PICMUS_CYSTS,
    BeamformConfig,
    Grid,
    analytic_channels,
    beamform,
    cnr_db,
    contrast_db,
    envelope_db,
    gcnr,
    log_compress,
    picmus_metrics,
    roi_annulus,
    roi_disc,
    speckle_snr,
)

PICMUS_PATH = Path("data/picmus/contrast_speckle_expe_dataset_rf.hdf5")
needs_picmus = pytest.mark.skipif(
    not PICMUS_PATH.exists(), reason="PICMUS rf file not present (see host/README.md)"
)


# ----------------------------------------------------------------- synthetic data
def point_target_dataset(
    x0: float = 2.0e-3,
    z0: float = 25.0e-3,
    theta_deg: float = 10.0,
    *,
    n_el: int = 64,
    pitch: float = 0.3e-3,
    fs: float = 20.0e6,
    fc: float = 5.0e6,
    c: float = 1540.0,
) -> Dataset:
    """RF for one point scatterer under one steered plane wave.

    Forward model: echo from ``(x0, z0)`` arrives at element ``e`` at
    ``(z0 cosθ + x0 sinθ + |p - e|) / c``. Nothing about the beamformer's sign
    convention is used here except the physics.
    """
    xe = (np.arange(n_el) - (n_el - 1) / 2) * pitch
    theta = np.deg2rad(theta_deg)
    tau = (z0 * np.cos(theta) + x0 * np.sin(theta) + np.sqrt((x0 - xe) ** 2 + z0**2)) / c
    n_ax = int(np.ceil(tau.max() * fs)) + 300
    t = np.arange(n_ax) / fs
    dt = t[None, :] - tau[:, None]  # (n_el, n_ax)
    pulse = np.exp(-((dt * fc) ** 2)) * np.cos(2 * np.pi * fc * dt)
    samples = pulse.T[None, ...].astype(np.float32)  # (1 angle, n_ax, n_el)
    return Dataset(
        name="point_target",
        probe="synthetic",
        fs=fs,
        fc=fc,
        c=c,
        element_x=xe,
        angles=np.array([theta]),
        t0_delays=np.zeros((1, n_el)),
        initial_times=np.zeros(1),
        samples=samples,
    )


def test_delay_law_focuses_at_the_scatterer() -> None:
    ds = point_target_dataset()
    grid = Grid.from_roi(-1.0, 5.0, 61, 22.0, 28.0, 61)  # mm
    env = np.abs(beamform(ds, grid, cfg=BeamformConfig(interpolation="cubic")))
    ix, iz = np.unravel_index(np.argmax(env), env.shape)
    assert abs(grid.x[ix] - 2.0e-3) < 0.2e-3, f"lateral peak at {grid.x[ix] * 1e3:.3f} mm"
    assert abs(grid.z[iz] - 25.0e-3) < 0.2e-3, f"axial peak at {grid.z[iz] * 1e3:.3f} mm"


def test_wrong_tx_sign_misses_the_scatterer() -> None:
    ds = point_target_dataset()
    grid = Grid.from_roi(-6.0, 10.0, 81, 20.0, 30.0, 101)
    good = np.abs(beamform(ds, grid, cfg=BeamformConfig(tx_sign=+1)))
    with pytest.warns(RuntimeWarning):  # the foil genuinely runs off the record
        bad = np.abs(beamform(ds, grid, cfg=BeamformConfig(tx_sign=-1)))
    ix, iz = np.unravel_index(np.argmax(good), good.shape)
    x_ok, z_ok = grid.x[ix], grid.z[iz]
    ix, iz = np.unravel_index(np.argmax(bad), bad.shape)
    assert np.hypot(grid.x[ix] - x_ok, grid.z[iz] - z_ok) > 1e-3
    assert good.max() > 3.0 * bad.max()


def test_interpolator_order_nearest_linear_cubic() -> None:
    """A complex exponential must be interpolated more accurately as the order grows."""
    n_ax = 4096
    fs, fc, c = 20.832e6, 5.208e6, 1540.0
    ds = Dataset(
        name="exp",
        probe="synthetic",
        fs=fs,
        fc=fc,
        c=c,
        element_x=np.array([0.0]),
        angles=np.array([0.0]),
        t0_delays=np.zeros((1, 1)),
        initial_times=np.zeros(1),
        samples=np.zeros((1, n_ax, 1), dtype=np.float32),
    )
    omega = 2 * np.pi * fc / fs  # = pi/2 for fs = 4 fc
    n = np.arange(n_ax)
    analytic = np.exp(1j * omega * n)[None, :, None].astype(np.complex64)

    grid = Grid(x=np.array([0.0, 1e-12]), z=np.linspace(5e-3, 35e-3, 400))
    delay_samples = 2.0 * grid.z * fs / c  # element at x=0, theta=0, |p-e| = z
    exact = np.exp(1j * omega * delay_samples)[None, :].repeat(2, axis=0)

    errors = {}
    for mode in ("nearest", "linear", "cubic"):
        img = beamform(ds, grid, cfg=BeamformConfig(interpolation=mode), analytic=analytic)
        errors[mode] = float(np.abs(img - exact).mean())
    assert errors["nearest"] > errors["linear"] > errors["cubic"], errors
    assert errors["cubic"] < 0.6 * errors["nearest"], errors


def test_short_record_warns_and_clips() -> None:
    ds = point_target_dataset()
    short = ds.slice_samples(64)
    grid = Grid.from_roi(-2.0, 2.0, 9, 20.0, 40.0, 9)
    with pytest.warns(RuntimeWarning):
        beamform(short, grid)


# ---------------------------------------------------------------------- metrology
def test_roi_areas() -> None:
    grid = Grid.from_roi(-5.0, 5.0, 201, 5.0, 15.0, 201)  # 0.05 mm
    disc = roi_disc(grid, 0.0, 10e-3, 1.0e-3)
    area = disc.sum() * 0.05e-3 * 0.05e-3
    assert area == pytest.approx(np.pi * 1e-6, rel=0.05)
    ann = roi_annulus(grid, 0.0, 10e-3, 2e-3, 3e-3)
    area = ann.sum() * 0.05e-3 * 0.05e-3
    assert area == pytest.approx(np.pi * (9e-6 - 4e-6), rel=0.07)


def test_gcnr_limits() -> None:
    rng = np.random.default_rng(0)
    a = rng.rayleigh(1.0, 20_000)
    b = rng.rayleigh(1.0, 20_000)
    assert gcnr(a, a) == pytest.approx(0.0, abs=1e-12)
    assert gcnr(a, a + 100.0) > 0.99
    assert 0.0 <= gcnr(a, b) < 0.2  # same distribution -> almost full overlap


def test_cnr_and_contrast_are_symmetric() -> None:
    rng = np.random.default_rng(1)
    a = rng.rayleigh(0.2, 5_000)
    b = rng.rayleigh(1.0, 5_000)
    assert cnr_db(a, b) == pytest.approx(cnr_db(b, a))
    assert cnr_db(a, b) > 3.0  # a cyst in Rayleigh speckle scores ~3-5 dB, not 20
    assert contrast_db(a, b) == pytest.approx(-contrast_db(b, a))
    assert contrast_db(a, b) == pytest.approx(20 * np.log10(0.2), abs=0.3)


def test_log_compression_range() -> None:
    env = np.geomspace(1e-4, 1.0, 1000)
    out = log_compress(env, 60.0)
    assert out.min() == pytest.approx(0.0)
    assert out.max() == pytest.approx(1.0)
    assert np.all((out >= 0) & (out <= 1))
    db = envelope_db(env, 60.0)
    assert db.min() == -60.0 and db.max() == 0.0
    assert speckle_snr(np.full(10, 2.0)) > 1e6


# ------------------------------------------------------------------ real PICMUS
@pytest.fixture(scope="module")
def picmus():
    if not PICMUS_PATH.exists():
        pytest.skip("PICMUS rf file not present")
    ds = open_zea(PICMUS_PATH)
    grid = Grid.from_roi(-8.0, 8.0, 81, 10.0, 48.0, 191)
    return ds, grid, analytic_channels(ds)


@needs_picmus
def test_picmus_cysts_and_zero_time_base(picmus) -> None:
    ds, grid, analytic = picmus
    env = np.abs(beamform(ds, grid, analytic=analytic))
    metrics = picmus_metrics(env, grid)
    assert len(metrics) == len(PICMUS_CYSTS)
    for m in metrics:
        assert m["gcnr"] > 0.90, m
        assert m["contrast_db"] < -20.0, m
        assert m["cnr_db"] > 0.0, m
    # The rejected alternative: +initial_times must lose, badly.
    env_off = np.abs(
        beamform(ds, grid, cfg=BeamformConfig(offset="initial_times"), analytic=analytic)
    )
    off = picmus_metrics(env_off, grid)
    for m in off:
        assert m["gcnr"] < 0.5, m
        assert m["contrast_db"] > -10.0, m
    assert env.mean() > 5.0 * env_off.mean()


@needs_picmus
def test_picmus_image_hilbert_needs_axial_oversampling(picmus) -> None:
    """The fabric Hilbert's the compounded image, not each channel.

    That only works at >= ~4 samples per wavelength: at dz = 0.2 mm (1.5 samples per
    lambda at 5.2 MHz) the carrier aliases and the envelope collapses. The fabric's
    39 um grid at 7.8 MHz is lambda/5, which is why this is affordable.
    """
    ds, _, _ = picmus
    angles = np.arange(0, ds.n_ang, 5)  # 15 angles keeps this cheap
    fine = Grid.from_roi(-6.0, 6.0, 25, 10.0, 48.0, 761)  # dz = 0.05 mm = lambda/6
    coarse = Grid.from_roi(-6.0, 6.0, 25, 10.0, 48.0, 191)  # dz = 0.20 mm
    env_img = np.abs(beamform(ds, fine, angles=angles, cfg=BeamformConfig(analytic="image")))
    env_ref = np.abs(beamform(ds, fine, angles=angles, cfg=BeamformConfig(analytic="channel")))
    m_img, m_ref = picmus_metrics(env_img, fine), picmus_metrics(env_ref, fine)
    for a, b in zip(m_img, m_ref):
        assert a["gcnr"] > 0.90, (a, b)
        assert abs(a["contrast_db"] - b["contrast_db"]) < 5.0, (a, b)
    env_coarse = np.abs(
        beamform(ds, coarse, angles=angles, cfg=BeamformConfig(analytic="image"))
    )
    m_coarse = picmus_metrics(env_coarse, coarse)
    assert m_coarse[1]["gcnr"] < 0.75, m_coarse  # aliased carrier, deep cyst

"""Fixed-point pipeline tests: every stage, the ring window, and FP64 parity.

The load-bearing tests are the last two: the integer pipeline is compared against
``ref_fp64`` on PICMUS for ``N_pw ∈ {1, 3, 5}`` and for all 75 angles, and the
display image has to land inside the parity budget (PSNR > 45 dB, Pearson > 0.98,
gCNR within 0.02, contrast within 1.5 dB). Everything above them is there so a
failure says *which* stage broke rather than "the image moved".
"""

from __future__ import annotations

import hashlib
import math
from pathlib import Path

import numpy as np
import pytest

from host import ref_fixed as fx
from host import ref_fp64 as fp
from host.dataset import Dataset, open_zea

PICMUS_PATH = Path("data/picmus/contrast_speckle_expe_dataset_rf.hdf5")
needs_picmus = pytest.mark.skipif(
    not PICMUS_PATH.exists(), reason="PICMUS rf file not present (see host/README.md)"
)

# Fabric ROI: 192 x 768 over 5-35 mm, dz = 39.06 um = lambda/7.6 at 5.2 MHz.
GRID = fp.Grid.from_roi(-19.05, 19.05, 192, 5.0, 35.0, 768)


def carrieroi_angles(ds) -> dict[str, list[int]]:
    """Nearest stored angles to 0 deg, ±8 deg and ±16 deg."""
    def near(deg: float) -> int:
        return int(np.argmin(np.abs(np.degrees(ds.angles) - deg)))

    return {
        "1": [near(0.0)],
        "3": [near(-8.0), near(0.0), near(8.0)],
        "5": [near(-16.0), near(-8.0), near(0.0), near(8.0), near(16.0)],
    }


def carotid_dataset() -> Dataset:
    """tue-carotid geometry only (no RF): 128 el, 0.3 mm pitch, 31.25 MHz."""
    n_el = 128
    xe = (np.arange(n_el) - (n_el - 1) / 2) * 0.3e-3
    ang = np.radians([-16.0, -8.0, 0.0, 8.0, 16.0])
    return Dataset(
        name="carotid-geometry",
        probe="L11-5v",
        fs=31.25e6,
        fc=7.8125e6,
        c=1540.0,
        element_x=xe,
        angles=ang,
        t0_delays=np.zeros((ang.size, n_el)),
        initial_times=np.zeros(ang.size),
        samples=np.zeros((ang.size, 1792, n_el), np.int16),
    )


def point_target_dataset(
    x0: float = 2.0e-3, z0: float = 25.0e-3, theta_deg: float = 8.0
) -> Dataset:
    """Forward-model RF for one point scatterer under one steered plane wave."""
    n_el, pitch = 64, 0.3e-3
    fs, fc, c = 20.832e6, 5.208e6, 1540.0
    xe = (np.arange(n_el) - (n_el - 1) / 2) * pitch
    th = np.deg2rad(theta_deg)
    tau = (z0 * np.cos(th) + x0 * np.sin(th) + np.sqrt((x0 - xe) ** 2 + z0**2)) / c
    n_ax = int(np.ceil(tau.max() * fs)) + 300
    t = np.arange(n_ax) / fs
    dt = t[None, :] - tau[:, None]
    pulse = np.exp(-((dt * fc) ** 2)) * np.cos(2 * np.pi * fc * dt)
    return Dataset(
        name="point_target", probe="synthetic", fs=fs, fc=fc, c=c,
        element_x=xe, angles=np.array([th]), t0_delays=np.zeros((1, n_el)),
        initial_times=np.zeros(1), samples=pulse.T[None, ...].astype(np.float32),
    )


# ------------------------------------------------------------------ stage 1: RF
def test_quantize_full_scale_without_clipping() -> None:
    rng = np.random.default_rng(7)
    rf = np.clip(rng.standard_normal((2, 64, 8)) * 0.3, -1.0, 1.0).astype(np.float32)
    rf[0, 0, 0] = 1.0
    rf[0, 1, 0] = -1.0
    q = fx.quantize_rf_int16(rf)
    assert q.dtype == np.int16
    assert q.max() == 32767 and q.min() == -32767
    # Only the two injected full-scale samples saturate; the bulk does not clip.
    assert int(np.count_nonzero(np.abs(q) == 32767)) == 2
    assert np.allclose(q.astype(np.float32) / 32767.0, rf, atol=1.0 / 32767)


def test_quantize_passes_int16_through_and_saturates_floats() -> None:
    i = np.array([[-32768, -1, 0, 1, 32767]], np.int16)
    assert np.array_equal(fx.quantize_rf_int16(i), i)
    f = np.array([[-4.0, -1.0, 0.0, 1.0, 4.0]], np.float32)
    q = fx.quantize_rf_int16(f, scale=32767.0)
    assert q.tolist() == [[-32768, -32767, 0, 32767, 32767]]


# ---------------------------------------------------------------- stage 3: sqrt
def test_isqrt_is_exact_over_the_radicand_range() -> None:
    rng = np.random.default_rng(11)
    edges = np.array([0, 1, 2, 3, 4, 15, 16, 17, 24, 25, (1 << 33) - 1,
                      (1 << 33) - 2, (1 << 32), (1 << 32) + 1], np.int64)
    squares = rng.integers(0, 1 << 16, 512, dtype=np.int64) ** 2
    rand = rng.integers(0, (1 << 33), 4096, dtype=np.int64)
    x = np.concatenate([edges, squares, rand])
    got = fx.isqrt_nonrestoring(x, fx.ROOT_BITS)
    want = np.array([math.isqrt(int(v)) for v in x], np.int64)
    assert np.array_equal(got, want)
    # Rounded variant is never more than half an LSB away.
    rnd = fx.isqrt(x)
    assert np.all(np.abs(rnd - np.sqrt(x.astype(np.float64))) <= 0.5 + 1e-9)


def test_isqrt_rejects_an_oversized_radicand() -> None:
    with pytest.raises(ValueError):
        fx.isqrt(np.array([1 << 34], np.int64))
    with pytest.raises(ValueError):
        fx.isqrt(np.array([1 << 33], np.int64))
    # The envelope port is wider, and its bound is not 2^33.
    with pytest.raises(ValueError):
        fx.isqrt_nonrestoring(np.array([1 << 36], np.int64), 18,
                              radicand_bits=36)
    assert int(fx.isqrt_nonrestoring(np.array([(1 << 36) - 1], np.int64), 18,
                                     radicand_bits=36)[0]) == (1 << 18) - 1
    assert int(fx.isqrt_nonrestoring(np.array([(1 << 36) - 1], np.int64), 18,
                                     True, 36)[0]) == (1 << 18) - 1


def test_isqrt_root_fits_the_17_bit_port() -> None:
    assert fx.ROOT_BITS == 17
    assert int(fx.isqrt(np.array([(1 << 33) - 1], np.int64))[0]) < (1 << 17)


# -------------------------------------------------------------------- LUT stages
def test_apod_lut_is_a_hann_window() -> None:
    lut = fx.hann_apod_lut_q15()
    assert lut.size == fx.N_APOD_LUT and lut.dtype == np.int32
    assert lut[0] == 32767 and lut[-1] < 64
    assert np.all(np.diff(lut) <= 0)          # monotonically falling to the edge
    assert lut[fx.N_APOD_LUT // 2] == pytest.approx(32767 // 2, abs=600)


def test_hilbert_taps_are_type3_with_unity_gain_at_fs4() -> None:
    taps = fx.hilbert_taps_q15()
    c = (taps.size - 1) // 2
    assert taps.size == fx.N_HILB and c == 7
    assert taps[c] == 0
    assert np.all(taps[1::2] == 0)                     # k = ±2, ±4, ±6 are null
    assert np.array_equal(taps[:c], -taps[-1:-c - 1:-1])  # antisymmetric
    odd = np.array([1, 3, 5, 7])
    gain = 2 * int(np.sum(taps[c + odd] * np.sin(np.pi / 2 * odd)))
    assert gain == 32768                                # exactly 1.0 at f_s/4
    # Band-optimised: < 0.15 dB ripple over the RF band, so the envelope is not
    # amplitude-modulated by the transform.
    w = 2 * np.pi * np.linspace(0.15, 0.35, 41)
    assert np.max(np.abs(fx.hilbert_gain_db(taps, w))) < 0.15
    # The adopted [0.14, 0.43] fit must not notch the in-vivo carotid carrier
    # (7.8125 / 31.25 × 1.585 = 0.3963 cycles/sample). [0.14, 0.36] was -0.24 dB here.
    at_carotid = float(fx.hilbert_gain_db(taps, 2 * np.pi * np.array([0.3963]))[0])
    assert abs(at_carotid) < 0.2, at_carotid


def test_hilbert_fir_does_not_overflow_int32_products() -> None:
    """h·x wraps int32 once the compounded image passes 2^17 counts.

    That is not a corner case: 30 angles already reach ~2·10⁵ in Q28.4, and 75
    angles reach ~3·10⁵. The registers are int64 for exactly this reason, so the
    check runs against scipy's float64 lfilter, which cannot overflow.
    """
    from scipy.signal import lfilter

    rng = np.random.default_rng(5)
    x = rng.integers(-400_000, 400_000, (4, 256), dtype=np.int64)
    taps = fx.hilbert_taps_q15()
    c = taps.size // 2
    got = fx.hilbert_fir_q15(x)
    causal = lfilter(taps.astype(np.float64), [1.0], x.astype(np.float64), axis=1)
    want = np.zeros_like(causal)
    want[:, :-c] = causal[:, c:] / float(1 << fx.HILB_FRAC)
    assert np.max(np.abs(got[:, c:-c] - want[:, c:-c])) <= 2


def test_hilbert_recovers_a_known_envelope() -> None:
    n = np.arange(512)
    env = 0.5 + 0.45 * np.sin(2 * np.pi * n / 512)
    x = np.round(env * np.cos(np.pi / 2 * n) * 1e6).astype(np.int64)[None, :]
    q = fx.hilbert_fir_q15(x)
    mag = np.sqrt(x.astype(np.float64) ** 2 + q[0].astype(np.float64) ** 2)
    inner = slice(20, 492)
    assert np.max(np.abs(mag[0, inner] / 1e6 - env[inner])) < 5e-3


def test_log2_lut_and_piecewise_linear_interpolation() -> None:
    lut = fx.log2_lut_q12()
    assert lut.size == fx.N_LOG_LUT + 1
    assert lut[0] == 0 and lut[-1] == 4096
    m = np.array([1, 2, 3, 7, 8, 15, 1023, 1024, 4095, 1 << 18], np.int64)
    want = np.round(4096 * np.log2(m)).astype(np.int64)
    assert np.all(np.abs(fx.log2_q12(m) - want) <= 1)
    with pytest.raises(ValueError):
        fx.log2_q12(np.array([0]))


# ------------------------------------------------------------------ stages 4-6
def test_ring_pair_always_crosses_banks() -> None:
    even = np.arange(256, dtype=np.int16)[:, None] * 2
    odd = even + 1
    tap = np.arange(511, dtype=np.int64)[:, None]      # one channel
    a, b = fx.ring_pair(even, odd, tap)
    assert np.array_equal(b - a, np.ones_like(a))      # always a consecutive pair
    assert np.array_equal(a.ravel(), np.arange(511))   # and the right samples
    # Even taps read (even bank, odd bank); odd taps read (odd bank, next even).
    ev = (tap & 1) == 0
    j = tap >> 1
    assert np.array_equal(a[ev].ravel(), (2 * j[ev]).ravel())
    assert np.array_equal(b[ev].ravel(), (2 * j[ev] + 1).ravel())
    assert np.array_equal(a[~ev].ravel(), (2 * j[~ev] + 1).ravel())
    assert np.array_equal(b[~ev].ravel(), (2 * j[~ev] + 2).ravel())


def test_ring_pair_rejects_addresses_outside_the_window() -> None:
    even = np.zeros((256, 1), np.int16)
    odd = np.zeros((256, 1), np.int16)
    with pytest.raises(ValueError):
        fx.ring_pair(even, odd, np.array([[511]]))
    with pytest.raises(ValueError):
        fx.ring_pair(even, odd, np.array([[-1]]))


def test_ring_pair_wraps_the_second_address_without_selecting_it() -> None:
    """rel = 510 reads (even[255], odd[255]); the (j+1) wrap to even[0] is a don't-care.

    The fabric generates ``(j + 1) mod 256`` from the 8-bit counter, so the model
    must generate the same address and must never let the mux select it. Poisoning
    ``even[0]`` makes a wrong selection visible rather than plausible.
    """
    even = np.arange(256, dtype=np.int16)[:, None].repeat(2, axis=1) * 2
    odd = even + 1
    even[0, :] = -32768                       # poison: selected ⇒ -32768 appears
    a, b = fx.ring_pair(even, odd, np.array([[510, 510]]))
    assert a.tolist() == [[510, 510]]
    assert b.tolist() == [[511, 511]]
    # rel = 509 is odd: it selects odd[254] and the *next even row*, even[255].
    a, b = fx.ring_pair(even, odd, np.array([[509, 509]]))
    assert a.tolist() == [[509, 509]]
    assert b.tolist() == [[510, 510]]
    assert not np.any(b == -32768)


def test_interpolation_factorisation_is_bit_exact_for_both_signs() -> None:
    """The factored form must equal the long form, negatives included.

    Q15.4: ``((a<<6) + (b−a)·frac + 2) >> 2`` == ``(a·(32768−f15) + b·f15 + 1024) >> 11``.
    Q15.3: the same with ``+4`` and ``>>3``. Exact ties round toward ``+∞``.
    """
    rng = np.random.default_rng(19)
    a = rng.integers(-32768, 32768, 4000, dtype=np.int64)
    b = rng.integers(-32768, 32768, 4000, dtype=np.int64)
    f = rng.integers(0, 64, 4000, dtype=np.int64)
    f15 = f << 9
    long4 = (a * (32768 - f15) + b * f15 + (1 << 10)) >> 11
    long3 = (a * (32768 - f15) + b * f15 + (1 << 11)) >> 12
    assert np.array_equal(fx.interp_q4(a, b, f), long4)
    assert np.array_equal(fx.interp_q3(a, b, f), long3)
    assert np.array_equal(fx.interp_lane(a, b, f),
                          fx.interp_q3(a, b, f) if fx.INTERP_FRAC == 3
                          else fx.interp_q4(a, b, f))
    # Q15.3 of a full-scale pair still fits 19-bit signed.
    assert np.abs(fx.interp_q3(np.array([-32768]), np.array([32767]),
                               np.array([63]))).max() < (1 << 18)
    # Ties go toward +inf on both signs: true value ±0.5 LSB.
    assert fx.interp_q4(np.array([0]), np.array([1]), np.array([2]))[0] == 1
    assert fx.interp_q4(np.array([0]), np.array([-1]), np.array([2]))[0] == 0


def test_interpolation_hits_both_end_points() -> None:
    a = np.array([[1000]], np.int16)
    b = np.array([[2000]], np.int16)
    assert fx.interp_q4(a, b, np.array([[0]]))[0, 0] == 16000     # a << 4
    assert fx.interp_q4(a, b, np.array([[63]]))[0, 0] == pytest.approx(31750, abs=2)
    mid = fx.interp_q4(a, b, np.array([[32]]))[0, 0]
    assert mid == pytest.approx(24000, abs=60)


def test_delay_lane_matches_the_float_delay_law() -> None:
    ds = point_target_dataset()
    grid = fp.Grid.from_roi(0.0, 4.0, 21, 22.0, 28.0, 61)
    geo = fx.prepare_geometry(ds, grid, fx.FixedConfig())
    a = 0
    th = ds.angles[a]
    cos_q21, sin_q21 = fx._angle_q21(th)
    bit = fx._tx_q6(geo, geo.z_q6, cos_q21, sin_q21)
    s_fx = (geo.r_q6.astype(np.float64) + bit[:, :, None]) / (1 << fx.COORD_FRAC)
    dx = np.abs(grid.x[:, None] - ds.element_x[None, :])
    s_ref = (np.sqrt(dx[:, None, :] ** 2 + grid.z[None, :, None] ** 2)
             + (grid.z[None, :] * np.cos(th)
                + (grid.x[:, None] - ds.element_x.mean()) * np.sin(th))[:, :, None])
    s_ref *= ds.fs / ds.c
    err = (s_fx - s_ref)[geo.active]
    assert abs(float(err.mean())) < 0.2 / (1 << fx.COORD_FRAC), "systematic range bias"
    assert np.max(np.abs(err)) < 2.5 / (1 << fx.COORD_FRAC)


def test_apodisation_row_gain_normalises_the_aperture() -> None:
    ds = point_target_dataset()
    grid = fp.Grid.from_roi(-1.0, 5.0, 25, 22.0, 28.0, 31)
    geo = fx.prepare_geometry(ds, grid, fx.FixedConfig())
    total = geo.w_q15.astype(np.float64).sum(axis=2) / 32768.0
    # The gain is derived at the array centre, so that column normalises to 1.
    ixc = int(np.argmin(np.abs(grid.x - ds.element_x.mean())))
    assert np.max(np.abs(total[ixc] - 1.0)) < 0.01
    # Edge pixels see a window clipped by the finite array and are legitimately
    # dimmer — that is aperture physics, not a gain error — but nothing may exceed 1.
    assert total.max() <= 1.02
    assert np.all(geo.gain_q15 > 0) and np.all(geo.gain_q15 <= 32767)
    # The gain must fall with depth (aperture grows, unnormalised sum grows).
    assert geo.gain_q15[0] > geo.gain_q15[-1]


# --------------------------------------------------------------- stages 9-10
def test_log_compress_maps_peak_and_dynamic_range() -> None:
    peak = 200000
    mag = np.array([[peak, peak // 2, peak // 10, peak // 1000, 1]], np.int64)
    code = fx.log_compress_u8(mag, peak=peak)
    assert code[0, 0] == 255                       # 0 dB
    assert code[0, 1] == pytest.approx(229, abs=1)  # -6.02 dB / 0.235 = 25.6 LSB
    assert code[0, 2] == pytest.approx(170, abs=1)  # -20 dB / 0.235 = 85 LSB
    assert code[0, 4] == 0                         # below the 60 dB floor
    assert np.all(np.diff(code[0, :4].astype(int)) <= 0)
    # 0.47 dB/LSB is the 120 dB debug mode: the same 20 dB step is half as many LSB.
    dbg = fx.log_compress_u8(mag, peak=peak, db_per_lsb=fx.DB_PER_LSB_DEBUG)
    assert dbg[0, 1] == pytest.approx(242, abs=1)


def test_envelope_barrel_shift_keeps_iq_inside_18_bits() -> None:
    rng = np.random.default_rng(3)
    i = rng.integers(-(1 << 24), 1 << 24, (16, 64), dtype=np.int64)
    q = rng.integers(-(1 << 24), 1 << 24, (16, 64), dtype=np.int64)
    mag, code, shift, peak = fx.envelope_u8(i, q)
    assert max(np.abs(i >> shift).max(), np.abs(q >> shift).max()) < (1 << 17)
    assert mag.max() < (1 << fx.ENV_MAG_BITS)
    assert code.max() == 255 and code.min() >= 0
    assert np.array_equal(code, np.clip(code, 0, 255))


def test_envelope_saturates_instead_of_wrapping_at_a_small_gain_shift() -> None:
    """GAIN_SHIFT = 0 is the wrap bug: 18-bit two's complement turns +peak negative.

    The clamp is what makes a mis-programmed shift a clipped image rather than a
    corrupted one, and it must be symmetric.
    """
    i = np.array([[1 << 22, -(1 << 22), 0]], np.int64)
    q = np.zeros_like(i)
    # The 18-bit wrap of (1<<22) is zero, so an unclamped path would read as black.
    wrapped = (i & 0x3FFFF) - ((i & 0x20000) << 1)
    assert int(wrapped[0, 0]) == 0 and int(wrapped[0, 1]) == 0
    mag, code, shift, peak = fx.envelope_u8(i, q, gain_shift=0)
    assert shift == 0
    assert int(mag[0, 0]) == fx.ENV_CLAMP_MAX
    assert int(mag[0, 1]) == -fx.ENV_CLAMP_MIN
    assert code[0, 0] == 255
    # Auto shift keeps the same data below the clamp: no saturation.
    mag2, _, shift2, _ = fx.envelope_u8(i, q)
    assert shift2 > 0 and int(mag2[0, 0]) < fx.ENV_CLAMP_MAX


def test_lagged_reference_peak_normalises_against_the_previous_frame() -> None:
    """LOG_REF_PEAK: frame N is compressed against frame N-1's peak, no extra pass."""
    i = np.array([[1000, 500, 100]], np.int64)
    q = np.zeros_like(i)
    mag, code, _, peak = fx.envelope_u8(i, q)
    # Same frame, explicit previous peak twice as large: every code drops by 6.02 dB.
    _, code_lag, _, _ = fx.envelope_u8(i, q, ref_peak=2 * peak)
    assert code[0, 0] == 255
    assert code_lag[0, 0] == pytest.approx(255 - 6.0206 / fx.DB_PER_LSB, abs=1)
    assert np.all(code_lag <= code)


# ---------------------------------------------------------------- ring window
def test_ring_window_covers_a_slab_on_picmus() -> None:
    """Every active tap of a 128-row slab fits the 512-sample ring, all 75 angles."""
    ds = open_zea(PICMUS_PATH) if PICMUS_PATH.exists() else carotid_dataset()
    spans = fx.theoretical_delay_spans(ds, GRID, slab_rows=128)
    assert spans["worst_span"] <= 510, spans["worst_span"]
    # A fixed row is bounded by the transmit tilt plus the aperture sag, not by depth.
    assert spans["worst_row_spread"] < 511
    assert spans["samples_per_row"] > 0


@needs_picmus
def test_ring_window_is_actually_addressed_inside_the_ring() -> None:
    """The integer pipeline asserts, and reports, the window it used."""
    ds = open_zea(PICMUS_PATH)
    cfg = fx.FixedConfig()
    geo = fx.prepare_geometry(ds, GRID, cfg)
    res = fx.beamform_fixed(ds, GRID, angles=[37], cfg=cfg, geometry=geo)
    r = res.ring
    assert r.tap_min.min() >= 0
    assert r.tap_max.max() <= 510
    assert np.all(r.span <= 510)
    assert r.worst_margin > 0
    assert res.stats["clipped_taps"] == 0
    # The per-row watermark is monotonic: the window only slides down the record.
    assert np.all(np.diff(r.base[0]) >= 0)
    assert r.base[0][-1] > r.base[0][0]
    assert np.all(r.base[0] + r.tap_max[0] >= r.base[0] + r.tap_min[0])


def test_ring_window_at_31mhz_carotid_needs_128_row_slabs() -> None:
    """31.25 MHz costs 1.585 ring samples per output row, not 1.057.

    That is why the slab is 128 rows: 192 rows would put 547 samples of delay
    span into a 512-sample ring and clip the far edge of every slab.
    """
    ds = carotid_dataset()
    grid = fp.Grid.from_roi(-19.05, 19.05, 256, 5.0, 35.0, 768)
    ok = fx.theoretical_delay_spans(ds, grid, slab_rows=128)
    assert ok["samples_per_row"] == pytest.approx(1.585, abs=0.01)
    assert ok["worst_span"] <= 510
    # Any fixed row fits, with the whole aperture and the ±16 deg tilt.
    assert ok["worst_row_spread"] < 511
    too_big = fx.theoretical_delay_spans(ds, grid, slab_rows=192)
    assert too_big["worst_span"] > 510, "192 rows must overflow, or the margin claim is wrong"


CAROTID_PATH = Path("data/tue_carotid/7_long_bifur_R_0000.hdf5")
needs_carotid = pytest.mark.skipif(
    not CAROTID_PATH.exists(), reason="tue-carotid rf file not present"
)


def test_reciprocal_apodisation_matches_the_divide_and_costs_no_parity() -> None:
    """S = 22 (10-bit reciprocal) vs S = 30 (18-bit): the adopted one must not regress.

    The lane replaces ``(dx·f2) // (z·64)`` with ``((dx·f2)>>6 · inv_z) >> (S+6-6)``.
    At S = 22 the reciprocal is 10 bits and the index may move by one bin; measured
    on PICMUS that is +0.18 dB, on the in-vivo carotid +0.03 dB — never a loss, so
    S = 22 is adopted. The weight difference is bounded by one Hann bin.
    """
    ds = open_zea(PICMUS_PATH) if PICMUS_PATH.exists() else carotid_dataset()
    grid = fp.Grid.from_roi(-19.05, 19.05, 96, 5.0, 35.0, 768)
    g22 = fx.prepare_geometry(ds, grid, fx.FixedConfig(inv_z_shift=22))
    g30 = fx.prepare_geometry(ds, grid, fx.FixedConfig(inv_z_shift=30))
    d = np.abs(g22.w_q15.astype(np.int64) - g30.w_q15.astype(np.int64))
    assert d.max() <= 160, d.max()          # < one 64-entry Hann bin at full gain
    assert np.mean(d) < 2.0
    if not PICMUS_PATH.exists():
        return
    ang = [37]
    p22 = _parity(ds, grid, ang, g22, fx.FixedConfig(inv_z_shift=22))
    p30 = _parity(ds, grid, ang, g30, fx.FixedConfig(inv_z_shift=30))
    assert p22["psnr"] >= p30["psnr"] - 0.1, (p22["psnr"], p30["psnr"])


def test_rf_i_q15_3_does_not_regress_parity(monkeypatch) -> None:
    """19-bit Q15.3 rf_i keeps the lane multiply in 18×19 mode for 0.01 dB."""
    if not PICMUS_PATH.exists():
        pytest.skip("PICMUS rf file not present")
    ds = open_zea(PICMUS_PATH)
    grid = fp.Grid.from_roi(-19.05, 19.05, 96, 5.0, 35.0, 768)
    cfg = fx.FixedConfig()
    geo = fx.prepare_geometry(ds, grid, cfg)
    ang = [37]
    p3 = _parity(ds, grid, ang, geo, cfg)
    monkeypatch.setattr(fx, "INTERP_FRAC", 4)
    monkeypatch.setattr(fx, "interp_lane", fx.interp_q4)
    p4 = _parity(ds, grid, ang, geo, cfg)
    assert p3["psnr"] >= p4["psnr"] - 0.1, (p3["psnr"], p4["psnr"])
    # The Q15.3 result really is 19-bit signed and the Q15.4 one 20-bit.
    rng = np.random.default_rng(23)
    a = rng.integers(-32768, 32768, 5000)
    b = rng.integers(-32768, 32768, 5000)
    f = rng.integers(0, 64, 5000)
    assert np.abs(fx.interp_q3(a, b, f)).max() < (1 << 18)
    assert np.abs(fx.interp_q4(a, b, f)).max() >= (1 << 18)


def test_lagged_peak_between_frames_keeps_the_display_parity() -> None:
    """FRAME_PEAK_ENV from frame N compresses frame N+1: the 1-frame lag costs ~0.

    Two frames with genuinely different peaks (1 angle vs 5) are the realistic
    case; re-using the current frame's peak would make the test vacuous.
    """
    if not PICMUS_PATH.exists():
        pytest.skip("PICMUS rf file not present")
    ds = open_zea(PICMUS_PATH)
    grid = fp.Grid.from_roi(-19.05, 19.05, 96, 5.0, 35.0, 768)
    cfg = fx.FixedConfig()
    geo = fx.prepare_geometry(ds, grid, cfg)
    near = lambda d: int(np.argmin(np.abs(np.degrees(ds.angles) - d)))
    five = [near(d) for d in (-16.0, -8.0, 0.0, 8.0, 16.0)]
    one = [near(0.0)]
    first = fx.beamform_fixed(ds, grid, angles=one, cfg=cfg, geometry=geo)
    prev_peak = first.stats["env_peak_mag"]
    cfg_lag = fx.FixedConfig(ref_peak=prev_peak)
    p_lag = _parity(ds, grid, five, geo, cfg_lag)
    p_own = _parity(ds, grid, five, geo, cfg)
    # A brighter previous frame darkens this one by a constant; PSNR may move but
    # the structure must not. Allow the measured 6 dB-per-octave scale shift.
    assert p_lag["pearson"] > 0.98
    assert p_lag["pearson"] >= p_own["pearson"] - 0.01


def test_circular_ring_watermark_holds_for_picmus_and_carotid() -> None:
    """Zero watermark violations and zero clipped taps at |θ| ≤ 21°.

    The model raises on a violation, so reaching the assertions is the proof; the
    explicit assertions pin the reported margins so a regression is legible.
    """
    ds = open_zea(PICMUS_PATH) if PICMUS_PATH.exists() else carotid_dataset()
    grid = fp.Grid.from_roi(-19.05, 19.05, 96, 5.0, 35.0, 768)
    cfg = fx.FixedConfig()
    geo = fx.prepare_geometry(ds, grid, cfg)
    near = lambda d: int(np.argmin(np.abs(np.degrees(ds.angles) - d)))
    for deg in (-16.0, 0.0, 16.0):
        a = near(deg)
        assert abs(np.degrees(ds.angles[a])) <= 21.0
        res = fx.beamform_fixed(ds, grid, angles=[a], cfg=cfg, geometry=geo)
        assert res.stats["clipped_taps"] == 0
        assert res.ring.worst_margin > 0
        assert np.all(res.ring.base + res.ring.tap_max >= 0)


@needs_carotid
def test_circular_ring_watermark_on_real_carotid_delays() -> None:
    """The recorded ±18° in-vivo delays also fit the 512-sample circular ring."""
    all_ds = open_zea(CAROTID_PATH, frame=0, tx="all")
    ds = all_ds.plane_waves().slice_samples(1792)
    grid = fp.Grid.from_roi(-19.05, 19.05, 96, 5.0, 35.0, 768)
    cfg = fx.FixedConfig()
    geo = fx.prepare_geometry(ds, grid, cfg)
    near = lambda d: int(np.argmin(np.abs(np.degrees(ds.angles) - d)))
    picks = [near(d) for d in (-16.2, -7.2, 0.0, 7.2, 16.2)]
    assert np.all(np.abs(np.degrees(ds.angles[picks])) <= 21.0)
    res = fx.beamform_fixed(ds, grid, angles=picks, cfg=cfg, geometry=geo)
    assert res.stats["clipped_taps"] == 0
    assert res.ring.worst_margin > 0
    assert res.ring.worst_span <= 510


def test_config_rejects_coarse_axial_sampling() -> None:
    ds = point_target_dataset()
    coarse = fp.Grid.from_roi(0.0, 4.0, 21, 10.0, 14.0, 21)   # dz = 0.2 mm
    with pytest.raises(ValueError, match="exceeds"):
        fx.beamform_fixed(ds, coarse, cfg=fx.FixedConfig())
    fx.beamform_fixed(ds, coarse, cfg=fx.FixedConfig(require_lambda_4=False))


# -------------------------------------------------------------------- parity
def _parity(ds, grid, angles, geo, cfg, cysts=None):
    """Run both paths with the same row-gain control and return the comparison.

    ``cysts`` defaults to the ones inside ``grid``: PICMUS's deep cyst sits at
    42.9 mm, outside the fabric's 5-35 mm ROI, so a 5-35 mm grid must not try to
    score it (an empty ROI is a test error, not a parity failure).
    """
    res = fx.beamform_fixed(ds, grid, angles=angles, cfg=cfg, geometry=geo)
    cfg64 = fp.BeamformConfig(analytic="image", normalize=False, interpolation="linear")
    img64 = fp.beamform(ds, grid, angles=angles, cfg=cfg64) * geo.gain[None, :]
    env64 = np.abs(img64) * 32767.0        # same units as env_mag: int16 overflow avoided
    d64 = np.round(fp.log_compress(env64) * 255.0)
    d_fx = res.display.astype(np.float64)
    pad = 8                                # Hilbert transient: axis 1 = nz = axial
    sl = slice(pad, -pad)
    within = d64[:, sl] >= 255 - 40.0 / fx.DB_PER_LSB
    return {
        "res": res,
        "d64": d64,
        "d_fx": d_fx,
        "psnr": fx.psnr_db(d_fx[:, sl], d64[:, sl]),
        "psnr_40db": fx.psnr_db(d_fx[:, sl][within], d64[:, sl][within]),
        "pearson": fx.pearson(d_fx[:, sl], d64[:, sl]),
        "metrics_fx": fp.picmus_metrics(res.envelope, grid, cysts=cysts or ()),
        "metrics_64": fp.picmus_metrics(env64, grid, cysts=cysts or ()),
    }


@needs_picmus
def test_parity_against_fp64_for_npw_1_3_5(tmp_path) -> None:
    ds = open_zea(PICMUS_PATH)
    cfg = fx.FixedConfig()
    geo = fx.prepare_geometry(ds, GRID, cfg)
    sets = carrieroi_angles(ds)
    in_roi = tuple(c for c in fp.PICMUS_CYSTS if c.z < GRID.z[-1] - 2 * c.r)
    out = {}

    for name, angles in sets.items():
        p = _parity(ds, GRID, angles, geo, cfg, cysts=in_roi)
        out[name] = p
        assert p["psnr"] > 45.0, f"N_pw={name}: PSNR {p['psnr']:.2f} dB"
        assert p["pearson"] > 0.98, f"N_pw={name}: r {p['pearson']:.4f}"
        for a, b in zip(p["metrics_fx"], p["metrics_64"]):
            assert abs(a["contrast_db"] - b["contrast_db"]) < 1.5, (name, a, b)
            assert abs(a["gcnr"] - b["gcnr"]) < 0.02, (name, a, b)
        # The ring window must hold for every angle set, not just the extremes.
        assert p["res"].ring.worst_margin > 0
        assert p["res"].stats["clipped_taps"] == 0

    # Every extra angle must improve or hold the envelope agreement, never collapse it.
    assert out["5"]["pearson"] > 0.99

    # Side-by-side figure for the 5-angle frame, as the review artefact.
    import matplotlib

    matplotlib.use("Agg")
    import matplotlib.pyplot as plt

    png = Path("host/out/picmus_fp64_vs_fixed.png")
    png.parent.mkdir(parents=True, exist_ok=True)
    p = out["5"]
    fig, ax = plt.subplots(1, 3, figsize=(13.5, 5.2))
    vmin, vmax = float(p["d64"].min()), float(p["d64"].max())
    err = np.abs(p["d_fx"] - p["d64"]) * 10.0
    # Scale the error panel to its 99.9th percentile: the max is set by a handful of
    # speckle nulls, where a 1 % amplitude difference is tens of dB, and letting those
    # set the colour range would black out everything else.
    vmax_err = max(float(np.percentile(err, 99.9)), 1.0)
    for a, img, title, lim in (
        (ax[0], p["d64"], f"ref_fp64  (N_pw={len(sets['5'])})", (vmin, vmax)),
        (ax[1], p["d_fx"], "ref_fixed", (vmin, vmax)),
        (ax[2], err, f"|error| x 10  (max {err.max() / 10:.0f} LSB)", (0.0, vmax_err)),
    ):
        im = a.pcolormesh(GRID.z * 1e3, GRID.x * 1e3, img, cmap="gray",
                          vmin=lim[0], vmax=lim[1], shading="auto")
        a.set_title(title)
        a.set_xlabel("z [mm]")
        a.set_ylabel("x [mm]")
        fig.colorbar(im, ax=a)
    fig.suptitle(
        f"PICMUS 192x768, N_pw=5  PSNR {p['psnr']:.1f} dB  "
        f"r {p['pearson']:.4f}  dz 39.06 um <= lambda/4"
    )
    fig.tight_layout()
    fig.savefig(png, dpi=120)
    assert png.exists() and png.stat().st_size > 10_000


@needs_picmus
def test_parity_for_all_75_angles() -> None:
    """Compounding all 75 angles must not accumulate fixed-point error."""
    ds = open_zea(PICMUS_PATH)
    cfg = fx.FixedConfig()
    grid = fp.Grid.from_roi(-19.05, 19.05, 96, 5.0, 35.0, 768)
    geo = fx.prepare_geometry(ds, grid, cfg)
    in_roi = tuple(c for c in fp.PICMUS_CYSTS if c.z < grid.z[-1] - 2 * c.r)
    p = _parity(ds, grid, np.arange(ds.n_ang), geo, cfg, cysts=in_roi)
    assert p["psnr"] > 45.0, p["psnr"]
    assert p["pearson"] > 0.98, p["pearson"]
    for a, b in zip(p["metrics_fx"], p["metrics_64"]):
        assert abs(a["contrast_db"] - b["contrast_db"]) < 1.5
        assert abs(a["gcnr"] - b["gcnr"]) < 0.02
    # 75 angles of silencing must not overflow the per-angle accumulator.
    assert p["res"].stats["das_peak_counts"] < (1 << fx.ACC_BITS - 1)


@needs_picmus
def test_deep_cyst_parity_needs_a_deeper_roi_than_the_fabric_grid() -> None:
    """PICMUS's second cyst is at 42.9 mm; the 5-35 mm ROI cannot see it.

    That is worth a test rather than a comment: the phantom's deep cyst is outside
    the fabric's documented ROI, so a 5-35 mm frame is not evidence about it. On a
    35-49 mm slab the fixed pipeline still tracks FP64 within the same budget.
    """
    ds = open_zea(PICMUS_PATH)
    cfg = fx.FixedConfig()
    grid = fp.Grid.from_roi(-19.05, 19.05, 192, 35.0, 49.0, 358)
    geo = fx.prepare_geometry(ds, grid, cfg)
    deep = (fp.PICMUS_CYSTS[1],)
    p = _parity(ds, grid, [37], geo, cfg, cysts=deep)
    assert p["psnr"] > 45.0, p["psnr"]
    a, b = p["metrics_fx"][0], p["metrics_64"][0]
    assert abs(a["contrast_db"] - b["contrast_db"]) < 1.5, (a, b)
    assert abs(a["gcnr"] - b["gcnr"]) < 0.02, (a, b)


# -------------------------------------------------------------------- vectors
def test_test_vectors_are_deterministic_and_self_consistent(tmp_path) -> None:
    a = fx.export_test_vectors(tmp_path / "a", n_random=256)
    b = fx.export_test_vectors(tmp_path / "b", n_random=256)
    for key in a:
        if key == "manifest":
            continue
        assert a[key].read_bytes() == b[key].read_bytes(), key
    # The manifest must not embed absolute paths, or it would differ per run.
    assert str(tmp_path) not in (a["manifest"]).read_text()

    z = np.load(tmp_path / "a" / "isqrt.npz")
    # Every vector must fit the 33-bit radicand port the RTL exposes.
    assert int(z["x"].max()) <= (1 << fx.RADICAND_BITS) - 1
    floor = np.array([math.isqrt(int(v)) for v in z["x"]], np.uint32)
    assert np.array_equal(z["y_floor"], floor)
    rounded = floor + ((z["x"].astype(np.int64) - floor.astype(np.int64) ** 2)
                       > floor.astype(np.int64))
    assert np.array_equal(z["y"], rounded.astype(np.uint32))

    lane = np.load(tmp_path / "a" / "das_lane.npz")
    assert lane["tap"].shape == lane["frac"].shape == lane["apod_q15"].shape
    assert lane["frac"].shape[1] == 128                     # a real aperture
    assert lane["ring_even"].shape == lane["ring_odd"].shape == (256, 128)
    assert np.all(lane["rel"] <= 510)
    assert int(lane["rel"].min()) == 0 and int(lane["rel"].max()) == 510
    # Taps span the window, including the last legal pair; apodisation is zero at
    # the aperture edge and non-zero at the centre.
    assert int(lane["rel"].max()) == 510
    assert np.any(lane["apod_q15"] == 0) and np.any(lane["apod_q15"] > 20000)
    # The wrapped don't-care address is poisoned and must never be selected.
    assert lane["ring_even"][0, 0] == -32768
    for key in ("v_q3", "v_q4", "contrib_q6", "acc_q6", "apod_q15", "inside"):
        np.load(tmp_path / "a" / "das_lane.npz")[key].astype(np.int64)  # readable
    a, b = fx.ring_pair(lane["ring_even"], lane["ring_odd"], lane["rel"])
    assert np.array_equal(lane["v_q3"], fx.interp_q3(a, b, lane["frac"]))
    assert np.array_equal(lane["v_q4"], fx.interp_q4(a, b, lane["frac"]))
    sh = fx.APOD_BITS - (fx.ACC_FRAC - fx.INTERP_FRAC)
    want = ((fx.interp_lane(a, b, lane["frac"]).astype(np.int64)
             * lane["apod_q15"] + (1 << (sh - 1))) >> sh)
    assert np.array_equal(lane["contrib_q6"], want)
    assert np.array_equal(lane["acc_q6"], want.sum(axis=1))

    hl = np.load(tmp_path / "a" / "hilbert_log.npz")
    assert hl["taps_q15"].size == fx.N_HILB
    assert hl["log2_lut_q12"].size == fx.N_LOG_LUT + 1
    assert np.array_equal(hl["code"], fx.log_compress_u8(hl["env_mag"], peak=int(hl["peak_mag"][0])))
    # Recompute the quadrature from the exported image and taps, bit for bit.
    assert np.array_equal(hl["q_q4"], fx.hilbert_fir_q15(hl["x_q4"], hl["taps_q15"]).astype(np.int32))
    assert np.array_equal(hl["env_mag"].astype(np.int64),
                          fx.envelope_u8(hl["i_q4"], hl["q_q4"])[0])


def test_manifest_covers_every_vector(tmp_path) -> None:
    paths = fx.export_test_vectors(tmp_path / "v", n_random=32)
    text = paths["manifest"].read_text()
    for key, path in paths.items():
        if key == "manifest":
            continue
        digest = hashlib.sha256(path.read_bytes()).hexdigest()
        assert path.name in text and digest in text, key

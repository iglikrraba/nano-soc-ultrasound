"""Bit-exact integer model of the CPWC fabric datapath.

This file is the specification of record for the fixed-point formats: the RTL is
judged against it, and it is judged against ``ref_fp64``. Nothing inside a datapath
function uses floating point — every stage is integer add, multiply, compare or
arithmetic right shift. Floats appear only where a value is baked into a constant
(the grid→Q6 mapping, the apodisation/Hilbert/log₂ tables, the angle cosines), which
is design time, and those constants are then rounded to integers once.

Pipeline (``docs/architecture/cpcw-datapath.md``, stages 3–10)
--------------------------------------------------------------

===========  ========  ======================  ==================================
stage        format    width                   note
===========  ========  ======================  ==================================
``rf_s``     Q15.0     int16                   input RF, ADC left-justified
``x`` Q9.6 / ``z`` UQ10.6   16-bit             spatial LSB = 1/64 RF sample
``dx``       Q10.6     17-bit signed           one signed coordinate
``dx²+z²``   UQ21.12   33-bit unsigned         ``sqrt`` radicand, no overflow
``r``        UQ11.6    17-bit unsigned         restoring ``sqrt``, 17 stages
``tx``       Q11.6     18-bit signed           ``z·cosθ + (x_p−x_c)·sinθ``
``s``        UQ12.6    18-bit unsigned         sample index, 6-bit fraction
``tap``/``f`` UQ6.0 / UQ0.6                    integer tap + 64-step fraction
``rf_i``     Q15.3     19-bit signed           2-tap linear, w = Q1.15
``apod``     Q1.15     16-bit unsigned         64-entry Hann LUT × row z-gain
``das_acc``  Q26.6     int32                   per-angle, 128-channel sum
``angle_acc`` Q28.4    int32                   compounded, ``das_acc >> 2``
``hilb_q``   Q28.4     int32                   15-tap Type-III, taps Q1.15
``env_pre``  Q28.4→     18-bit signed           CSR barrel shift, clamped
``env_pow``  —         36-bit unsigned [35:0]  ``I²+Q²``
``env_mag``  —         18-bit unsigned [17:0]  integer ``sqrt``
``pixel``    —         uint8                   0.235 dB/LSB, 0 dB = frame peak
===========  ========  ======================  ==================================

Why a 1/64-sample coordinate LSB
--------------------------------
The delay is ~10³ samples, so a millimetre-scaled Q8.8 coordinate (3.9 µm) resolves
only 0.05 sample at 20.8 MHz and 0.12 sample at 31.25 MHz — a 4–10° carrier phase
error, which caps the RF-domain match near 30 dB. Q9.7 (mm) is coarser still. Expressing
geometry in RF *samples* makes ``1 LSB = 1/64 sample`` at any ``f_s``, and makes the
range→sample conversion ``sqrt`` → index a pure reinterpretation rather than a multiply
by ``f_s/c``.

Depth is **unsigned** UQ10.6 (0 … 1,023.98 samples) and lateral is signed Q9.6
(±511.98 samples = ±25.2 mm at 31.25 MHz): a *signed* 16-bit coordinate only reaches
±512 samples, which cannot hold the 896 one-way samples of the 44.15 mm record. The
ratified 1/64 lattice is the accuracy limit: with round-to-nearest everywhere the image
matches FP64 to 0.9 % rms, and each further bit of fraction buys about 6 dB of PSNR
(1/128 would reach ~52 dB) at the cost of a wider radicand and one more ``sqrt`` stage.

Ring window
-----------
The RF ring holds **512 samples per channel per angle** and is addressed
circularly: ``k[8:0]`` selects the sample, ``k[8:1]`` the Even/Odd row, and the
interpolator's second address wraps as ``(j + 1) mod 256``. Fill is governed by a
per-row, two-sided monotonic watermark

    ``floor(row_max[z]) + 1 <= write_k <= floor(row_min[z]) + 511``

where ``row_min``/``row_max`` are the active-tap extremes of output row ``z``.
``write_k`` only ever increases, so the window slides monotonically down the
record and no cross-slab prefetch is needed. Measured delay spans for a 128-row
slab are **298 samples** at 20.832 MHz and **447.6** at 31.25 MHz with the ±16°
transmit tilt folded in (450.0 on the recorded ±18° in-vivo delays). A 192-row
slab at 31.25 MHz needs 549.6 and would clip — that measurement, not convenience,
is what fixes the slab at 128 rows. ``tx_delay_offset`` is the window start
re-derived from the row, never the file's ``initial_times``.

Command line (writes ``host/out/picmus_fp64_vs_fixed.png``)::

    uv run python -m host.ref_fixed [path.hdf5]
"""

from __future__ import annotations

import hashlib
import sys
import time
from dataclasses import dataclass
from pathlib import Path

import numpy as np

__all__ = [
    # formats
    "COORD_FRAC",
    "RADICAND_BITS",
    "ROOT_BITS",
    "ACC_FRAC",
    "COMP_FRAC",
    "N_APOD_LUT",
    "N_HILB",
    "DB_PER_LSB",
    "INV_Z_SHIFT",
    "HILB_BAND",
    "ENV_CLAMP_MIN",
    "ENV_CLAMP_MAX",
    # primitive stages
    "quantize_rf_int16",
    "isqrt_nonrestoring",
    "isqrt",
    "bit_length",
    "hann_apod_lut_q15",
    "hilbert_taps_q15",
    "hilbert_gain_db",
    "log2_lut_q12",
    "log2_q12",
    "interp_q3",
    "interp_q4",
    "interp_lane",
    "ring_pair",
    "hilbert_fir_q15",
    "envelope_u8",
    "log_compress_u8",
    # pipeline
    "FixedConfig",
    "Geometry",
    "RingStats",
    "FixedResult",
    "prepare_geometry",
    "beamform_fixed",
    "theoretical_delay_spans",
    # metrology / vectors
    "psnr_db",
    "pearson",
    "export_test_vectors",
]

# ------------------------------------------------------------------ Q formats
COORD_FRAC = 6          # spatial LSB = 1/64 RF sample
COORD_BITS = 16         # lateral Q9.6 signed (±511.98 samples), ±19.05 mm at 31.25 MHz
Z_BITS = 16             # depth UQ10.6 unsigned (0 … 1,023.98 samples), 44.15 mm
X_MAX_Q6 = ((1 << (COORD_BITS - 1 - COORD_FRAC)) - 1) << COORD_FRAC
Z_MAX_Q6 = ((1 << (Z_BITS - COORD_FRAC)) - 1) << COORD_FRAC
RADICAND_BITS = 33      # (x² + z²) in UQ21.12
ROOT_BITS = 17          # sqrt result, UQ11.6
IDX_FRAC = 6            # sample index fraction, UQ12.6
IDX_BITS = 18
SAMPLE_BITS = 16
INTERP_FRAC = 3         # rf_i  Q15.3 (19-bit) — adopted; see INTERP_FRAC_Q4
INTERP_FRAC_Q4 = 4      # rf_i  Q15.4 (20-bit) — reference only (1 DSP/lane)
ACC_FRAC = 6            # das_acc Q26.6
COMP_FRAC = 4           # angle_acc Q28.4
ACC_BITS = 32
N_APOD_LUT = 64         # 64-entry Q1.15 Hann window
APOD_BITS = 15
N_HILB = 15             # 15-tap Type-III Hilbert
HILB_FRAC = 15          # taps Q1.15
HILB_BAND = (0.14, 0.43)  # cycles/sample; covers 31.25 MHz carotid (0.3963) too
ENV_IN_BITS = 18        # env_pre, signed
ENV_CLAMP_MIN = -(1 << (ENV_IN_BITS - 1))
ENV_CLAMP_MAX = (1 << (ENV_IN_BITS - 1)) - 1
ENV_POW_BITS = 36       # I² + Q² ≤ 2·2³⁴, exactly 36 bits [35:0]
ENV_SQRT_STAGES = 18    # root bits produced by the shared sqrt core
ENV_MAG_BITS = 18       # env_mag port width [17:0]
N_LOG_LUT = 64          # piecewise-linear log₂ segments over [1, 2)
LOG_LUT_FRAC = 12
DB_PER_LSB = 0.235      # clinical 60 dB over 256 codes
DB_PER_LSB_DEBUG = 0.47

# Per-row reciprocal used to replace the apodisation divide by (z · 64).
# ``INV_Z_SHIFT`` is the fractional width of 1/z_q6; the lane multiplies
# (dx·f2) >> 6 by it in 18×19 mode. Measured: S = 22 gives a 10-bit reciprocal and
# <1 index step of error with no parity cost (+0.18 dB PICMUS, +0.03 dB carotid);
# S = 30 gives an 18-bit reciprocal and <0.01 step. S = 22 is adopted.
INV_Z_SHIFT = 22       # adopted: 10-bit 1/z_q6, index error < 1 step, no parity cost
INV_Z_SHIFT_EXACT = 30  # 18-bit reciprocal, exact to <0.01 index step
IDX_PRESTAGE = 6       # (dx·f2) >> 6 before the reciprocal multiply, 18-bit operand

_RADICAND_MAX = (1 << RADICAND_BITS) - 1
_ROOT_MAX = (1 << ROOT_BITS) - 1


def _as_int(name: str, arr) -> np.ndarray:
    a = np.asarray(arr)
    if not np.issubdtype(a.dtype, np.integer):
        raise TypeError(f"{name} must be integer inside the datapath, got {a.dtype}")
    return a


# ------------------------------------------------------------------- stage 1
def quantize_rf_int16(samples, scale: float | None = None) -> np.ndarray:
    """Quantise RF to Q15.0 int16, full scale without clipping.

    Integer input passes through untouched (``tue-carotid`` is already int16).
    A normalised (±1) float record is scaled by ``32767``; anything else by
    ``32767/peak``. Rounding is half-away-from-zero (what an ADC + shift does),
    and the result saturates instead of wrapping.
    """
    s = np.asarray(samples)
    if np.issubdtype(s.dtype, np.integer):
        return np.clip(s, -32768, 32767).astype(np.int16)
    f = s.astype(np.float64)
    if scale is None:
        peak = float(np.abs(f).max()) if f.size else 0.0
        scale = 32767.0 if peak <= 1.0 else 32767.0 / peak
    q = np.where(f >= 0.0, np.floor(f * scale + 0.5), np.ceil(f * scale - 0.5))
    return np.clip(q, -32768, 32767).astype(np.int16)


# ------------------------------------------------------------------- stage 3
def isqrt_nonrestoring(x, nbits: int = ROOT_BITS,
                       round_to_nearest: bool = False,
                       radicand_bits: int | None = None) -> np.ndarray:
    """Exact integer ``floor(sqrt(x))`` by radix-2 non-restoring recurrence.

    ``nbits`` in / ``nbits`` out: the loop runs one stage per output bit, so this is
    literally the 17-stage pipeline the fabric implements (one bit per clock), just
    unrolled over an array.

    ``radicand_bits`` is the width of the hardware port, which is not always
    ``2 * nbits``: the DAS instance is a 33-bit radicand into a 17-bit root, while
    the envelope instance is 37 bits into 18. Checking against the port width is
    the point — ``2 * nbits`` would quietly accept a value the fabric cannot take.
    """
    x = _as_int("radicand", x)
    if np.any(x < 0):
        raise ValueError("radicand must be unsigned")
    if radicand_bits is None:
        radicand_bits = 2 * nbits
    if np.any(x > (1 << radicand_bits) - 1):
        raise ValueError(f"radicand exceeds {radicand_bits} bits")
    rem = np.zeros(x.shape, np.int64)
    root = np.zeros(x.shape, np.int64)
    for stage in range(nbits - 1, -1, -1):
        rem = (rem << 2) | ((x >> (2 * stage)) & 3)
        trial = (root << 2) | 1
        ge = rem >= trial
        rem -= np.where(ge, trial, 0)
        root = (root << 1) | ge
    if round_to_nearest:
        # (r+½)² ≤ x  ⇔  x − r² ≥ r + ¼, and all terms are integers.
        root = root + (((x - root * root) > root).astype(np.int64))
        # x = 2^(2N)-1 makes the nearest integer 2^N, one bit past the port.
        # The RTL clamps the increment instead of wrapping to zero; mirror it.
        root = np.minimum(root, (1 << nbits) - 1)
    return root


def isqrt(x, round_to_nearest: bool = True) -> np.ndarray:
    """``sqrt(x)`` for a 33-bit radicand as a 17-bit integer (Q10.6 samples).

    With ``round_to_nearest`` the result is the integer nearest ``sqrt(x)``, which
    costs one compare-and-increment after the 17 stages (the RTL spends one extra
    cycle). Rounding matters here: a *truncated* root carries a systematic −½ LSB on
    every pixel, and the 2-tap interpolator's gain depends on the fractional delay,
    so that bias turns into a visible gain error rather than a harmless range shift.
    """
    return isqrt_nonrestoring(x, ROOT_BITS, round_to_nearest,
                              radicand_bits=RADICAND_BITS)


def bit_length(x) -> np.ndarray:
    """``floor(log2(x)) + 1`` for unsigned x, 0 for x = 0 — the priority encoder."""
    x = _as_int("x", x)
    out = np.zeros(x.shape, np.int64)
    for k in range(ENV_MAG_BITS + 1):
        out = np.where(x >> k, k + 1, out)
    return out


# ------------------------------------------------------- design-time tables
def hann_apod_lut_q15(n: int = N_APOD_LUT) -> np.ndarray:
    """64-entry Q1.15 Hann window, bin centres at ``(i + ½)/n``.

    The per-pixel argument is ``|dx| / (z/2F#)``, so the table spans exactly the
    half aperture and the last entry is the near-zero edge, not zero.
    """
    i = np.arange(n)
    w = 0.5 * (1.0 + np.cos(np.pi * (i + 0.5) / n))
    q = np.round(w * 32767.0).astype(np.int32)
    q[0] = 32767
    return q


def hilbert_taps_q15(n: int = N_HILB, band: tuple[float, float] = HILB_BAND) -> np.ndarray:
    """15-tap Type-III antisymmetric Hilbert FIR, Q1.15, band-optimised.

    Odd length, antisymmetric, zero at DC and at Nyquist: only the four odd offsets
    ±1, ±3, ±5, ±7 carry energy, so eight non-zero taps and four unique magnitudes.

    Truncating the ideal ``2/(πn)`` series and windowing it leaves ±3 dB of passband
    ripple at 15 taps, which would show up as envelope modulation and wreck the
    parity budget. Instead the four magnitudes are fitted by least squares so that
    ``2·Σ g_k sin(ωk) = 1`` — unit gain *and* exactly −90° — across ``band`` (in
    cycles per sample). That is a 4-parameter linear system. The adopted band is
    ``[0.14, 0.43] f_s``: it covers both probes' 60–70 % fractional bandwidth around
    ``f_c = f_s/4`` **and** the in-vivo carotid's 0.3963 cycles/sample, which the
    earlier ``[0.14, 0.36]`` fit responded to 0.4 dB down. Outside the band it rolls
    off, which is harmless: the RF is bandpass, and DC/Nyquist are nulled by the
    Type-III structure anyway.

    The analytic gain at the band centre is then forced to exactly ``2^15`` in
    integers, so the quantised tap set stays bit-exactly unit gain.
    """
    if n % 2 != 1:
        raise ValueError("Type-III Hilbert needs an odd length")
    c = (n - 1) // 2
    odd = np.arange(1, c + 1, 2)                     # 1, 3, 5, 7
    w = 2.0 * np.pi * np.linspace(band[0], band[1], 256)
    g = np.linalg.lstsq(np.sin(np.outer(w, odd)), np.full(w.size, 0.5), rcond=None)[0]
    taps = np.zeros(n, np.int64)
    taps[c + odd] = np.round(g * 32768.0)
    # Solve the analytic gain exactly: 2(t₁ − t₃ + t₅ − t₇) = 2¹⁵  ⇔
    # t₁ = 2¹⁴ + t₃ − t₅ + t₇. Absorbing the residual in t₁ keeps the tap set
    # perfectly antisymmetric (a ±1 nudge on one side would not) and moves the
    # least-squares optimum by 2 LSB in 20,000.
    taps[c + 1] = (1 << 14) + taps[c + 3] - taps[c + 5] + taps[c + 7]
    taps[c - odd] = -taps[c + odd]
    if taps[c] != 0:  # pragma: no cover - defensive
        raise RuntimeError("Type-III centre tap must be zero")
    return taps.astype(np.int32)


def hilbert_gain_db(taps: np.ndarray, omega: np.ndarray) -> np.ndarray:
    """``|H(e^{jω})|`` of an antisymmetric tap set, in dB (diagnostics).

    For antisymmetry the response is ``−2j·Σ_{k>0} h_k sin(ωk)``, so the magnitude
    is ``2|Σ_{k>0} h_k sin(ωk)|`` — not twice the sum over every tap.
    """
    c = (taps.size - 1) // 2
    k = np.arange(1, c + 1, 2)
    h = taps.astype(np.float64) / 32768.0
    mag = np.abs(2.0 * np.sum(h[c + k] * np.sin(np.outer(omega, k)), axis=1))
    return 20.0 * np.log10(np.maximum(mag, 1e-12))


def log2_lut_q12(n: int = N_LOG_LUT) -> np.ndarray:
    """Breakpoints of ``log2(1 + f)`` on ``f = i/n``, Q3.12 (0 … 4096).

    ``n + 1`` entries: the last one is ``log2(2) = 4096`` exactly, which is what makes
    the piecewise-linear interpolation continuous across octaves.
    """
    f = np.arange(n + 1) / n
    return np.round(4096.0 * np.log2(1.0 + f)).astype(np.int64)


_LOG2_LUT = log2_lut_q12()
_APOD_LUT = hann_apod_lut_q15()
_HILB_TAPS = hilbert_taps_q15()


def log2_q12(m) -> np.ndarray:
    """``log2(m)`` in Q3.12 for unsigned ``m > 0``: exponent + linear mantissa LUT."""
    m = _as_int("m", m)
    if np.any(m <= 0):
        raise ValueError("log2 of a non-positive magnitude")
    e = bit_length(m) - 1
    sh = np.maximum(e - LOG_LUT_FRAC, 0)
    f12 = np.where(e >= LOG_LUT_FRAC, m >> sh, m << (LOG_LUT_FRAC - e)) & 0xFFF
    seg = f12 >> 6
    rest = f12 & 63
    lo = _LOG2_LUT[seg]
    hi = _LOG2_LUT[seg + 1]
    frac = lo + (((hi - lo) * rest) >> 6)
    return (e << LOG_LUT_FRAC) + frac


# ------------------------------------------------------------------- stage 4
def ring_pair(even: np.ndarray, odd: np.ndarray, tap: np.ndarray) -> tuple[np.ndarray, np.ndarray]:
    """The two samples an interpolator needs, from the Odd/Even banks.

    ``even[j, e]`` holds record sample ``2j`` of channel ``e`` and ``odd[j, e]``
    sample ``2j+1``, both relative to the ring window start. ``tap`` is
    ``(..., n_el)`` — one address per channel, because the delay depends on the
    element. Because the banks are physically separate, a consecutive pair always
    comes from two different banks, which is what lets the ring write port run
    without contending with the DAS read port. ``tap`` must be in ``[0, 510]``:
    index 511 would need ``even[256]``, which does not exist.
    """
    tap = _as_int("tap", tap)
    if np.any(tap < 0) or np.any(tap > 510):
        raise ValueError("ring tap outside [0, 510]")
    if tap.shape[-1] != even.shape[1]:
        raise ValueError("tap must carry one address per channel")
    rows = even.shape[0]
    j = tap >> 1
    sel = (tap & 1).astype(bool)
    e = np.arange(even.shape[1])
    # Circular ring: the interpolator's second address is (j + 1) mod 256, never a
    # clamp. For tap = 510 the mux selects the even bank, so this wrapped address
    # is a don't-care; generating the wrap (rather than clamping or reading past
    # the bank) is what the fabric's k[8:1] adder does, and exercising it proves
    # the wrap is harmless.
    j1 = (j + 1) & (rows - 1)
    ev = even[j, e]
    od = odd[j, e]
    a = np.where(sel, od, ev)
    b = np.where(sel, even[j1, e], od)
    return a, b


def interp_q4(a, b, frac) -> np.ndarray:
    """2-tap linear interpolation, ``frac`` a 6-bit fraction → Q15.4 output.

    Factored form of ``(a·(32768−f15) + b·f15 + 1024) >> 11`` with
    ``f15 = frac << 9``::

        ((a << 6) + (b - a)·frac + 2) >> 2

    ``a << 6`` is ``a·64`` and the ``>> 2`` turns it into ``a·16``; the ``+2`` is
    half an output LSB, i.e. ``+0.125 LSB`` of the Q15.0 input, so exact ties round
    toward ``+∞``. The identity is asserted bit-exact for negative and positive
    inputs by ``test_interpolation_factorisation_is_bit_exact``.
    """
    a = _as_int("a", a).astype(np.int64)
    b = _as_int("b", b).astype(np.int64)
    frac = _as_int("frac", frac).astype(np.int64)
    return ((a << 6) + (b - a) * frac + 2) >> 2


def interp_q3(a, b, frac) -> np.ndarray:
    """2-tap linear interpolation → Q15.3 output (19-bit, the adopted lane format).

    ``((a << 6) + (b - a)·frac + 4) >> 3``: ``a·8`` plus one bit less fraction than
    Q15.4. Q15.3 of a full-scale int16 reaches ``32767·8 = 262,136 < 2^18``, so the
    result fits 19-bit signed and the ``rf_i·apod`` multiply stays in the DSP's
    ``18×19`` mode (0.5 block/lane) instead of ``20×24`` (1.0 block/lane). The
    rounding adder is 4, again half an output LSB toward ``+∞``.
    """
    a = _as_int("a", a).astype(np.int64)
    b = _as_int("b", b).astype(np.int64)
    frac = _as_int("frac", frac).astype(np.int64)
    return ((a << 6) + (b - a) * frac + 4) >> 3


def interp_lane(a, b, frac) -> np.ndarray:
    """The adopted interpolator: Q15.3 when ``INTERP_FRAC == 3``, else Q15.4."""
    return interp_q3(a, b, frac) if INTERP_FRAC == 3 else interp_q4(a, b, frac)


# ------------------------------------------------------------------- stage 8
def hilbert_fir_q15(x_q4, taps: np.ndarray | None = None) -> np.ndarray:
    """Quadrature of a compounded image column-wise, Q28.4 in and out.

    ``x`` is ``(nx, nz)``; the FIR runs along ``nz`` (axial) and is **centred**: the
    taps are applied as ``Q[n] = Σ h[j]·x[n − (j−7)]``, so output row ``n`` needs
    rows ``n−7 … n+7``. The fabric gets those from the 16-row line buffer, which is
    why the output stream lags the accumulator by 7 rows while the *content* stays
    aligned to the grid — ``I[n] = x[n]`` and ``Q[n] = H(x)[n]`` describe the same
    instant. (A causal FIR without that buffer would need ``I`` delayed by 7, and
    mixing the two costs ~6 dB of parity.)

    Zero padding fills the missing future rows, so the first and last 7 output rows
    are transient and are excluded from metrology.
    """
    x_q4 = _as_int("x_q4", x_q4)
    taps = _HILB_TAPS if taps is None else _as_int("taps", taps)
    nz = x_q4.shape[1]
    c = taps.size // 2
    acc = np.zeros(x_q4.shape, np.int64)
    xw = x_q4.astype(np.int64)      # promote first: h·x overflows int32 at 2^17 counts
    for j, h in enumerate(taps):
        if h == 0:
            continue
        d = j - c
        if d == 0:
            acc += int(h) * xw
        elif d > 0:  # y[n] = x[n - d]
            acc[:, d:] += int(h) * xw[:, : nz - d]
        else:  # y[n] = x[n + |d|] — future rows, buffered by the line buffer
            acc[:, : nz + d] += int(h) * xw[:, -d:]
    return (acc + (1 << (HILB_FRAC - 1))) >> HILB_FRAC


# ------------------------------------------------------------------ stage 9/10
def envelope_u8(i_q4, q_q4, w_in: int = ENV_IN_BITS,
                gain_shift: int | None = None,
                ref_peak: int | None = None):
    """Envelope + peak-relative 8-bit log compression.

    ``i``/``q`` (Q28.4) are barrel-shifted into signed 18-bit, **symmetrically
    clamped** to ``[-131072, +131071]``, squared (36-bit accumulation), rooted with
    the same integer ``sqrt`` core, and mapped by ``log2`` relative to the peak at
    0.235 dB/LSB. Returns ``(mag, code, shift, peak_mag)``.

    ``gain_shift=None`` derives the smallest shift that keeps the frame peak inside
    18 bits (the CSR value the driver would program). Passing an explicit
    ``gain_shift`` models the hardware's programmed value: too small a shift
    saturates instead of wrapping, which is the difference between a clipped image
    and a corrupted one. The datapath requires **GAIN_SHIFT >= 5** for the clinical
    range; the pathological full-scale bound is derived in ``cpcw-datapath.md``.
    """
    i_q4 = _as_int("i_q4", i_q4)
    q_q4 = _as_int("q_q4", q_q4)
    peak = int(max(np.abs(i_q4).max(initial=0), np.abs(q_q4).max(initial=0)))
    if gain_shift is None:
        shift = max(0, peak.bit_length() - (w_in - 1))
    else:
        shift = int(gain_shift)
        if shift < 0 or shift > 31:
            raise ValueError("GAIN_SHIFT outside 0..31")
    # Explicit symmetric saturation: an 18-bit two's-complement wrap would turn a
    # bright sample dark (and vice versa), which is unrecoverable downstream.
    i18 = np.clip(i_q4 >> shift, ENV_CLAMP_MIN, ENV_CLAMP_MAX)
    q18 = np.clip(q_q4 >> shift, ENV_CLAMP_MIN, ENV_CLAMP_MAX)
    power = i18.astype(np.int64) ** 2 + q18.astype(np.int64) ** 2
    if power.size and int(power.max()) >= (1 << ENV_POW_BITS):   # pragma: no cover
        raise AssertionError("I²+Q² exceeded 36 bits")
    mag = isqrt_nonrestoring(power, ENV_SQRT_STAGES, round_to_nearest=True,
                             radicand_bits=ENV_POW_BITS)
    if mag.size and int(mag.max()) >= (1 << ENV_MAG_BITS):       # pragma: no cover
        raise AssertionError("env_mag exceeded its 18-bit port")
    code = log_compress_u8(mag, peak=ref_peak, db_per_lsb=DB_PER_LSB)
    return mag, code, shift, int(mag.max(initial=0))


def log_compress_u8(mag, peak: int | None = None,
                    db_per_lsb: float = DB_PER_LSB) -> np.ndarray:
    """Map an 18-bit envelope to ``uint8`` codes, 0 dB at ``peak``.

    ``code = 255 + (6.0206 / db_per_lsb)·log₂(m/peak)`` with the slope held as a
    Q16 integer constant, so the mapping is integer end-to-end. 0.235 dB/LSB puts
    60.16 dB in 256 codes; 0.47 dB/LSB is the 120 dB debug mode.

    ``peak`` is the single-pass in-frame peak when omitted. Passing it explicitly is
    the hardware's **1-frame lagged** normalization (``LOG_REF_PEAK``): frame N is
    compressed against frame N−1's ``FRAME_PEAK_ENV``, so the frame peak is known
    before the first pixel is written and no extra DDR3 pass is needed.
    """
    mag = _as_int("mag", mag)
    peak = int(mag.max(initial=0)) if peak is None else int(peak)
    if peak <= 0:
        return np.zeros(mag.shape, np.uint8)
    # 6.0206 dB per octave, 4096 LSB per octave in log2_q12 -> Q16 slope.
    slope = int(round(6.020599913279624 / db_per_lsb * 16.0))
    m = np.maximum(mag.astype(np.int64), 1)
    delta = log2_q12(m) - log2_q12(np.array([peak]))
    code = 255 + ((delta * slope + (1 << 15)) >> 16)
    return np.clip(code, 0, 255).astype(np.uint8)


# --------------------------------------------------------------- configuration
@dataclass(frozen=True)
class FixedConfig:
    """Pipeline options. Defaults are the ratified configuration.

    ``slab_rows`` is the depth granularity at which ``tx_delay_offset`` is
    re-derived; it must keep the in-slab delay span under 510 ring samples.
    ``require_lambda_4`` enforces the axial oversampling the image-domain Hilbert
    needs (``dz <= λ/4``); turn it off only to demonstrate the failure.
    """

    f_number: float = 1.5
    slab_rows: int = 128
    db_per_lsb: float = DB_PER_LSB
    rf_scale: float | None = None
    require_lambda_4: bool = True
    inv_z_shift: int = INV_Z_SHIFT
    gain_shift: int | None = None
    ref_peak: int | None = None

    def __post_init__(self) -> None:
        if self.f_number <= 0:
            raise ValueError("f_number must be positive")
        if self.slab_rows < 8:
            raise ValueError("slab_rows must be at least 8")
        if self.db_per_lsb <= 0:
            raise ValueError("db_per_lsb must be positive")
        if not 18 <= self.inv_z_shift <= 40:
            raise ValueError("inv_z_shift outside the useful 18..40 range")


@dataclass
class Geometry:
    """Angle-independent half of the pipeline: coordinates, delays and apodisation.

    Cached because ``sqrt(dx²+z²)`` and the Hann weights do not depend on the
    steering angle, so a 5-angle frame pays for them once instead of five times.
    Every field is integer; ``x_q6``/``xe_q6`` are Q9.6 and ``z_q6`` UQ10.6, i.e.
    1/64-sample units whichever width carries them.
    """

    x_q6: np.ndarray
    z_q6: np.ndarray
    xe_q6: np.ndarray
    xc_q6: int
    dx_q6: np.ndarray          # (nx, n_el) |x_p - x_e|
    r_q6: np.ndarray           # (nx, nz, n_el) sqrt(dx²+z²), 17-bit
    w_q15: np.ndarray          # (nx, nz, n_el) apodisation × row gain, int16
    row_apod: np.ndarray       # (nz, 64) the same window at row rate, Q1.15
    active: np.ndarray         # (nx, nz, n_el) bool
    gain_q15: np.ndarray       # (nz,) row z-gain
    f2_q12: int
    seconds: float

    @property
    def gain(self) -> np.ndarray:
        """Row gain as float, for applying the identical control to a float image."""
        return self.gain_q15.astype(np.float64) / 32768.0


@dataclass(frozen=True)
class RingStats:
    """Ring-window evidence: where each row's window sat and how it fit.

    ``base``/``tap_min``/``tap_max``/``span``/``margin`` are per **row** (n_ang, nz),
    not per slab: the ring is circular and the watermark advances one row at a time.
    """

    slab_rows: int
    base: np.ndarray            # (n_ang, nz) oldest resident record sample
    tap_min: np.ndarray         # (n_ang, nz) active tap, ring-relative
    tap_max: np.ndarray
    span: np.ndarray
    margin: np.ndarray          # 510 - span
    n_ax: int

    @property
    def worst_span(self) -> int:
        return int(self.span.max(initial=0))

    @property
    def worst_margin(self) -> int:
        return int(self.margin.min(initial=510))


@dataclass(frozen=True)
class FixedResult:
    """One compounded frame through the integer pipeline."""

    i_q4: np.ndarray            # Q28.4 int32, in-phase
    q_q4: np.ndarray            # Q28.4 int32, quadrature (Hilbert FIR)
    env_mag: np.ndarray         # 19-bit unsigned, measured *after* the CSR shift
    display: np.ndarray         # uint8, 0.235 dB/LSB
    row_gain: np.ndarray        # (nz,) float, the control applied to weights
    ring: RingStats
    env_shift: int              # CSR barrel shift into 18-bit, log2
    stats: dict

    @property
    def envelope(self) -> np.ndarray:
        """``sqrt(I²+Q²)`` in Q28.4 counts, undo the CSR shift.

        Metrology must use this, not ``env_mag``: the display is peak-normalised so
        the barrel shift cancels there, but a raw amplitude comparison that ignores
        ``2**env_shift`` reports a 4x error the moment 75 angles push the peak past
        18 bits.
        """
        return self.env_mag.astype(np.float64) * float(1 << self.env_shift)


# ------------------------------------------------------------------ geometry
def _q6(metres, fs: float, c: float) -> np.ndarray:
    """Metres → 1/64-sample units. Design time only (one rounding per coordinate)."""
    return np.round(np.asarray(metres, np.float64) * (fs / c) * (1 << COORD_FRAC)).astype(np.int64)


def _slab_ranges(nz: int, rows: int):
    for z0 in range(0, nz, rows):
        yield z0, min(z0 + rows, nz)


def prepare_geometry(ds, grid, cfg: FixedConfig | None = None) -> Geometry:
    """Build the delay and apodisation fields for a grid.

    ``x``/``z`` are rounded onto the 1/64-sample coordinate lattice; that rounding
    is the only place a float touches a coordinate, and it is worth 1.16 µm at
    20.8 MHz. Depth is **unsigned** (UQ10.6): a signed 16-bit coordinate reaches only
    ±512 samples, which cannot hold the 896 one-way samples of a 44.15 mm record at
    31.25 MHz. Lateral stays signed Q9.6 (±511.98 samples = ±25 mm at 31.25 MHz).
    """
    cfg = cfg or FixedConfig()
    t0 = time.perf_counter()
    nx, nz = grid.shape
    n_el = ds.n_el
    x_q6 = _q6(grid.x, ds.fs, ds.c)
    z_q6 = _q6(grid.z, ds.fs, ds.c)
    xe_q6 = _q6(ds.element_x, ds.fs, ds.c)
    xc_q6 = int(round(float(np.mean(ds.element_x)) * ds.fs / ds.c * (1 << COORD_FRAC)))
    if np.any(z_q6 <= 0):
        raise ValueError("every grid depth must be positive")
    if int(np.abs(x_q6).max()) > X_MAX_Q6:
        raise ValueError("grid lateral coordinate overflows Q9.6 (±511.98 samples)")
    if int(z_q6.max()) > Z_MAX_Q6:
        raise ValueError("grid depth overflows UQ10.6 (1,023.98 one-way samples)")

    dx = np.abs(x_q6[:, None] - xe_q6[None, :])                     # (nx, n_el) Q6
    if int((dx * dx).max()) >= (1 << 62):                           # pragma: no cover
        raise ValueError("dx² overflow")
    f2 = int(round(2.0 * cfg.f_number * 4096.0))                    # 2F# in Q12

    r_q6 = np.empty((nx, nz, n_el), np.uint32)
    w_q15 = np.empty((nx, nz, n_el), np.int16)
    row_apod = np.empty((nz, N_APOD_LUT), np.int16)
    active = np.empty((nx, nz, n_el), bool)
    gain = np.empty(nz, np.int32)
    ixc = int(np.argmin(np.abs(grid.x - float(np.mean(ds.element_x)))))

    dx2 = (dx * dx)[:, None, :]                                     # (nx, 1, n_el)
    num = dx * f2                                                   # (nx, n_el), ≤ 30 bit
    for z0, z1 in _slab_ranges(nz, cfg.slab_rows):
        zs = z_q6[z0:z1]
        rad = dx2 + (zs * zs)[None, :, None]
        if int(rad.max()) > _RADICAND_MAX:
            raise ValueError(f"sqrt radicand exceeds {RADICAND_BITS} bits")
        r = isqrt(rad)
        if int(r.max()) > _ROOT_MAX:
            raise ValueError(f"sqrt root exceeds {ROOT_BITS} bits")
        r_q6[:, z0:z1, :] = r

        # |dx|/half with half = z/2F#; index = 64·t, saturating at the edge bin.
        # The divide by (z·64) is replaced by a per-row reciprocal:
        #     index = (|dx|·f2 · inv_z) >> (S + 6),  inv_z = 2^S / z_q6
        # which is the fabric's row-rate constant and removes a divider from the
        # lane. S = 30 is exact to <0.01 index step; S = 22 loses <0.9 step.
        inside = num[:, None, :] <= (zs[None, :, None] << 12)
        inv_z = (1 << cfg.inv_z_shift) // zs                        # (R,)
        # The numerator is pre-shifted so the lane multiply is 18×18: dropping the
        # low 6 bits costs < 1e-3 of an index step (the quotient never exceeds 64).
        num_lo = num >> IDX_PRESTAGE                                # ≤ 18 bits
        index = ((num_lo[:, None, :] * inv_z[None, :, None])
                 >> (cfg.inv_z_shift + COORD_FRAC - IDX_PRESTAGE))
        index = np.minimum(N_APOD_LUT - 1, index)
        w = np.where(inside, _APOD_LUT[index], 0)
        raw = w[ixc].sum(axis=1)                                    # (R,) Σ_e w
        if np.any(raw[raw > 0] == 0):                               # pragma: no cover
            raise AssertionError("empty aperture")
        g = np.where(raw > 0, (1 << 30) // np.maximum(raw, 1), 32767).astype(np.int64)
        g = np.minimum(g, 32767)
        gain[z0:z1] = g
        # The 64-entry row window: hann[i]·z_gain, computed once per row. The lane
        # then does one multiply (rf_i · row_apod) instead of two, which is what
        # saves 8 DSP blocks (16 lanes × 0.5).
        row_apod[z0:z1] = np.minimum(
            (_APOD_LUT.astype(np.int64)[None, :] * g[:, None]) >> APOD_BITS, 32767
        ).astype(np.int16)
        rows = np.arange(z1 - z0)[None, :, None]
        wp = row_apod[z0:z1][rows, index]
        w_q15[:, z0:z1, :] = np.where(inside, wp, 0).astype(np.int16)
        active[:, z0:z1, :] = inside

    return Geometry(
        x_q6=x_q6, z_q6=z_q6, xe_q6=xe_q6, xc_q6=xc_q6, dx_q6=dx,
        r_q6=r_q6, w_q15=w_q15, row_apod=row_apod, active=active, gain_q15=gain,
        f2_q12=f2, seconds=time.perf_counter() - t0,
    )


def _tx_q6(geo: Geometry, z_q6: np.ndarray, cos_q21: int, sin_q21: int) -> np.ndarray:
    """Transmit leg ``z·cosθ + (x_p−x_c)·sinθ`` in Q6 samples, ``(nx, nz)``.

    ``cos``/``sin`` are programmed per angle in Q2.21. Q1.15 is not enough: 1 LSB of a
    Q1.15 cosine is 3·10⁻⁵, which at 1,000 samples of delay is 0.03 samples — twice the
    1/64-sample delay lattice, and it lands as a systematic range bias. The two
    multiplies run once per *pixel*, not per channel, so the extra coefficient width
    costs two DSP blocks, not two per lane.
    """
    z = z_q6.astype(np.int64)
    xc = (geo.x_q6 - geo.xc_q6).astype(np.int64)
    return (z[None, :] * cos_q21 + xc[:, None] * sin_q21 + (1 << 20)) >> 21


def _angle_q21(theta: float) -> tuple[int, int]:
    """``cos``/``sin`` as Q2.21 integers (host-programmed CSR, one pair per angle)."""
    q = 1 << 21
    return (int(round(np.cos(theta) * q)), int(round(np.sin(theta) * q)))


# ------------------------------------------------------------------- the DAS
def _das_rows(geo: Geometry, rf_q: np.ndarray, z0: int, z1: int, bit: np.ndarray,
              write_k_prev: int) -> tuple[np.ndarray, np.ndarray, np.ndarray,
                                          np.ndarray, np.ndarray, int, int]:
    """One angle, one block of output rows: circular ring, interpolate, apodise, sum.

    The ring is addressed as ``k[8:0]``: ``k & 1`` selects Even/Odd and ``k[8:1]``
    the row, so the interpolator pair is always in two banks and the second address
    wraps as ``(j + 1) mod 256``. Fill is governed by the two-sided monotonic
    watermark ``floor(row_max[z]) + 1 <= write_k <= floor(row_min[z]) + 511``;
    ``write_k`` is carried across slabs so the window only advances.

    Returns ``(acc, base, tap_min, tap_max, clipped, write_k_last)`` where ``acc``
    is the ``(nx, R)`` Q26.6 partial sum and the rest is per-row ring evidence.
    """
    r = geo.r_q6[:, z0:z1, :].astype(np.int64)
    act = geo.active[:, z0:z1, :]
    w = geo.w_q15[:, z0:z1, :].astype(np.int64)

    s = r + bit[:, z0:z1, None]                     # absolute UQ12.6 index
    tap = s >> IDX_FRAC
    frac = (s & ((1 << IDX_FRAC) - 1)).astype(np.int32)

    nx, rows = tap.shape[0], tap.shape[1]
    acc = np.empty((nx, rows), np.int64)
    base = np.empty(rows, np.int64)
    lo_rel = np.empty(rows, np.int64)
    hi_rel = np.empty(rows, np.int64)
    big = np.int64(1 << 24)
    clipped = 0
    wk = int(write_k_prev)
    sh = APOD_BITS - (ACC_FRAC - INTERP_FRAC)
    for i in range(rows):
        t = tap[:, i, :]
        a = act[:, i, :]
        tmin = int(np.where(a, t, big).min())
        tmax = int(np.where(a, t, -big).max())
        if tmin < 0:
            raise AssertionError(f"delay index {tmin} is before the record start")
        # Two-sided monotonic watermark. Lower side: the row's last tap (and its
        # +1 interpolation partner) must have been written. Upper side: the ring
        # must not have overwritten the row's first tap.
        wk = max(wk, tmax + 1)
        if wk > tmin + 511:
            raise AssertionError(
                f"ring watermark violated at z={z0 + i}: write_k {wk} must be in "
                f"[{tmax + 1}, {tmin + 511}]"
            )
        b = max(0, wk - 511)
        if b + 511 >= rf_q.shape[0]:
            raise AssertionError(f"ring window {b}..{b + 511} runs past the record")
        rel = t - b
        clipped += int(np.count_nonzero(a & ((rel < 0) | (rel > 510))))
        if rel.size and int(np.where(a, rel, 0).max()) > 510:
            raise AssertionError("active tap outside the 512-sample ring")

        # The ring is the window itself: 256 even + 256 odd rows per channel.
        window = rf_q[b:b + 512]
        even, odd = window[0::2], window[1::2]
        # Masked lanes still present an address; the circular buffer wraps it and
        # the zero apodisation weight kills the contribution. Clamp the *model's*
        # index so it cannot read outside the banks; 510 is the last legal pair.
        rel_c = np.clip(rel, 0, 510)
        sa, sb = ring_pair(even, odd, rel_c)
        v = interp_lane(sa, sb, frac[:, i, :])
        acc[:, i] = ((v * w[:, i, :] + (1 << (sh - 1))) >> sh).sum(axis=1)
        base[i] = b
        lo_rel[i] = tmin - b
        hi_rel[i] = tmax - b
    return acc, base, lo_rel, hi_rel, clipped, wk


def _das_slab(geo: Geometry, rf_q: np.ndarray, z0: int, z1: int,
              bit: np.ndarray, write_k_prev: int = 0):
    """Compatibility wrapper: one slab through :func:`_das_rows`."""
    return _das_rows(geo, rf_q, z0, z1, bit, write_k_prev)


def beamform_fixed(ds, grid, angles=None, cfg: FixedConfig | None = None,
                   geometry: Geometry | None = None) -> FixedResult:
    """Compounded frame through the integer pipeline, Q26.6 → Q28.4 → uint8.

    ``angles`` indexes ``ds``; pass a list to run ``N_pw ∈ {1, 3, 5}``. The
    returned ``row_gain`` is the (float) control that was baked into the
    apodisation weights, so ``ref_fp64`` with ``normalize=False`` can be scaled by
    it for a like-for-like comparison.
    """
    cfg = cfg or FixedConfig()
    if cfg.require_lambda_4:
        lam4 = ds.c / (4.0 * ds.fc)
        dz = float(np.mean(np.diff(grid.z)))
        if dz > lam4:
            raise ValueError(
                f"dz = {dz * 1e6:.2f} µm exceeds λ/4 = {lam4 * 1e6:.2f} µm; the "
                f"final-angle Hilbert aliases the carrier (see cpcw-datapath.md)"
            )
    t0 = time.perf_counter()
    geo = geometry if geometry is not None else prepare_geometry(ds, grid, cfg)
    idx = np.arange(ds.n_ang) if angles is None else np.asarray(angles, dtype=np.intp)
    rf_q = quantize_rf_int16(ds.samples, cfg.rf_scale)

    nx, nz = grid.shape
    base = np.zeros((idx.size, nz), np.int64)
    lo = np.zeros((idx.size, nz), np.int64)
    hi = np.zeros((idx.size, nz), np.int64)
    clipped = 0
    comp = np.zeros((nx, nz), np.int64)
    das_peak = 0

    for ai, a in enumerate(idx):
        cos_q21, sin_q21 = _angle_q21(float(ds.angles[a]))
        bit = _tx_q6(geo, geo.z_q6, cos_q21, sin_q21)
        das = np.zeros((nx, nz), np.int64)
        write_k = 0
        for z0, z1 in _slab_ranges(nz, cfg.slab_rows):
            acc, b, tmin, tmax, cl, write_k = _das_rows(
                geo, rf_q[a], z0, z1, bit, write_k)
            das[:, z0:z1] = acc
            base[ai, z0:z1], lo[ai, z0:z1], hi[ai, z0:z1] = b, tmin, tmax
            clipped += cl
        if np.any(np.abs(das) >= (1 << (ACC_BITS - 1))):
            raise AssertionError("per-angle Q26.6 accumulator exceeded int32")
        das_peak = max(das_peak, int(np.abs(das).max()))
        comp += das >> (ACC_FRAC - COMP_FRAC)          # Q26.6 → Q28.4

    if np.any(np.abs(comp) >= (1 << (ACC_BITS - 1))):
        raise AssertionError("compounded Q28.4 accumulator exceeded int32")
    i_q4 = comp.astype(np.int32)
    q_q4 = hilbert_fir_q15(i_q4)
    if np.any(np.abs(q_q4) >= (1 << (ACC_BITS - 1))):
        raise AssertionError("Hilbert output exceeded int32")
    q_q4 = q_q4.astype(np.int32)
    mag, display, shift, peak_mag = envelope_u8(
        i_q4, q_q4, gain_shift=cfg.gain_shift, ref_peak=cfg.ref_peak)

    ring = RingStats(
        slab_rows=cfg.slab_rows, base=base, tap_min=lo, tap_max=hi,
        span=hi - lo, margin=510 - (hi - lo), n_ax=int(ds.n_ax),
    )
    stats = {
        "n_angles": int(idx.size),
        "slab_rows": cfg.slab_rows,
        "clipped_taps": clipped,
        "das_peak_counts": das_peak,
        "comp_peak_counts": int(np.abs(i_q4).max()),
        "env_shift": shift,
        "env_peak_mag": peak_mag,
        "rf_p99": float(np.percentile(np.abs(rf_q), 99)),
        "geometry_seconds": geo.seconds,
        "seconds": time.perf_counter() - t0,
    }
    return FixedResult(
        i_q4=i_q4, q_q4=q_q4, env_mag=mag, display=display,
        row_gain=geo.gain, ring=ring, env_shift=shift, stats=stats,
    )


# ------------------------------------------------------------ ring-window theory
def theoretical_delay_spans(ds, grid, angles=None, cfg: FixedConfig | None = None,
                            slab_rows: int | None = None) -> dict:
    """Per-angle, per-slab delay span in ring samples, in float64 geometry.

    Analysis only — it answers "does a 512-sample window cover this slab?" without
    running the datapath. Used to check the 31.25 MHz / ``tue-carotid`` case, where
    the round-trip rate is 1.585 samples per output row and a larger slab would
    overflow the ring.
    """
    cfg = cfg or FixedConfig()
    rows = slab_rows or cfg.slab_rows
    ang = np.arange(ds.n_ang) if angles is None else np.asarray(angles, dtype=np.intp)
    xp = grid.x[:, None]
    xe = ds.element_x[None, :]
    dx = np.abs(xp - xe)
    half = grid.z / (2.0 * cfg.f_number)
    active = dx[:, None, :] <= half[None, :, None]
    r = np.sqrt(dx[:, None, :] ** 2 + grid.z[None, :, None] ** 2) * ds.fs / ds.c
    xc = float(np.mean(ds.element_x))
    spans = np.zeros((ang.size, len(list(_slab_ranges(grid.z.size, rows)))))
    per_row = np.zeros((ang.size, grid.z.size))
    for ai, a in enumerate(ang):
        th = ds.angles[a]
        tx = (grid.z[None, :] * np.cos(th) + (xp - xc) * np.sin(th)) * ds.fs / ds.c
        s = r + tx[:, :, None]
        masked = np.where(active, s, np.nan)
        per_row[ai] = np.nanmax(masked, axis=(0, 2)) - np.nanmin(masked, axis=(0, 2))
        for si, (z0, z1) in enumerate(_slab_ranges(grid.z.size, rows)):
            block = masked[:, z0:z1, :]
            spans[ai, si] = np.nanmax(block) - np.nanmin(block)
    return {
        "spans": spans,
        "row_spread": per_row,
        "worst_span": float(spans.max()),
        "worst_row_spread": float(per_row.max()),
        "samples_per_row": float(2.0 * np.mean(np.diff(grid.z)) * ds.fs / ds.c),
    }


# ------------------------------------------------------------------ metrology
def psnr_db(a, b, peak: float | None = None) -> float:
    """Peak signal-to-noise ratio of ``a`` against ``b``, in dB."""
    a = np.asarray(a, np.float64)
    b = np.asarray(b, np.float64)
    mse = float(np.mean((a - b) ** 2))
    if mse == 0.0:
        return float("inf")
    p = float(np.max(b)) if peak is None else float(peak)
    return float(20.0 * np.log10(p / np.sqrt(mse)))


def pearson(a, b) -> float:
    """Pearson correlation coefficient of two same-shape arrays."""
    a = np.asarray(a, np.float64).ravel()
    b = np.asarray(b, np.float64).ravel()
    if a.size < 2:
        raise ValueError("need at least 2 samples")
    a = a - a.mean()
    b = b - b.mean()
    den = np.sqrt((a * a).sum() * (b * b).sum())
    return float((a * b).sum() / den) if den else 0.0


# ------------------------------------------------------------ cocotb vectors
def export_test_vectors(out_dir: str | Path = "host/out/vectors", seed: int = 20261118,
                        n_random: int = 4096) -> dict[str, Path]:
    """Write deterministic vectors for the Phase 1 cocotb tests.

    Three groups, each an ``.npz`` plus raw little-endian ``.bin`` for VHDL
    ``file`` I/O, plus a manifest carrying the widths and the generation seed:

    * ``isqrt``       — 33-bit radicands → 17-bit roots (plus edges and squares)
    * ``das_lane``    — the delay/ring/interpolate/apodise lane, stage by stage
    * ``hilbert_log`` — compounded Q28.4 image → I/Q → 19-bit mag → uint8 codes

    Determinism is the contract: same seed, byte-identical files.
    """
    out = Path(out_dir)
    out.mkdir(parents=True, exist_ok=True)
    rng = np.random.default_rng(seed)
    written: dict[str, Path] = {}

    # -- isqrt ---------------------------------------------------------------
    edges = np.array([0, 1, 2, 3, 4, 15, 16, 17, _RADICAND_MAX, _RADICAND_MAX - 1,
                      1 << 32, (1 << 32) + 1, (1 << 32) - 1, 1234567890], np.int64)
    squares = (rng.integers(1, 1 << 16, 256, dtype=np.int64) ** 2)
    rand = rng.integers(0, _RADICAND_MAX, n_random, dtype=np.int64)
    x = np.concatenate([edges, squares, rand]).astype(np.uint64)
    # Every vector must be drivable into the 33-bit radicand port: a wider value
    # would make the Phase 1 cocotb test untestable rather than harder.
    if int(x.max()) > _RADICAND_MAX:
        raise AssertionError("isqrt vector exceeds the 33-bit radicand port")
    # Both the raw 17-stage output and the pipeline's rounded root, so cocotb can
    # check the stage before *and* after the rounding adder.
    y_floor = isqrt_nonrestoring(x.astype(np.int64), ROOT_BITS,
                                 radicand_bits=RADICAND_BITS).astype(np.uint32)
    y = isqrt(x.astype(np.int64)).astype(np.uint32)
    written |= _save(out / "isqrt", {"x": x, "y": y, "y_floor": y_floor}, seed)

    # -- das_lane ------------------------------------------------------------
    # A real aperture: 128 elements, 0.3 mm pitch at 31.25 MHz, eight pixels
    # spanning the 5-35 mm ROI. The last two pixels are ring-boundary cases:
    # rel = 510 (the last legal pair, whose j+1 address wraps to even[0] and is a
    # don't-care) and a sweep across the whole 0..510 window.
    n_pix, n_el = 8, 128
    fs, c, pitch = 31.25e6, 1540.0, 0.3e-3
    xe_q6 = np.round((np.arange(n_el) - (n_el - 1) / 2.0) * pitch * fs / c
                     * (1 << COORD_FRAC)).astype(np.int64)
    x_mm = np.array([-19.05, -12.0, -4.0, 0.0, 4.0, 12.0, 19.05, 0.0])
    z_mm = np.array([5.0, 7.0, 12.0, 20.0, 26.0, 31.0, 35.0, 35.0])
    x_q6 = np.round(x_mm * 1e-3 * fs / c * (1 << COORD_FRAC)).astype(np.int64)
    z_q6 = np.round(z_mm * 1e-3 * fs / c * (1 << COORD_FRAC)).astype(np.int64)
    dx = np.abs(x_q6[:, None] - xe_q6[None, :])
    f2 = int(round(2.0 * 1.5 * 4096))
    inside = (dx * f2) <= (z_q6[:, None] << 12)
    index = np.minimum(N_APOD_LUT - 1, (dx * f2) // (z_q6[:, None] * 64))
    w = np.where(inside, _APOD_LUT[index], 0)
    raw = w[int(np.argmin(np.abs(x_mm)))]          # centre column, one value per z
    gain = np.minimum(32767, (1 << 30) // np.maximum(raw, 1)).astype(np.int64)
    row_apod = np.minimum((_APOD_LUT.astype(np.int64)[None, :] * gain[:, None])
                          >> APOD_BITS, 32767).astype(np.int64)
    apod = np.where(inside, row_apod[np.arange(n_pix)[:, None], index], 0)

    rad = dx.astype(np.int64) ** 2 + (z_q6 * z_q6)[:, None]
    r = isqrt(rad)
    tx = z_q6.copy()                                # broadside transmit leg
    tap_real = (r + tx[:, None]) >> IDX_FRAC
    base = np.array([int(np.where(inside[i], tap_real[i], 1 << 24).min())
                     for i in range(n_pix)], np.int64)

    # Explicit ring-relative addresses for the two boundary pixels.
    edge_rel = np.array([
        np.full(n_el, 510, np.int64),
        np.resize(np.array([0, 1, 2, 3, 254, 255, 256, 509, 510], np.int64), n_el),
    ])
    tap = tap_real.copy()
    tap[6:] = base[6:, None] + edge_rel
    frac = np.zeros((n_pix, n_el), np.int64)
    frac[:6] = ((r + tx[:, None]) & ((1 << IDX_FRAC) - 1))[:6]
    frac[6] = 63                                    # worst-case fraction
    frac[7] = np.resize(np.array([0, 1, 63, 32, 5, 17, 48, 31, 2], np.int64), n_el)
    # Masked lanes still present an address; the model clips it to the last legal
    # pair (their apodisation weight is zero, so the value is a don't-care).
    rel = np.clip(tap - base[:, None], 0, 510)
    if int(rel.max()) != 510:
        raise AssertionError("das_lane fixture must exercise rel = 510")

    ring_even = rng.integers(-30000, 30000, (256, n_el), dtype=np.int16)
    ring_odd = rng.integers(-30000, 30000, (256, n_el), dtype=np.int16)
    ring_even[0, :] = -32768                        # poison the wrapped address
    a, b = ring_pair(ring_even, ring_odd, rel)
    v_q3 = interp_q3(a, b, frac)
    v_q4 = interp_q4(a, b, frac)
    sh = APOD_BITS - (ACC_FRAC - INTERP_FRAC)
    contrib = (interp_lane(a, b, frac).astype(np.int64) * apod
               + (1 << (sh - 1))) >> sh
    lane = {
        "dx_q6": dx.astype(np.int32), "z_q6": z_q6.astype(np.int32),
        "x_q6": x_q6.astype(np.int32), "xe_q6": xe_q6.astype(np.int32),
        "inside": inside,
        "f2_q12": np.array([f2], np.int32), "tx_q6": tx.astype(np.int32),
        "gain_q15": gain.astype(np.int16),
        "row_apod_q15": row_apod.astype(np.int16),
        "apod_q15": apod.astype(np.int16),
        "ring_even": ring_even, "ring_odd": ring_odd,
        "base": base,
        "tap": tap.astype(np.uint16), "rel": rel.astype(np.uint16), "frac": frac,
        "v_q3": v_q3.astype(np.int32),
        "v_q4": v_q4.astype(np.int32),
        "contrib_q6": contrib.astype(np.int32),
        "acc_q6": contrib.sum(axis=1).astype(np.int32),
    }
    written |= _save(out / "das_lane", lane, seed)

    # -- hilbert_log ---------------------------------------------------------
    nz = 64
    n = np.arange(nz)
    x_img = (np.round(9.0e6 * np.cos(2 * np.pi * 0.25 * n))
             * np.exp(-((n - 32) ** 2) / 200.0)).astype(np.int64)
    img = np.repeat(x_img[None, :], 8, axis=0).astype(np.int32)
    img[1] *= -1
    img[2] = img[2][::-1]
    q = hilbert_fir_q15(img)
    mag, code, shift, peak = envelope_u8(img, q)
    hl = {
        "x_q4": img, "taps_q15": _HILB_TAPS,
        "i_q4": img, "q_q4": q.astype(np.int32),
        "env_shift": np.array([shift], np.int64),
        "i18": (img >> shift).astype(np.int32),
        "q18": (q >> shift).astype(np.int32),
        "env_mag": mag.astype(np.uint32),
        "code": code,
        "peak_mag": np.array([peak], np.int64),
        "apod_lut_q15": _APOD_LUT,
        "log2_lut_q12": _LOG2_LUT,
    }
    written |= _save(out / "hilbert_log", hl, seed)

    manifest = out / "manifest.txt"
    lines = [
        "# ref_fixed.py test vectors — do not edit, regenerate with:",
        f"#   uv run python -m host.ref_fixed --vectors   (seed {seed})",
        f"COORD_FRAC {COORD_FRAC}  RADICAND_BITS {RADICAND_BITS}  ROOT_BITS {ROOT_BITS}",
        f"IDX_FRAC {IDX_FRAC}  INTERP_FRAC {INTERP_FRAC}  ACC_FRAC {ACC_FRAC}  COMP_FRAC {COMP_FRAC}",
        f"APOD_LUT {N_APOD_LUT} x Q1.15  HILB_TAPS {N_HILB} x Q1.15  LOG_LUT {(N_LOG_LUT + 1)} x Q3.12",
        f"HILB_BAND {HILB_BAND[0]}..{HILB_BAND[1]} cyc/sample  INV_Z_SHIFT {INV_Z_SHIFT}",
        "bins are little-endian: <u8 <u4 <i4 <i2 <u2 <u1; lengths documented by the npz keys",
        "rounding: shift_right(signed + 2^(s-1), s), ties toward +inf; interp_q4 adds +2"
        " (0.125 LSB of the Q15.0 input)",
        "ring: circular k[8:0], second address (j + 1) mod 256, rel in [0, 510]",
    ]
    for key, path in sorted(written.items()):
        digest = hashlib.sha256(path.read_bytes()).hexdigest()
        lines.append(f"{path.name:24s} {path.stat().st_size:8d} B  {digest}")
    manifest.write_text("\n".join(lines) + "\n")
    written["manifest"] = manifest
    return written


def _save(dirbase: Path, arrays: dict, seed: int) -> dict[str, Path]:
    dirbase.parent.mkdir(parents=True, exist_ok=True)
    npz = dirbase.with_suffix(".npz")
    np.savez_compressed(npz, **arrays)
    out = {dirbase.name + "_npz": npz}
    for key, arr in arrays.items():
        a = np.ascontiguousarray(arr)
        if a.dtype.byteorder not in ("<", "|"):
            a = a.astype(a.dtype.newbyteorder("<"))
        p = Path(f"{dirbase}_{key}.bin")
        a.tofile(p)
        out[f"{dirbase.name}_{key}"] = p
    return out


# ------------------------------------------------------------------ command
def main(argv: list[str]) -> int:
    if "--vectors" in argv:
        paths = export_test_vectors()
        for k, p in sorted(paths.items()):
            print(f"  {k:28s} {p}")
        return 0

    from host.dataset import open_zea
    from host import ref_fp64 as fp

    path = Path(argv[1]) if len(argv) > 1 else fp.PICMUS
    if not path.exists():
        raise SystemExit(f"not found: {path}\nsee host/README.md for the download URL")

    ds = open_zea(path)
    grid = fp.Grid.from_roi(
        ds.element_x.min() * 1e3, ds.element_x.max() * 1e3, 192,
        5.0, 35.0, 768,
    )
    cfg = FixedConfig()
    fcfg = fp.BeamformConfig(analytic="image", normalize=False, interpolation="linear")
    # The same 5-angle set the parity test scores, so the CLI reproduces the figure.
    def nearest(deg: float) -> int:
        return int(np.argmin(np.abs(np.degrees(ds.angles) - deg)))

    picks = [nearest(d) for d in (-16.0, -8.0, 0.0, 8.0, 16.0)]

    geo = prepare_geometry(ds, grid, cfg)
    fixed = beamform_fixed(ds, grid, angles=picks, cfg=cfg, geometry=geo)
    t = time.perf_counter()
    img64 = fp.beamform(ds, grid, angles=picks, cfg=fcfg) * geo.gain[None, :]
    env64 = np.abs(img64) * 32767.0
    print(f"{path.name}: {grid.shape[0]}x{grid.shape[1]}x{len(picks)} angles, "
          f"dz {np.mean(np.diff(grid.z)) * 1e6:.2f} um (lambda/4 = {ds.c / (4 * ds.fc) * 1e6:.2f})")
    print(f"  fp64 {time.perf_counter() - t:.1f} s, fixed {fixed.stats['seconds']:.1f} s "
          f"(geometry {fixed.stats['geometry_seconds']:.1f} s)")

    d64 = np.round(fp.log_compress(env64) * 255.0)
    d_fx = fixed.display.astype(np.float64)
    pad = 8
    print(f"  PSNR {psnr_db(d_fx[:, pad:-pad], d64[:, pad:-pad]):.2f} dB  "
          f"r {pearson(d_fx[:, pad:-pad], d64[:, pad:-pad]):.4f}")
    for m in fp.picmus_metrics(
        fixed.envelope, grid,
        cysts=tuple(c for c in fp.PICMUS_CYSTS if c.z < grid.z[-1] - 2 * c.r),
    ):
        print(f"  cyst z={m['z'] * 1e3:5.2f} mm  gCNR {m['gcnr']:.3f}  "
              f"contrast {m['contrast_db']:.2f} dB")
    print(f"  ring: worst span {fixed.ring.worst_span}/510, "
          f"margin {fixed.ring.worst_margin}, clipped {fixed.stats['clipped_taps']}")

    import matplotlib

    matplotlib.use("Agg")
    import matplotlib.pyplot as plt

    out = Path("host/out/picmus_fp64_vs_fixed.png")
    out.parent.mkdir(parents=True, exist_ok=True)
    fig, ax = plt.subplots(1, 3, figsize=(13.5, 5.2))
    vmin, vmax = float(d64.min()), float(d64.max())
    err = np.abs(d_fx - d64) * 10.0
    for a, img, title, lim in (
        (ax[0], d64, "ref_fp64", (vmin, vmax)),
        (ax[1], d_fx, "ref_fixed", (vmin, vmax)),
        (ax[2], err, "|error| × 10", (0.0, float(max(err.max(), 1.0)))),
    ):
        im = a.pcolormesh(grid.z * 1e3, grid.x * 1e3, img, cmap="gray",
                          vmin=lim[0], vmax=lim[1], shading="auto")
        a.set_title(title)
        a.set_xlabel("z [mm]")
        a.set_ylabel("x [mm]")
        fig.colorbar(im, ax=a)
    fig.tight_layout()
    fig.savefig(out, dpi=120)
    print(f"  wrote {out}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv))

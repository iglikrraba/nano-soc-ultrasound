#!/usr/bin/env python3
# SPDX-License-Identifier: CERN-OHL-S-2.0
"""Regenerate C_DEFAULT_GEOM in rtl/pkg/cpcw_defaults_pkg.vhd.

The row table is the reset image of `row_geom_table`: per output row, the depth,
its reciprocal, the aperture gain and the two active-tap extremes that drive the
RF-ring watermark

    floor(row_max) + 1 <= write_k <= floor(row_min) + 511.

The extremes are *steering aware*. The transmit leg is

    tx(x_p, theta) = z*cos(theta) + (x_p - x_c)*sin(theta)

so at non-zero angles the active taps of one row spread by about
`z*(1 - cos 21) + 2*|x_p|*sin 21` compared with the theta = 0 table. A table
built at theta = 0 is not conservative in either direction: `row_max` is too
small (DAS starts before the interpolation partner is resident and reads stale
ring data) and `row_min` is too large (the reader can overwrite the first tap of
a row that DAS is still consuming). See docs/journal/2026-11-25.md, defect F2.

The sweep is the exact integer arithmetic of host/ref_fixed.py:

  * `r_q6` comes from `prepare_geometry`, i.e. the same `isqrt` the model uses
    and the same active-aperture mask (`|dx|*2F# <= z`), on the same 256-point
    lateral grid and 768-point depth grid;
  * `tx` is `(z*cos + x*sin + 2^20) >> 21` with Q2.21 coefficients, exactly
    `_tx_q6()` and `tx_steer.vhd`;
  * the angle set is dense over [-21, +21] degrees, endpoints included.

Two guard bands absorb the RTL's rounding versus the model (sqrt_pipe rounds to
nearest where the model floors; `das_lane`'s aperture compare is one LSB looser):

  row_min = floor(tmin / 64) * 64          (a sample boundary at or below tmin)
  row_max = (floor(tmax / 64) + 1) * 64    (one sample above the last tap)

Usage:
    PYTHONPATH=. uv run python scripts/gen_cpcw_defaults.py           # rewrite
    PYTHONPATH=. uv run python scripts/gen_cpcw_defaults.py --check   # verify
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

import numpy as np

REPO = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(REPO))

from host import ref_fixed as fx          # noqa: E402
from host import ref_fp64 as fp           # noqa: E402
from host.dataset import Dataset          # noqa: E402

PKG = REPO / "rtl/pkg/cpcw_defaults_pkg.vhd"

# The tue-carotid / L11-5v geometry the fabric slice is built for.
FS = 31.25e6
C_SOUND = 1540.0
FC = 5.0e6
PITCH = 0.3e-3
N_EL = 128
N_AX = 1792
ROWS = 768
COLS = 256
Z0_MM, Z1_MM = 5.0, 35.0

# |theta| <= 21.0 deg is the ADR-0003 range; the span above fits the 512-sample
# ring (ADR-0002 amendment). 0.25 deg steps sample both endpoints and 0.
ANGLE_DEG = np.linspace(-21.0, 21.0, 169)


def build_geometry():
    element_x = (np.arange(N_EL) - (N_EL - 1) / 2.0) * PITCH
    x = np.linspace(element_x.min(), element_x.max(), COLS)
    z = np.linspace(Z0_MM * 1e-3, Z1_MM * 1e-3, ROWS)
    grid = fp.Grid(x=x, z=z)
    dummy = np.zeros(1)
    ds = Dataset(
        name="cpcw-defaults", probe="verasonics_l11_5v", fs=FS, fc=FC,
        c=C_SOUND, element_x=element_x, angles=dummy,
        t0_delays=np.zeros((1, N_EL)), initial_times=np.zeros(1),
        samples=np.zeros((1, N_AX, N_EL), np.int16),
    )
    cfg = fx.FixedConfig(gain_shift=6, ref_peak=None, require_lambda_4=True,
                         slab_rows=128)
    return fx.prepare_geometry(ds, grid, cfg)


def row_extremes(geo) -> tuple[np.ndarray, np.ndarray]:
    """Exact per-row active-tap extremes over every angle in [-21, +21]."""
    q = 1 << 21
    cs = np.array([int(round(np.cos(np.radians(t)) * q)) for t in ANGLE_DEG],
                  np.int64)
    sn = np.array([int(round(np.sin(np.radians(t)) * q)) for t in ANGLE_DEG],
                  np.int64)

    act = geo.active                       # (nx, nz, n_el)
    r = geo.r_q6.astype(np.int64)
    big = np.int64(1 << 40)
    rmin_x = np.where(act, r, big).min(axis=2)      # (nx, nz)
    rmax_x = np.where(act, r, -big).max(axis=2)

    tmin = np.empty(ROWS, np.int64)
    tmax = np.empty(ROWS, np.int64)
    xq = (geo.x_q6.astype(np.int64) - int(geo.xc_q6)).astype(np.int64)
    for i in range(ROWS):
        zq = int(geo.z_q6[i])
        tx = (zq * cs[None, :] + xq[:, None] * sn[None, :]
              + (1 << 20)) >> 21                         # (nx, na)
        tmin[i] = int((rmin_x[:, i][:, None] + tx).min())
        tmax[i] = int((rmax_x[:, i][:, None] + tx).max())
    return tmin, tmax


def geometry_words(geo) -> list[int]:
    tmin, tmax = row_extremes(geo)
    # Guard bands: one sample of headroom on each side (see module docstring).
    row_min = (tmin // 64) * 64
    row_max = ((tmax // 64) + 1) * 64

    words = []
    for i in range(ROWS):
        z = int(geo.z_q6[i])
        inv = (1 << 22) // z
        gain = int(geo.gain_q15[i])
        assert 0 < z <= 0xFFFF
        assert 0 < inv <= 0x3FFFF
        assert 0 <= gain <= 0xFFFF
        assert 0 <= row_min[i] <= 0x1FFFF
        assert 0 <= row_max[i] <= 0x1FFFF
        words.append((gain << 80) | (0 << 68) | (int(row_max[i]) << 51)
                     | (int(row_min[i]) << 34) | (inv << 16) | z)

    span = row_max - row_min
    ok = True

    def fail(msg):
        nonlocal ok
        ok = False
        print("FAIL:", msg, file=sys.stderr)

    if not np.all(np.diff(row_min) > 0):
        fail(f"row_min not strictly monotonic at row "
             f"{int(np.argmax(np.diff(row_min) <= 0)) + 1}")
    if not np.all(np.diff(row_max) > 0):
        fail(f"row_max not strictly monotonic at row "
             f"{int(np.argmax(np.diff(row_max) <= 0)) + 1}")
    if span.max() > 510 * 64:
        fail(f"row span {span.max()} > {510 * 64} (510 samples)")
    if row_max[-1] <= 0 or row_min[-1] < 0:
        fail("row 767 is not positive")
    f2s0_rows = (int(row_max[-1]) >> 6) + 2
    if f2s0_rows > N_AX:
        fail(f"f2s0_rows {f2s0_rows} > {N_AX}")
    if not ok:
        raise SystemExit(1)

    print(f"rows {ROWS}, angles {len(ANGLE_DEG)} in "
          f"[{ANGLE_DEG[0]:+.2f}, {ANGLE_DEG[-1]:+.2f}] deg")
    print(f"row_min 0..767: {int(row_min[0])} .. {int(row_min[-1])} Q6 "
          f"({row_min[0] / 64:.2f} .. {row_min[-1] / 64:.2f} samples)")
    print(f"row_max 0..767: {int(row_max[0])} .. {int(row_max[-1])} Q6 "
          f"({row_max[0] / 64:.2f} .. {row_max[-1] / 64:.2f} samples)")
    print(f"max span {span.max() / 64:.3f} samples at row {int(span.argmax())} "
          f"(limit 510)")
    print(f"row 767: floor(row_max)+2 = {f2s0_rows} <= {N_AX}")
    return words


def render(words: list[int]) -> str:
    lines = [f'        {i:>3} => x"{w:024X}",' for i, w in enumerate(words)]
    # No trailing comma on the last association (VHDL aggregates reject it).
    lines[-1] = lines[-1].rstrip(",")
    return "\n".join(lines)


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--check", action="store_true",
                    help="verify the checked-in table, do not write")
    args = ap.parse_args()

    geo = build_geometry()
    words = geometry_words(geo)

    text = PKG.read_text()
    m = re.search(r"(    constant C_DEFAULT_GEOM : t_geom_mem := \(\n)(.*?)(\n    \);)",
                  text, re.S)
    if not m:
        raise SystemExit(f"cannot locate C_DEFAULT_GEOM in {PKG}")
    current = [int(h, 16) for h in
               re.findall(r'x"([0-9A-Fa-f]{24})"', m.group(2))]
    if len(current) != ROWS:
        raise SystemExit(f"parsed {len(current)} rows, expected {ROWS}")

    if args.check:
        bad = [i for i in range(ROWS) if current[i] != words[i]]
        if bad:
            print(f"FAIL: {len(bad)} rows differ, first {bad[0]}", file=sys.stderr)
            return 1
        print("C_DEFAULT_GEOM matches the generator")
        return 0

    PKG.write_text(text[:m.start(2)] + render(words) + text[m.end(2):])
    print(f"wrote {PKG}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

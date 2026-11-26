#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Run the real Core 1 ``wall_tracker.c`` over real carotid Q28.4 accumulators.

Why this exists: until now every wall-tracker test used synthetic profiles
built from analytic envelopes. The tracker's documented failure mode on silicon
(``LOW_CONTRAST`` with diameter 0) came from a *real* carotid frame whose walls
are not where the generic ROI looked, and no test could have caught it. This
harness closes that gap without a board:

1. ``host/ref_fixed.py`` beamforms a real frame of
   ``data/tue_carotid/7_long_bifur_R_0000.hdf5`` through the integer pipeline,
   for ``N_pw in {1, 3, 5}``, on the fabric's own 256 x 768 grid over
   +-19.05 mm / 5..35 mm. ``FixedResult.i_q4`` is the compounded Q28.4
   accumulator the fabric writes to ``ACC_POOL``.
2. The array is transposed to the z-major ``acc[z*256 + x]`` layout and passed
   into the *unmodified* ``sw/core1/wall_tracker.c`` compiled as a host shared
   library, driven through ctypes with ``wall_tracker_carotid_defaults()``.
3. Every result is printed and collected, so a mis-lock is a number, not an
   opinion: found rate, contrast, depths, diameter and frame-to-frame motion.

    uv run python -m host.wall_tracker_check --frames 0-29 --n-pw 1,3,5

Writes ``host/out/wall_tracker_carotid.png`` and
``host/out/wall_tracker_carotid.json`` unless ``--no-plot``.
"""

from __future__ import annotations

import argparse
import ctypes
import json
import subprocess
import sys
import time
from pathlib import Path

import numpy as np

from host import ref_fixed as fx
from host import ref_fp64 as fp
from host.carotid import CAROTID, carotid_angles
from host.dataset import open_zea

REPO = Path(__file__).resolve().parent.parent
LIB = REPO / "sw" / "core1" / "build" / "libwall_tracker.so"
GRID_X, GRID_Z = 256, 768            # the fabric grid, not carotid.py's 192
X0_MM, X1_MM = -19.05, 19.05
Z0_MM, Z1_MM = 5.0, 35.0
N_AX_SLICE = 1792                    # fabric slice of the 2,176-sample record
FPS = 58.1
TIMER_HZ = 231_250_000

Q6 = 1.0 / 64.0
MM_PER_SAMPLE = (Z1_MM - Z0_MM) / (GRID_Z - 1)      # 0.0391 mm (2.5 Q6 LSB)

TRACK_ANT_FOUND = 1 << 0
TRACK_POST_FOUND = 1 << 1
TRACK_LOW_CONTRAST = 1 << 2
TRACK_ROI_INVALID = 1 << 3
TRACK_HOLDOVER = 1 << 4
TRACK_SCAN_LATE = 1 << 6
TRACK_DUPLICATE = 1 << 7


# --------------------------------------------------------------------------
# ctypes mirrors of sw/core1/wall_tracker.h
# --------------------------------------------------------------------------
class WallRoi(ctypes.Structure):
    _fields_ = [
        ("x0", ctypes.c_uint16), ("x1", ctypes.c_uint16),
        ("z0", ctypes.c_uint16), ("z1", ctypes.c_uint16),
        ("ant0", ctypes.c_uint16), ("ant1", ctypes.c_uint16),
        ("post0", ctypes.c_uint16), ("post1", ctypes.c_uint16),
        ("min_span", ctypes.c_uint16), ("max_span", ctypes.c_uint16),
        ("min_contrast_q8", ctypes.c_uint16),
        ("xstep", ctypes.c_uint8), ("smooth", ctypes.c_uint8),
        ("reserved", ctypes.c_uint16),
    ]


class WallResult(ctypes.Structure):
    _fields_ = [
        ("frame_seq", ctypes.c_uint32), ("flags", ctypes.c_uint32),
        ("ant_z", ctypes.c_uint16), ("post_z", ctypes.c_uint16),
        ("span", ctypes.c_uint16), ("reserved", ctypes.c_uint16),
        ("diameter_q6", ctypes.c_int32), ("ant_depth_q6", ctypes.c_int32),
        ("post_depth_q6", ctypes.c_int32), ("wall_vel_q6", ctypes.c_int32),
        ("lumen_vel_q6", ctypes.c_int32),
        ("quality_q8", ctypes.c_uint32), ("ant_peak", ctypes.c_uint32),
        ("post_peak", ctypes.c_uint32), ("noise_floor", ctypes.c_uint32),
        ("jitter_us_last", ctypes.c_uint32),
        ("jitter_us_mean", ctypes.c_uint32),
        ("jitter_us_max", ctypes.c_uint32),
        ("interval_us_last", ctypes.c_uint32),
        ("frames_tracked", ctypes.c_uint32),
        ("frames_missed", ctypes.c_uint32),
        ("scan_us", ctypes.c_uint32), ("total_us", ctypes.c_uint32),
        ("period_us", ctypes.c_uint32),
    ]


def build_lib(path: Path = LIB, force: bool = False) -> Path:
    """Compile the unmodified tracker as a host shared library."""
    src = REPO / "sw" / "core1" / "wall_tracker.c"
    if path.exists() and not force and path.stat().st_mtime >= src.stat().st_mtime:
        return path
    path.parent.mkdir(parents=True, exist_ok=True)
    cmd = [
        "cc", "-std=gnu11", "-O2", "-fPIC", "-shared",
        "-Wall", "-Wextra", "-Werror",
        "-I", str(REPO / "sw" / "core1"), "-I", str(REPO / "sw" / "include"),
        "-o", str(path), str(src),
    ]
    subprocess.run(cmd, check=True, cwd=REPO)
    return path


def load_lib(path: Path = LIB):
    lib = ctypes.CDLL(str(build_lib(path)))
    lib.wall_tracker_carotid_defaults.argtypes = [ctypes.POINTER(WallRoi)]
    lib.wall_tracker_init.argtypes = [ctypes.c_void_p,
                                      ctypes.POINTER(WallRoi), ctypes.c_uint32]
    lib.wall_tracker_init.restype = ctypes.c_int
    lib.wall_tracker_process.argtypes = [
        ctypes.c_void_p, ctypes.POINTER(ctypes.c_int32), ctypes.c_uint32,
        ctypes.c_uint32, ctypes.c_uint64, ctypes.POINTER(WallResult),
    ]
    lib.wall_tracker_process.restype = ctypes.c_int
    lib.wall_tracker_scan_cost.argtypes = [ctypes.POINTER(WallRoi)]
    lib.wall_tracker_scan_cost.restype = ctypes.c_uint32
    return lib


def tracker(lib):
    """Fresh opaque tracker (8 KiB, 8-byte aligned) + the carotid ROI."""
    # c_uint64 array: 8 KiB, 8-byte aligned, which wall_tracker_t needs for its
    # uint64 counters.
    wt = (ctypes.c_uint64 * (8192 // 8))()
    roi = WallRoi()
    lib.wall_tracker_carotid_defaults(ctypes.byref(roi))
    rc = lib.wall_tracker_init(wt, ctypes.byref(roi), TIMER_HZ)
    if rc != 0:
        raise RuntimeError(f"wall_tracker_init -> {rc}")
    return wt, roi


# --------------------------------------------------------------------------
# Beamforming
# --------------------------------------------------------------------------
def fabric_grid() -> fp.Grid:
    return fp.Grid.from_roi(X0_MM, X1_MM, GRID_X, Z0_MM, Z1_MM, GRID_Z)


def cache_dataset(path: str, frame: int, geo_cache: dict) -> object:
    """One frame, sliced, with its cached integer geometry (legacy path)."""
    if frame not in geo_cache:
        ds = open_zea(path, frame=frame, tx="all").plane_waves()
        ds = ds.slice_samples(N_AX_SLICE)
        geo_cache.clear()          # keep one frame resident
        geo_cache[frame] = fx.prepare_geometry(ds, fabric_grid(), fx.FixedConfig())
        geo_cache[("ds", frame)] = ds
    return geo_cache[("ds", frame)]


def aligned_cycle(path: str, n_pw: int, frames: list[int], align_t0: bool):
    """The streaming RF source for these frames, t0-aligned by default.

    Uses ``host.replay.CarotidCycle``, i.e. the exact samples that are sent to
    the board, so the offline tracker sees what Core 1 sees.
    """
    from host import replay

    return replay.CarotidCycle(Path(path), n_pw, max(frames) + 1,
                               align_t0=align_t0)


def profile_from_acc(acc: np.ndarray, roi: WallRoi, smooth: int = 7) -> np.ndarray:
    """numpy replica of wt_profile_build, for diagnosing a mis-lock.

    Only used to print where the energy actually is; the tracker result comes
    from the C code, never from this.
    """
    x = np.arange(roi.x0, roi.x1 + 1, roi.xstep, dtype=np.intp)
    z = np.arange(roi.z0, roi.z1 + 1, dtype=np.intp)
    zc = np.clip(z, 0, acc.shape[0] - 1)
    mag = np.abs(acc[np.ix_(zc, x)].astype(np.int64))
    pad = np.pad(mag, ((2, 2), (0, 0)), mode="constant")
    # sum of squares over the 5-sample carrier window, then sqrt
    sq = sum(pad[k:k + mag.shape[0]] ** 2 for k in range(5))
    prof = np.sqrt(sq // 5).mean(axis=1)
    if smooth > 1:
        half = smooth // 2
        p = np.pad(prof, half, mode="edge")
        prof = np.convolve(p, np.ones(smooth) / smooth, mode="valid")
    return prof


# --------------------------------------------------------------------------
# Driver
# --------------------------------------------------------------------------
def run_frame(lib, wt, roi, acc, seq, now):
    out = WallResult()
    acc32 = acc.reshape(-1)
    rc = lib.wall_tracker_process(
        wt, acc32.ctypes.data_as(ctypes.POINTER(ctypes.c_int32)),
        GRID_X, seq, now, ctypes.byref(out))
    return rc, out


def parse_frames(spec: str) -> list[int]:
    out: list[int] = []
    for part in spec.split(","):
        part = part.strip()
        if not part:
            continue
        if "-" in part:
            a, b = part.split("-", 1)
            out.extend(range(int(a), int(b) + 1))
        else:
            out.append(int(part))
    return out


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--data", default=str(CAROTID))
    ap.add_argument("--frames", default="0-29")
    ap.add_argument("--n-pw", default="1,3,5")
    ap.add_argument("--align-t0", action=argparse.BooleanOptionalAction,
                    default=True,
                    help="carotid: per-angle t0 alignment (default on)")
    ap.add_argument("--no-plot", action="store_true")
    ap.add_argument("--json", default="host/out/wall_tracker_carotid.json")
    ap.add_argument("--png", default="host/out/wall_tracker_carotid.png")
    ap.add_argument("--lib", default=str(LIB))
    ap.add_argument("--acc", action="append", default=[],
                    help="npz of f{frame}_n{npw} accumulators to reuse")
    ap.add_argument("--save-acc", default="",
                    help="write every accumulator computed this run to an npz")
    ap.add_argument("--verbose", action="store_true")
    args = ap.parse_args(argv)

    frames = parse_frames(args.frames)
    npws = [int(v) for v in args.n_pw.split(",")]
    lib = load_lib(Path(args.lib))
    _, roi = tracker(lib)
    print(f"ROI x {roi.x0}..{roi.x1} z {roi.z0}..{roi.z1} "
          f"ant {roi.ant0}..{roi.ant1} post {roi.post0}..{roi.post1} "
          f"span {roi.min_span}..{roi.max_span} contrast {roi.min_contrast_q8} "
          f"xstep {roi.xstep} smooth {roi.smooth} "
          f"cost {lib.wall_tracker_scan_cost(ctypes.byref(roi))} words")

    grid = fabric_grid()
    print(f"grid {grid.shape[0]}x{grid.shape[1]} over {X0_MM}..{X1_MM} mm, "
          f"dz {np.mean(np.diff(grid.z)) * 1e6:.2f} um")
    all_ds = open_zea(args.data, frame=0, tx="all")
    picks = carotid_angles(all_ds.plane_waves())
    deg = [round(float(np.degrees(all_ds.plane_waves().angles[i])), 1)
           for i in picks]
    print(f"angles {deg}")

    geo_cache: dict[int, object] = {}
    acc_cache: dict[str, np.ndarray] = {}
    for path in args.acc:
        with np.load(path) as z:
            acc_cache.update({k: z[k] for k in z.files})
    if acc_cache:
        print(f"cache {len(acc_cache)} accumulators from {len(args.acc)} file(s)")

    records = []
    t_start = time.perf_counter()
    # One continuous tracker per N_pw, in frame order: that is how Core 1 sees
    # it, and velocity / holdover only mean anything across consecutive frames.
    for npw in npws:
        cyc = aligned_cycle(args.data, npw, frames, args.align_t0)
        ds0 = cyc.dataset(0)
        geo = fx.prepare_geometry(ds0, grid, fx.FixedConfig())
        print(f"  N_pw {npw} angles {[round(a, 1) for a in cyc.angles_deg]}"
              + (f" t0 shift {cyc.shift_samples} samples"
                 if args.align_t0 else " (no t0 alignment)"))
        wt, roi = tracker(lib)
        for frame in frames:
            key = f"f{frame}_n{npw}"
            if key in acc_cache:
                acc, display_mean = acc_cache[key], float("nan")
            else:
                res = fx.beamform_fixed(cyc.dataset(frame), grid, angles=None,
                                        cfg=fx.FixedConfig(), geometry=geo)
                acc = np.ascontiguousarray(res.i_q4.T, dtype=np.int32)
                assert acc.shape == (GRID_Z, GRID_X)
                display_mean = float(res.display.mean())
                acc_cache[key] = np.ascontiguousarray(acc, dtype=np.int32)
            now = (frame * TIMER_HZ) // int(FPS)
            rc, out = run_frame(lib, wt, roi, acc, frame + 1, now)
            rec = {
                "frame": frame, "n_pw": npw, "rc": rc,
                "flags": int(out.flags),
                "found": bool(out.flags & TRACK_ANT_FOUND)
                and bool(out.flags & TRACK_POST_FOUND),
                "low_contrast": bool(out.flags & TRACK_LOW_CONTRAST),
                "holdover": bool(out.flags & TRACK_HOLDOVER),
                "ant_mm": out.ant_depth_q6 * Q6,
                "post_mm": out.post_depth_q6 * Q6,
                "diam_mm": out.diameter_q6 * Q6,
                "wall_vel_mm_s": out.wall_vel_q6 * Q6,
                "ant_z": int(out.ant_z), "post_z": int(out.post_z),
                "quality": int(out.quality_q8),
                "ant_peak": int(out.ant_peak),
                "post_peak": int(out.post_peak),
                "floor": int(out.noise_floor),
                "acc_peak": int(np.abs(acc).max()),
                "display_mean": display_mean,
            }
            records.append(rec)
            if args.verbose or rc != 0:
                prof = profile_from_acc(acc, roi)
                top = int(np.argmax(prof))
                print(f"  f{frame:03d} n{npw} rc {rc} flags 0x{out.flags:02x} "
                      f"ant {rec['ant_mm']:5.2f} post {rec['post_mm']:5.2f} "
                      f"d {rec['diam_mm']:5.2f} q {out.quality_q8:3d} "
                      f"acc {rec['acc_peak']} profile-peak z "
                      f"{roi.z0 + top} ({(roi.z0 + top) * MM_PER_SAMPLE + Z0_MM:.2f} mm)")
        print(f"  N_pw {npw} done ({time.perf_counter() - t_start:5.1f} s)")

    print(f"\n{len(records)} frame/mode runs in "
          f"{time.perf_counter() - t_start:.1f} s")
    summary = []
    for npw in npws:
        rs = [r for r in records if r["n_pw"] == npw]
        found = sum(r["found"] for r in rs)
        low = sum(r["low_contrast"] for r in rs)
        ant = np.array([r["ant_mm"] for r in rs if r["found"]])
        post = np.array([r["post_mm"] for r in rs if r["found"]])
        diam = np.array([r["diam_mm"] for r in rs if r["found"]])
        d_ant = np.abs(np.diff(ant)) if ant.size > 1 else np.array([0.0])
        d_dia = np.abs(np.diff(diam)) if diam.size > 1 else np.array([0.0])
        row = {
            "n_pw": npw, "frames": len(rs), "found": found,
            "low_contrast": low, "holdover": sum(r["holdover"] for r in rs),
            "ant_mm_range": [round(float(ant.min()), 2), round(float(ant.max()), 2)]
            if ant.size else None,
            "post_mm_range": [round(float(post.min()), 2), round(float(post.max()), 2)]
            if post.size else None,
            "diam_mm_range": [round(float(diam.min()), 2), round(float(diam.max()), 2)]
            if diam.size else None,
            "max_step_ant_mm": round(float(d_ant.max()), 3),
            "max_step_diam_mm": round(float(d_dia.max()), 3),
            "median_quality": int(np.median([r["quality"] for r in rs])),
        }
        summary.append(row)
        print(f"N_pw {npw}: found {found}/{len(rs)}  low_contrast {low}  "
              f"ant {row['ant_mm_range']}  post {row['post_mm_range']}  "
              f"diam {row['diam_mm_range']}  max step "
              f"{row['max_step_ant_mm']}/{row['max_step_diam_mm']} mm  "
              f"median q {row['median_quality']}")

    payload = {"roi": {f: int(getattr(roi, f)) for f, _ in roi._fields_},
               "summary": summary, "records": records}
    Path(args.json).parent.mkdir(parents=True, exist_ok=True)
    Path(args.json).write_text(json.dumps(payload, indent=1))
    print(f"wrote {args.json}")
    if args.save_acc:
        Path(args.save_acc).parent.mkdir(parents=True, exist_ok=True)
        np.savez_compressed(args.save_acc,
                            **{k: v for k, v in acc_cache.items()
                               if k.startswith("f")})
        print(f"wrote {args.save_acc}")

    if not args.no_plot:
        plot(records, npws, args.png)
        print(f"wrote {args.png}")
    return 0 if all(r["found"] for r in records) else 1


def plot(records, npws, path):
    import matplotlib

    matplotlib.use("Agg")
    import matplotlib.pyplot as plt

    fig, ax = plt.subplots(3, 1, figsize=(9.5, 7.6), sharex=True)
    colors = {1: "#1f77b4", 3: "#2ca02c", 5: "#d62728"}
    for npw in npws:
        rs = [r for r in records if r["n_pw"] == npw]
        f = [r["frame"] for r in rs]
        ax[0].plot(f, [r["ant_mm"] for r in rs], "o-", ms=3, lw=1,
                   color=colors.get(npw), label=f"N_pw {npw} anterior")
        ax[0].plot(f, [r["post_mm"] for r in rs], "s--", ms=3, lw=1,
                   color=colors.get(npw), alpha=0.7, label=f"N_pw {npw} posterior")
        ax[1].plot(f, [r["diam_mm"] for r in rs], "o-", ms=3, lw=1,
                   color=colors.get(npw), label=f"N_pw {npw}")
        ax[2].plot(f, [r["quality"] for r in rs], "o-", ms=3, lw=1,
                   color=colors.get(npw), label=f"N_pw {npw}")
    ax[0].set_ylabel("depth [mm]")
    ax[1].set_ylabel("lumen diameter [mm]")
    ax[2].set_ylabel("quality Q8")
    ax[2].set_xlabel("cardiac frame")
    for a in ax:
        a.grid(alpha=0.3)
        a.legend(fontsize=7, ncol=3)
    fig.suptitle("Core 1 wall_tracker on real carotid Q28.4 ACC (fabric grid)")
    fig.tight_layout()
    Path(path).parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(path, dpi=120)


if __name__ == "__main__":
    sys.exit(main())

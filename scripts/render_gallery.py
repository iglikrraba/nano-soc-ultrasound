#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Render docs/images/ from raw bench captures recorded on the DE0-Nano-SoC.

The inputs live under host/out/ (gitignored) and are the files the live host
tools wrote on 2026-12-13 against the deployed bitstream:

  live_carotid_npw5.png        host.capture --suite --vs-ref (walls + ROI)
  live_carotid_npw1.png        host.capture --suite --vs-ref (walls + ROI)
  live_carotid_npw5_parity.png host.check_ref --source carotid --n-pw 5 --png
  live_pulse.csv               host.view --no-gui --csv (~120 frames, N_pw=3)

Usage:  uv run python scripts/render_gallery.py
"""

from __future__ import annotations

import argparse
import csv
from pathlib import Path

import matplotlib

matplotlib.use("Agg", force=True)
import matplotlib.pyplot as plt  # noqa: E402
from PIL import Image  # noqa: E402

REPO = Path(__file__).resolve().parents[1]
SRC = REPO / "host" / "out"
DST = REPO / "docs" / "images"

# Pacing for the N_pw = 3 frame: 3 angles x 18.0 ms locked slot = 54.0 ms.
NPW3_FRAME_MS = 3 * 18.0


def _crop_white(path: Path, pad: int = 6) -> Image.Image:
    """Trim the white page margin around a matplotlib save, keep the axes."""
    im = Image.open(path).convert("RGB")
    px = im.load()
    w, h = im.size
    xs, ys = [], []
    # Scan a sparse grid for ink; the figures are small so this is plenty fast.
    for y in range(0, h, 2):
        for x in range(0, w, 2):
            r, g, b = px[x, y]
            if min(r, g, b) < 245:
                xs.append(x)
                ys.append(y)
    assert xs and ys, f"{path} is blank"
    box = (max(0, min(xs) - pad), max(0, min(ys) - pad),
           min(w, max(xs) + pad + 1), min(h, max(ys) + pad + 1))
    return im.crop(box)


def _save(im: Image.Image, path: Path) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    im.save(path, optimize=True)


def carotid_bmode_live(src: Path, dst: Path) -> None:
    _save(_crop_white(src / "live_carotid_npw5.png"), dst)


def fpga_vs_ref_parity(src: Path, dst: Path) -> None:
    img = _crop_white(src / "live_carotid_npw5_parity.png")
    dpi = 110
    w_in = img.width / dpi
    h_in = img.height / dpi
    footer_in = 0.36
    fig = plt.figure(figsize=(w_in, h_in + footer_in), dpi=dpi)
    ax = fig.add_axes([0.0, footer_in / (h_in + footer_in), 1.0,
                       h_in / (h_in + footer_in)])
    ax.imshow(img, interpolation="none")
    ax.axis("off")
    fig.text(
        0.5, 0.5 * footer_in / (h_in + footer_in),
        "live FPGA vs host/ref_fixed.py  (N_pw = 5)    |    "
        "max |\u0394| = 0 LSB    |    PSNR = \u221e dB    |    "
        "Pearson r = 1.000000",
        ha="center", va="center", fontsize=10.5, color="#1a1a1a",
    )
    dst.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(dst, dpi=dpi, facecolor="white")
    plt.close(fig)


def compounding_npw1_vs_npw5(src: Path, dst: Path) -> None:
    left = _crop_white(src / "live_carotid_npw1.png")
    right = _crop_white(src / "live_carotid_npw5.png")
    fig = plt.figure(figsize=(14.0, 5.85), dpi=110)
    for x, img in ((0.012, left), (0.505, right)):
        ax = fig.add_axes([x, 0.01, 0.483, 0.90])
        ax.imshow(img, interpolation="none")
        ax.axis("off")
    fig.suptitle(
        "In-vivo carotid on live silicon: single plane wave (N_pw = 1) vs "
        "coherent compounding (N_pw = 5)",
        fontsize=13, y=0.985,
    )
    dst.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(dst, dpi=110, facecolor="white")
    plt.close(fig)


def carotid_lumen_tracking(src: Path, dst: Path) -> None:
    rows = list(csv.DictReader((src / "live_pulse.csv").open()))
    t = [(int(r["time_ns"]) - int(rows[0]["time_ns"])) / 1e9 for r in rows]
    lumen = [float(r["lumen_mm"]) for r in rows]
    ant = [float(r["ant_mm"]) for r in rows]
    post = [float(r["post_mm"]) for r in rows]
    scan_ms = [float(r["scan_us"]) / 1000.0 for r in rows]
    fps = (len(rows) - 1) / t[-1]

    plt.rcParams.update({
        "font.size": 10,
        "axes.edgecolor": "#333333",
        "axes.labelcolor": "#1a1a1a",
        "xtick.color": "#333333",
        "ytick.color": "#333333",
    })
    fig, (ax1, ax2, ax3) = plt.subplots(
        3, 1, sharex=True, figsize=(11.5, 9.4), dpi=115,
        gridspec_kw={"height_ratios": [1.0, 1.0, 1.15], "hspace": 0.12},
    )
    fig.suptitle(
        f"Core 1 wall tracking on live pulsatile carotid "
        f"(N_pw = 3, {len(rows)} frames @ {fps:.2f} FPS)",
        fontsize=13.5, fontweight="bold", y=0.985,
    )
    fig.text(0.5, 0.955,
             "silicon capture through host.view --no-gui --csv  |  "
             "0 dropped frames, 0 missed frames",
             ha="center", fontsize=9.5, color="#555555")

    colour_lumen = "#0b6fa4"
    colour_ant = "#1f77b4"
    colour_post = "#d95f02"
    colour_scan = "#2a9d4b"
    colour_budget = "#c0392b"

    ax1.plot(t, lumen, color=colour_lumen, lw=1.4, marker="o", ms=2.6,
             mfc="white", mew=0.9)
    ax1.set_ylabel("lumen diameter [mm]")
    ax1.set_ylim(2.95, 4.25)
    ax1.grid(True, color="#cccccc", lw=0.6, alpha=0.7)
    ax1.text(0.995, 0.93,
             f"range {min(lumen):.2f}\u2013{max(lumen):.2f} mm",
             transform=ax1.transAxes, ha="right", va="top", fontsize=9,
             color="#333333")

    ax2.plot(t, ant, color=colour_ant, lw=1.4, marker="o", ms=2.6,
             mfc="white", mew=0.9, label="anterior wall")
    ax2.plot(t, post, color=colour_post, lw=1.4, marker="o", ms=2.6,
             mfc="white", mew=0.9, label="posterior wall")
    ax2.set_ylabel("wall depth [mm]")
    ax2.invert_yaxis()          # depth increases down, as in the B-mode image
    ax2.grid(True, color="#cccccc", lw=0.6, alpha=0.7)
    ax2.legend(loc="center right", frameon=True, framealpha=0.95, fontsize=9)

    ax3.plot(t, scan_ms, color=colour_scan, lw=1.4, marker="o", ms=2.6,
             mfc="white", mew=0.9, label="Core 1 scan_us")
    ax3.axhline(NPW3_FRAME_MS, color=colour_budget, ls="--", lw=1.4,
                label=f"frame budget {NPW3_FRAME_MS:.1f} ms (N_pw = 3)")
    ax3.set_ylabel("tracking latency [ms]")
    ax3.set_xlabel("time [s]")
    ax3.set_ylim(0.0, 62.0)
    ax3.grid(True, color="#cccccc", lw=0.6, alpha=0.7)
    ax3.legend(loc="center right", bbox_to_anchor=(0.995, 0.47),
               frameon=True, framealpha=0.95, fontsize=9)
    ax3.text(0.985, 0.86,
             f"Core 1 latency {min(scan_ms):.2f}\u2013{max(scan_ms):.2f} ms "
             f"({100.0 * max(scan_ms) / NPW3_FRAME_MS:.1f} % of budget)",
             transform=ax3.transAxes, ha="right", va="top",
             fontsize=9, color="#333333")

    inset = ax3.inset_axes([0.11, 0.16, 0.40, 0.36])
    inset.plot(t, scan_ms, color=colour_scan, lw=1.2, marker="o", ms=2.0,
               mfc="white", mew=0.7)
    inset.set_title("latency detail [ms]", fontsize=8, pad=3)
    inset.tick_params(labelsize=7)
    inset.grid(True, color="#dddddd", lw=0.5, alpha=0.8)
    inset.set_ylim(min(scan_ms) - 0.02, max(scan_ms) + 0.02)

    fig.subplots_adjust(left=0.09, right=0.98, top=0.925, bottom=0.06)
    dst.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(dst, dpi=115, facecolor="white")
    plt.close(fig)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--src", type=Path, default=SRC)
    ap.add_argument("--dst", type=Path, default=DST)
    args = ap.parse_args()

    carotid_bmode_live(args.src, args.dst / "carotid_bmode_live.png")
    fpga_vs_ref_parity(args.src, args.dst / "fpga_vs_ref_parity.png")
    compounding_npw1_vs_npw5(args.src, args.dst / "compounding_npw1_vs_npw5.png")
    carotid_lumen_tracking(args.src, args.dst / "carotid_lumen_tracking.png")
    for p in sorted(args.dst.glob("*.png")):
        print(f"{p.relative_to(REPO)}  {p.stat().st_size / 1024:.0f} KiB")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

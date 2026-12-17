#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Render docs/images/architecture_overview.png, the README system diagram.

Deliberately a static PNG (not Mermaid): GitHub shrinks wide Mermaid
flowcharts to column width, which makes the text unreadable. Five boxes,
large type, one return path along the bottom.

Usage:  uv run python scripts/render_architecture.py
"""

from __future__ import annotations

from pathlib import Path

import matplotlib

matplotlib.use("Agg", force=True)
import matplotlib.pyplot as plt  # noqa: E402
from matplotlib.patches import FancyArrowPatch, FancyBboxPatch  # noqa: E402

REPO = Path(__file__).resolve().parents[1]
OUT = REPO / "docs" / "images" / "architecture_overview.png"

BOXES = [
    # x, width, title, body, edge colour
    (1.5, 20.0, "Host PC", "RF sender (UDP)\nViewer · capture", "#31597a"),
    (25.5, 21.0, "Core 0 · Linux", "Ingest + daemon\ndriver · arm gate", "#1e7a6e"),
    (50.5, 23.0, "FPGA · 100 MHz",
     "Sequencer + CSR\n16-lane DAS -> Hilbert/log\n3x AXI3 F2S masters", "#b35c1e"),
    (77.5, 19.0, "DDR3", "Carve-out pools\nRF banks · ACC0/1\nPIX_A/B · telemetry", "#5b6b3a"),
    (100.5, 19.0, "Core 1 · RTOS",
     "Wall tracker\n64 KiB OCRAM\n~1.3 ms / frame", "#6e4a9e"),
]
# (next box x, arrow label) for the four left-to-right arrows
ARROWS = [(25.5, "UDP"), (50.5, "ARM"), (77.5, "F2S"), (100.5, "ACC")]


def main() -> None:
    fig, ax = plt.subplots(figsize=(12.0, 4.6), dpi=200)
    ax.set_xlim(0, 121)
    ax.set_ylim(0, 46)
    ax.axis("off")
    fig.subplots_adjust(left=0.005, right=0.995, top=0.99, bottom=0.01)

    y0, h = 17.0, 23.0
    for x, w, title, body, colour in BOXES:
        ax.add_patch(FancyBboxPatch(
            (x, y0), w, h, boxstyle="round,pad=0.4,rounding_size=1.6",
            facecolor="white", edgecolor=colour, linewidth=2.6,
        ))
        ax.text(x + w / 2, y0 + h - 4.4, title, ha="center", va="center",
                fontsize=16, fontweight="bold", color="#1a1a1a")
        ax.text(x + w / 2, y0 + h / 2 - 2.6, body, ha="center", va="center",
                fontsize=12.0, color="#333333", linespacing=1.5)

    for (x, w, *_), (x2, label) in zip(BOXES, ARROWS):
        x1 = x + w
        ax.add_patch(FancyArrowPatch(
            (x1 + 0.3, y0 + h / 2), (x2 - 0.3, y0 + h / 2),
            arrowstyle="-|>", mutation_scale=26, linewidth=2.2, color="#444444",
        ))

    # Return path: Core 1 telemetry/display data back to Core 0, along the bottom.
    x_core0 = 25.5 + 21.0 / 2
    x_core1 = 100.5 + 19.0 / 2
    ax.add_patch(FancyArrowPatch(
        (x_core1, y0 - 0.3), (x_core1, 7.0),
        arrowstyle="-", linewidth=2.0, color="#444444",
    ))
    ax.add_patch(FancyArrowPatch(
        (x_core1, 7.0), (x_core0, 7.0),
        arrowstyle="-", linewidth=2.0, color="#444444",
    ))
    ax.add_patch(FancyArrowPatch(
        (x_core0, 7.0), (x_core0, y0 - 0.6),
        arrowstyle="-|>", mutation_scale=26, linewidth=2.0, color="#444444",
    ))
    ax.text((x_core0 + x_core1) / 2, 3.4, "telemetry · display frames",
            ha="center", va="center", fontsize=12.5, color="#444444")

    OUT.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(OUT, dpi=200, facecolor="white")
    plt.close(fig)
    print(f"{OUT.relative_to(REPO)}  {OUT.stat().st_size / 1024:.0f} KiB")


if __name__ == "__main__":
    main()

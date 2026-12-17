#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Render docs/images/architecture_overview.png, the README system diagram.

Deliberately a static PNG (not Mermaid): GitHub shrinks wide Mermaid
flowcharts to column width, which makes the text unreadable. This layout is
near-square (5:4) so it displays tall and large in the README column: five
boxes in a vertical flow with the telemetry return lane on the right.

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

# y_bottom, height, title, body, edge colour
BOXES = [
    (59.0, 12.0, "Host PC",
     "RF sender (UDP)\nViewer · capture · check_ref", "#31597a"),
    (45.0, 12.0, "Core 0 · Linux",
     "Ingest + daemon\ndriver · arm gate", "#1e7a6e"),
    (29.5, 13.5, "FPGA fabric · 100 MHz",
     "Sequencer + CSR\n16-lane DAS -> Hilbert/log\n3x AXI3 F2S masters",
     "#b35c1e"),
    (15.5, 12.0, "DDR3 carve-out",
     "RF banks · ACC0/1 · telemetry\nPIX_A/B pixel banks", "#5b6b3a"),
    (1.5, 12.0, "Core 1 · FreeRTOS",
     "Wall tracker · 64 KiB OCRAM\n~1.3 ms per frame", "#6e4a9e"),
]
FLOW_LABELS = ["UDP", "ARM", "F2S", "ACC"]
X0, W = 13.0, 56.0
XC = X0 + W / 2


def main() -> None:
    fig, ax = plt.subplots(figsize=(9.0, 7.2), dpi=200)
    ax.set_xlim(0, 90)
    ax.set_ylim(0, 72)
    ax.axis("off")
    fig.subplots_adjust(left=0.005, right=0.995, top=0.99, bottom=0.005)

    for yb, h, title, body, colour in BOXES:
        ax.add_patch(FancyBboxPatch(
            (X0, yb), W, h, boxstyle="round,pad=0.4,rounding_size=1.6",
            facecolor="white", edgecolor=colour, linewidth=2.8,
        ))
        ax.text(XC, yb + h - 3.8, title, ha="center", va="center",
                fontsize=19, fontweight="bold", color="#1a1a1a")
        ax.text(XC, yb + h / 2 - 2.4, body, ha="center", va="center",
                fontsize=13.5, color="#333333", linespacing=1.5)

    # Downward flow: each box bottom to the next box top.
    for i, label in enumerate(FLOW_LABELS):
        y_from = BOXES[i][0]
        y_to = BOXES[i + 1][0] + BOXES[i + 1][1]
        ax.add_patch(FancyArrowPatch(
            (XC, y_from), (XC, y_to),
            arrowstyle="-|>", mutation_scale=26, linewidth=2.2, color="#444444",
        ))

    # Return lane: Core 1 telemetry/display data back up to Core 0, right side.
    y_core1_mid = BOXES[4][0] + BOXES[4][1] / 2
    y_core0_mid = BOXES[1][0] + BOXES[1][1] / 2
    xl = X0 + W + 11.0
    ax.add_patch(FancyArrowPatch(
        (X0 + W, y_core1_mid), (xl, y_core1_mid),
        arrowstyle="-", linewidth=2.0, color="#444444"))
    ax.add_patch(FancyArrowPatch(
        (xl, y_core1_mid), (xl, y_core0_mid),
        arrowstyle="-", linewidth=2.0, color="#444444"))
    ax.add_patch(FancyArrowPatch(
        (xl, y_core0_mid), (X0 + W + 0.4, y_core0_mid),
        arrowstyle="-|>", mutation_scale=26, linewidth=2.0, color="#444444"))
    ax.text(xl + 3.2, (y_core0_mid + y_core1_mid) / 2,
            "telemetry · display frames",
            ha="center", va="center", fontsize=13, color="#444444", rotation=90)

    OUT.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(OUT, dpi=200, facecolor="white")
    plt.close(fig)
    print(f"{OUT.relative_to(REPO)}  {OUT.stat().st_size / 1024:.0f} KiB")


if __name__ == "__main__":
    main()

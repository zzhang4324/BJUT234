#!/usr/bin/env python3
"""Draw the static PGM-index structure and lookup path for the report."""
from __future__ import annotations

from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import FancyArrowPatch, FancyBboxPatch

SURFACE = "#ffffff"
INK = "#191919"
MUTED = "#666666"
BLUE = "#257de0"
BLUE_FILL = "#dce9fb"
ORANGE = "#f47230"
ORANGE_FILL = "#fde7dc"
GRAY_FILL = "#f1f1f1"


def box(ax, x, y, w, h, text, fill, edge, fontsize=9, weight="normal"):
    patch = FancyBboxPatch(
        (x, y), w, h,
        boxstyle="round,pad=0.04,rounding_size=0.12",
        linewidth=1.2, edgecolor=edge, facecolor=fill, zorder=2,
    )
    ax.add_patch(patch)
    ax.text(
        x + w / 2, y + h / 2, text,
        ha="center", va="center", fontsize=fontsize,
        color=INK, fontweight=weight, zorder=3, linespacing=1.25,
    )


def arrow(ax, x1, y1, x2, y2):
    ax.add_patch(
        FancyArrowPatch(
            (x1, y1), (x2, y2),
            arrowstyle="-|>", mutation_scale=13,
            linewidth=1.3, color=MUTED, zorder=1,
        )
    )


def main() -> int:
    fig, ax = plt.subplots(figsize=(10, 5.8))
    ax.set_xlim(0, 10)
    ax.set_ylim(0, 6.2)
    ax.axis("off")
    fig.patch.set_facecolor(SURFACE)

    ax.text(
        0.25, 5.85, "Static PGM-index: levels and lookup path",
        ha="left", va="top", fontsize=14, fontweight="bold", color=INK,
    )

    # Structure: keys at the bottom, root at the top.
    box(ax, 0.35, 3.95, 2.0, 1.1,
        "Sorted key array A\nn × uint64", GRAY_FILL, MUTED, 9)
    box(ax, 2.85, 3.95, 2.0, 1.1,
        "Leaf PLA\nsegments (m)", BLUE_FILL, BLUE, 9)
    box(ax, 5.35, 3.95, 2.0, 1.1,
        "Upper PLA\nover segment keys", BLUE_FILL, BLUE, 9)
    box(ax, 7.85, 3.95, 1.85, 1.1,
        "Root PLA\n1 segment", BLUE_FILL, BLUE, 9)

    arrow(ax, 2.4, 4.5, 2.8, 4.5)
    arrow(ax, 4.9, 4.5, 5.3, 4.5)
    arrow(ax, 7.4, 4.5, 7.8, 4.5)

    ax.text(
        0.35, 3.45,
        "PGM-BIN routes at the leaf by binary-searching segment starts. "
        "PGM-REC descends through upper levels before the leaf.",
        ha="left", va="top", fontsize=8.5, color=MUTED,
    )

    # Lookup path.
    y = 1.15
    h = 1.35
    boxes = [
        (0.10, 1.80, "exact\nlower_bound(k)"),
        (2.15, 1.80, "route: rightmost\nsegment.key ≤ k"),
        (4.20, 1.90, "predict\np = intercept +\n⌊slope · (k − key)⌋"),
        (6.35, 1.90, "cap p, build window\n[p − ε, p + ε + 2)"),
        (8.50, 1.40, "exact search\nin A[lo : hi)"),
    ]
    for x, w, text in boxes:
        fill = ORANGE_FILL if text.startswith("cap") else BLUE_FILL
        edge = ORANGE if text.startswith("cap") else BLUE
        box(ax, x, y, w, h, text, fill, edge, 8.2)

    arrow(ax, 1.90, y + h / 2, 2.15, y + h / 2)
    arrow(ax, 3.95, y + h / 2, 4.20, y + h / 2)
    arrow(ax, 6.10, y + h / 2, 6.35, y + h / 2)
    arrow(ax, 8.25, y + h / 2, 8.50, y + h / 2)

    ax.text(
        0.25, 0.55,
        "Every prediction is verified by an exact search in the window; "
        "no timed configuration falls back to the full array.",
        ha="left", va="bottom", fontsize=8.2, color=MUTED,
    )

    out = Path("results/fig_architecture.png")
    fig.savefig(out, dpi=200, bbox_inches="tight", facecolor=SURFACE)
    plt.close(fig)
    print(f"Wrote {out}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

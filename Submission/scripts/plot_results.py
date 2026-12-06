#!/usr/bin/env python3
"""Render the five-seed summary into report figures.

Input:  results/five_seed_summary.csv
Output: results/fig4_space_latency.png
        results/fig_latency_vs_epsilon.png
        results/fig_build_segments.png

Palette: dataviz reference instance, light surface. Series 1 blue, series 2
orange; the array baseline is neutral gray context. Orange is below 3:1 on
white, so direct labels and the summary table provide the required relief.
"""
from __future__ import annotations

import sys
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import matplotlib.ticker as mticker
import numpy as np
import pandas as pd
from matplotlib.lines import Line2D

SURFACE = "#ffffff"
INK = "#191919"
MUTED = "#666666"
GRID = "#e7e7e7"
AXIS = "#c2c2c2"
BASELINE = "#666666"
SERIES = {"pgm_bin": "#257de0", "pgm_rec": "#f47230"}
MARKERS = {"pgm_bin": "o", "pgm_rec": "s"}
NAMES = {"pgm_bin": "PGM-BIN", "pgm_rec": "PGM-REC"}
DATASETS = ["uniform_1m", "uniform_10m", "wiki_1m", "wiki_10m"]
TITLES = {
    "uniform_1m": "uniform, 1M keys",
    "uniform_10m": "uniform, 10M keys",
    "wiki_1m": "wiki, 1M keys",
    "wiki_10m": "wiki, 10M keys",
}
EPSILONS = [64, 128, 256, 512, 1024, 2048]

plt.rcParams.update(
    {
        "font.family": "DejaVu Sans",
        "font.size": 9,
        "axes.edgecolor": AXIS,
        "axes.linewidth": 0.8,
        "axes.labelcolor": INK,
        "axes.titlecolor": INK,
        "xtick.color": MUTED,
        "ytick.color": MUTED,
        "text.color": INK,
        "figure.facecolor": SURFACE,
        "axes.facecolor": SURFACE,
        "savefig.facecolor": SURFACE,
        "savefig.dpi": 200,
    }
)


def style_axes(ax: plt.Axes) -> None:
    ax.spines["top"].set_visible(False)
    ax.spines["right"].set_visible(False)
    ax.tick_params(length=0, labelsize=8.5)
    ax.set_axisbelow(True)
    ax.grid(axis="y", color=GRID, linewidth=0.8, linestyle="-")
    ax.grid(axis="x", visible=False)


def numeric(frame: pd.DataFrame, column: str) -> pd.Series:
    return pd.to_numeric(frame[column], errors="coerce")


def series_handles() -> list[Line2D]:
    handles = [
        Line2D(
            [], [], color=SERIES["pgm_bin"], marker="o", linewidth=2,
            markersize=7, markerfacecolor=SERIES["pgm_bin"],
            markeredgecolor=SURFACE, markeredgewidth=1.4,
            label=NAMES["pgm_bin"],
        ),
        Line2D(
            [], [], color=SERIES["pgm_rec"], marker="s", linewidth=2,
            markersize=7, markerfacecolor=SERIES["pgm_rec"],
            markeredgecolor=SURFACE, markeredgewidth=1.4,
            label=NAMES["pgm_rec"],
        ),
        Line2D(
            [], [], color=BASELINE, linewidth=1.4, linestyle=(0, (5, 4)),
            label="array lower_bound",
        ),
    ]
    return handles


def add_legend(fig: plt.Figure) -> None:
    fig.legend(
        handles=series_handles(),
        loc="upper right",
        bbox_to_anchor=(0.985, 0.985),
        ncol=3,
        frameon=False,
        fontsize=8.5,
        handlelength=2.4,
        columnspacing=1.4,
    )


def plot_space_latency(summary: pd.DataFrame, out: Path) -> None:
    fig = plt.figure(figsize=(10, 8.2))
    grid = fig.add_gridspec(
        2, 2, top=0.87, bottom=0.095, left=0.085, right=0.985,
        hspace=0.30, wspace=0.18,
    )

    for index, dataset in enumerate(DATASETS):
        ax = fig.add_subplot(grid[index // 2, index % 2])
        block = summary[summary["dataset"] == dataset]

        baseline = block[block["method"] == "array_lower_bound"]
        baseline_ns = float(numeric(baseline, "latency_median_ns").median())
        ax.axvline(
            baseline_ns, color=BASELINE, linewidth=1.4,
            linestyle=(0, (5, 4)), zorder=1,
        )
        ax.annotate(
            "array", xy=(baseline_ns, 1.0), xycoords=("data", "axes fraction"),
            xytext=(-4, -4), textcoords="offset points", rotation=90,
            ha="right", va="top", fontsize=7, color=MUTED,
        )

        for method in ("pgm_bin", "pgm_rec"):
            sub = block[block["method"] == method].copy()
            sub["epsilon_leaf"] = numeric(sub, "epsilon_leaf")
            sub = sub.sort_values("epsilon_leaf")
            x = numeric(sub, "latency_median_ns").to_numpy()
            y = numeric(sub, "index_bytes_median").to_numpy() / 1024.0
            q1 = numeric(sub, "latency_q1_ns").to_numpy()
            q3 = numeric(sub, "latency_q3_ns").to_numpy()
            xerr = np.vstack((x - q1, q3 - x))
            ax.errorbar(
                x, y, xerr=xerr, fmt=MARKERS[method] + "-",
                color=SERIES[method], ecolor=SERIES[method],
                elinewidth=1.0, capsize=2.5, capthick=1.0,
                linewidth=2.0, markersize=7,
                markerfacecolor=SERIES[method], markeredgecolor=SURFACE,
                markeredgewidth=1.4, zorder=3,
            )
            eps = sub["epsilon_leaf"].to_numpy(dtype=int)
            for position in (0, len(eps) - 1):
                if method == "pgm_bin":
                    offset = (7, 6) if position == 0 else (-34, 8)
                else:
                    offset = (7, -13)
                ax.annotate(
                    f"ε={eps[position]}",
                    (x[position], y[position]),
                    textcoords="offset points",
                    xytext=offset,
                    fontsize=7,
                    color=MUTED,
                )

        ax.set_yscale("log")
        ax.yaxis.set_major_locator(mticker.LogLocator(base=10, numticks=12))
        ax.yaxis.set_minor_locator(mticker.NullLocator())
        ax.yaxis.set_major_formatter(mticker.FuncFormatter(lambda v, _: f"{v:g}"))
        ax.set_title(TITLES[dataset], loc="left", fontsize=10, fontweight="semibold", pad=7)
        ax.margins(x=0.10, y=0.12)
        style_axes(ax)

    fig.suptitle(
        "Space–latency trade-off for the static PGM-index",
        x=0.085, y=0.965, ha="left", fontsize=13, fontweight="semibold",
    )
    fig.text(
        0.085, 0.925,
        "Five seeds, 1M queries per condition; horizontal bars are IQR. "
        "Lower-left is better.",
        ha="left", fontsize=8.8, color=MUTED,
    )
    add_legend(fig)
    fig.supxlabel("median latency (ns/query)", x=0.54, y=0.025, fontsize=10)
    fig.supylabel("index size (KiB)", x=0.02, y=0.5, fontsize=10)
    fig.savefig(out)
    plt.close(fig)


def plot_latency_vs_epsilon(summary: pd.DataFrame, out: Path) -> None:
    fig = plt.figure(figsize=(10, 8.2))
    grid = fig.add_gridspec(
        2, 2, top=0.87, bottom=0.095, left=0.085, right=0.985,
        hspace=0.30, wspace=0.18,
    )

    for index, dataset in enumerate(DATASETS):
        ax = fig.add_subplot(grid[index // 2, index % 2])
        block = summary[summary["dataset"] == dataset]

        baseline = block[block["method"] == "array_lower_bound"]
        baseline_ns = float(numeric(baseline, "latency_median_ns").median())
        ax.axhline(
            baseline_ns, color=BASELINE, linewidth=1.4,
            linestyle=(0, (5, 4)), zorder=1,
        )
        ax.annotate(
            "array", xy=(1.0, baseline_ns), xycoords=("axes fraction", "data"),
            xytext=(-4, 4), textcoords="offset points", ha="right",
            va="bottom", fontsize=7, color=MUTED,
        )

        for method in ("pgm_bin", "pgm_rec"):
            sub = block[block["method"] == method].copy()
            sub["epsilon_leaf"] = numeric(sub, "epsilon_leaf")
            sub = sub.sort_values("epsilon_leaf")
            x = sub["epsilon_leaf"].to_numpy(dtype=float)
            y = numeric(sub, "latency_median_ns").to_numpy()
            q1 = numeric(sub, "latency_q1_ns").to_numpy()
            q3 = numeric(sub, "latency_q3_ns").to_numpy()
            yerr = np.vstack((y - q1, q3 - y))
            ax.errorbar(
                x, y, yerr=yerr, fmt=MARKERS[method] + "-",
                color=SERIES[method], ecolor=SERIES[method],
                elinewidth=1.0, capsize=2.5, capthick=1.0,
                linewidth=2.0, markersize=7,
                markerfacecolor=SERIES[method], markeredgecolor=SURFACE,
                markeredgewidth=1.4, zorder=3,
            )

        ax.set_xscale("log", base=2)
        ax.set_xticks(EPSILONS)
        ax.set_xticklabels([str(e) for e in EPSILONS])
        ax.xaxis.set_minor_locator(mticker.NullLocator())
        ax.set_title(TITLES[dataset], loc="left", fontsize=10, fontweight="semibold", pad=7)
        ax.margins(x=0.08, y=0.14)
        style_axes(ax)

    fig.suptitle(
        "Lookup latency across the leaf error budget",
        x=0.085, y=0.965, ha="left", fontsize=13, fontweight="semibold",
    )
    fig.text(
        0.085, 0.925,
        "Five seeds, 1M queries per condition; vertical bars are IQR. "
        "The dashed line is full-array binary search.",
        ha="left", fontsize=8.8, color=MUTED,
    )
    add_legend(fig)
    fig.supxlabel("leaf epsilon ε", x=0.54, y=0.025, fontsize=10)
    fig.supylabel("median latency (ns/query)", x=0.02, y=0.5, fontsize=10)
    fig.savefig(out)
    plt.close(fig)


def plot_build_segments(summary: pd.DataFrame, out: Path) -> None:
    families = [("uniform", "uniform"), ("wiki", "wiki")]
    metrics = [
        ("leaf_segments_median", "leaf segments", "Leaf segment count"),
        ("build_ms_median", "build time (ms)", "Single-threaded build time"),
    ]
    colors = {"1m": SERIES["pgm_bin"], "10m": SERIES["pgm_rec"]}

    fig = plt.figure(figsize=(10, 7.4))
    grid = fig.add_gridspec(
        2, 2, top=0.85, bottom=0.11, left=0.085, right=0.985,
        hspace=0.32, wspace=0.20,
    )

    for row, (column, _, title) in enumerate(metrics):
        for col, (family, _) in enumerate(families):
            ax = fig.add_subplot(grid[row, col])
            for size in ("1m", "10m"):
                dataset = f"{family}_{size}"
                block = summary[(summary["dataset"] == dataset) & (summary["method"] == "pgm_bin")].copy()
                block["epsilon_leaf"] = numeric(block, "epsilon_leaf")
                block = block.sort_values("epsilon_leaf")
                x = block["epsilon_leaf"].to_numpy(dtype=float)
                y = numeric(block, column).to_numpy()
                ax.plot(
                    x, y, color=colors[size], marker="o" if size == "1m" else "s",
                    linewidth=2, markersize=7, markeredgecolor=SURFACE,
                    markeredgewidth=1.4, zorder=3,
                )
                if len(x):
                    ax.annotate(
                        size.upper(), (x[0], y[0]),
                        textcoords="offset points", xytext=(8, 4),
                        fontsize=7.5, color=MUTED,
                    )
            ax.set_xscale("log", base=2)
            ax.set_xticks(EPSILONS)
            ax.set_xticklabels([str(e) for e in EPSILONS])
            ax.xaxis.set_minor_locator(mticker.NullLocator())
            ax.set_title(
                f"{family}, {title.lower()}", loc="left",
                fontsize=9.5, fontweight="semibold", pad=7,
            )
            ax.margins(x=0.10, y=0.16)
            ax.set_ylim(bottom=0)
            style_axes(ax)

    fig.suptitle(
        "Construction cost of the leaf level (PGM-BIN)",
        x=0.085, y=0.965, ha="left", fontsize=13, fontweight="semibold",
    )
    fig.text(
        0.085, 0.925,
        "Medians over five seeds. Segment count and build time exclude data "
        "loading and query generation.",
        ha="left", fontsize=8.8, color=MUTED,
    )
    fig.legend(
        handles=[
            Line2D([], [], color=colors["1m"], marker="o", linewidth=2,
                   markersize=7, markeredgecolor=SURFACE, markeredgewidth=1.4,
                   label="1M keys"),
            Line2D([], [], color=colors["10m"], marker="s", linewidth=2,
                   markersize=7, markeredgecolor=SURFACE, markeredgewidth=1.4,
                   label="10M keys"),
        ],
        loc="upper right", bbox_to_anchor=(0.985, 0.985), ncol=2,
        frameon=False, fontsize=8.5,
    )
    fig.supxlabel("leaf epsilon ε", x=0.54, y=0.025, fontsize=10)
    fig.savefig(out)
    plt.close(fig)


def main(argv: list[str]) -> int:
    source = Path(argv[1] if len(argv) > 1 else "results/five_seed_summary.csv")
    if not source.is_file():
        print(f"missing input: {source}", file=sys.stderr)
        return 2
    summary = pd.read_csv(source)
    out_dir = source.parent

    plot_space_latency(summary, out_dir / "fig4_space_latency.png")
    plot_latency_vs_epsilon(summary, out_dir / "fig_latency_vs_epsilon.png")
    plot_build_segments(summary, out_dir / "fig_build_segments.png")
    print(f"Wrote figures to {out_dir}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv))

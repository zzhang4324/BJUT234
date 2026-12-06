#!/usr/bin/env python3
"""Render extension-workload figures from the five-seed and extension summaries.

Inputs: results/five_seed_summary.csv, results/extension_summary.csv
Outputs:
  results/fig_mixed_workload.png    uniform/wiki, existing vs 50/50 mixed
  results/fig_lognormal_latency.png lognormal, existing vs mixed
"""
from __future__ import annotations

import sys
from pathlib import Path

# Under `python -I`, the script directory is not on sys.path.
sys.path.insert(0, str(Path(__file__).resolve().parent))

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import matplotlib.ticker as mticker
import numpy as np
import pandas as pd
from matplotlib.lines import Line2D

from plot_results import (
    AXIS,
    BASELINE,
    EPSILONS,
    GRID,
    INK,
    MARKERS,
    MUTED,
    NAMES,
    SERIES,
    SURFACE,
    numeric,
    style_axes,
)

EXISTING = "uniform_existing_rank"
MIXED = "mixed_hits_and_verified_misses"
SHORT = {EXISTING: "existing", MIXED: "mixed"}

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


def load_combined(five_path: Path, extension_path: Path) -> pd.DataFrame:
    five = pd.read_csv(five_path)
    if "workload" not in five:
        five["workload"] = EXISTING
    # Baseline rows in the older five-seed log predate the workload field.
    five["workload"] = five["workload"].fillna(EXISTING)
    extension = pd.read_csv(extension_path)
    combined = pd.concat([five, extension], ignore_index=True)
    combined["epsilon_leaf"] = pd.to_numeric(
        combined["epsilon_leaf"], errors="coerce"
    )
    combined = combined.drop_duplicates(
        subset=["dataset", "method", "epsilon_leaf", "workload"], keep="last"
    )
    return combined


def block_for(
    frame: pd.DataFrame, dataset: str, method: str, workload: str
) -> pd.DataFrame:
    block = frame[
        (frame["dataset"] == dataset)
        & (frame["method"] == method)
        & (frame["workload"] == workload)
    ].copy()
    return block.sort_values("epsilon_leaf")


def errorbars(sub: pd.DataFrame) -> tuple[np.ndarray, np.ndarray, np.ndarray]:
    x = sub["epsilon_leaf"].to_numpy(dtype=float)
    y = numeric(sub, "latency_median_ns").to_numpy()
    q1 = numeric(sub, "latency_q1_ns").to_numpy()
    q3 = numeric(sub, "latency_q3_ns").to_numpy()
    return x, y, np.vstack((y - q1, q3 - y))


def plot_mixed_uniform_wiki(combined: pd.DataFrame, out: Path) -> None:
    datasets = ["uniform_1m", "uniform_10m", "wiki_1m", "wiki_10m"]
    titles = {
        "uniform_1m": "uniform, 1M keys",
        "uniform_10m": "uniform, 10M keys",
        "wiki_1m": "wiki, 1M keys",
        "wiki_10m": "wiki, 10M keys",
    }

    fig = plt.figure(figsize=(10, 8.2))
    grid = fig.add_gridspec(
        2, 2, top=0.84, bottom=0.095, left=0.085, right=0.985,
        hspace=0.32, wspace=0.18,
    )

    for index, dataset in enumerate(datasets):
        ax = fig.add_subplot(grid[index // 2, index % 2])
        for workload, linestyle, filled in (
            (EXISTING, "-", True),
            (MIXED, "--", False),
        ):
            baseline = block_for(
                combined, dataset, "array_lower_bound", workload
            )
            if not baseline.empty:
                baseline_ns = float(
                    numeric(baseline, "latency_median_ns").median()
                )
                ax.axhline(
                    baseline_ns,
                    color=BASELINE,
                    linewidth=1.2,
                    linestyle=(0, (5, 4)) if workload == EXISTING else (0, (2, 3)),
                    zorder=1,
                )
                if workload == EXISTING:
                    anchor_x, offset_x, offset_y, align = 0.0, 4, -10, "left"
                else:
                    anchor_x, offset_x, offset_y, align = 1.0, -3, -10, "right"
                ax.annotate(
                    f"array {SHORT[workload]}",
                    xy=(anchor_x, baseline_ns),
                    xycoords=("axes fraction", "data"),
                    xytext=(offset_x, offset_y),
                    textcoords="offset points",
                    ha=align,
                    fontsize=6.8,
                    color=MUTED,
                )

            for method in ("pgm_bin", "pgm_rec"):
                sub = block_for(combined, dataset, method, workload)
                if sub.empty:
                    continue
                x, y, yerr = errorbars(sub)
                ax.errorbar(
                    x,
                    y,
                    yerr=yerr,
                    fmt=MARKERS[method] + linestyle,
                    color=SERIES[method],
                    ecolor=SERIES[method],
                    elinewidth=0.9,
                    capsize=2.2,
                    capthick=0.9,
                    linewidth=1.9,
                    markersize=6.5,
                    markerfacecolor=SERIES[method] if filled else SURFACE,
                    markeredgecolor=SERIES[method],
                    markeredgewidth=1.2,
                    zorder=3 if filled else 4,
                )

        ax.set_xscale("log", base=2)
        ax.set_xticks(EPSILONS)
        ax.set_xticklabels([str(e) for e in EPSILONS])
        ax.xaxis.set_minor_locator(mticker.NullLocator())
        ax.set_title(titles[dataset], loc="left", fontsize=10, fontweight="semibold", pad=7)
        ax.margins(x=0.08, y=0.14)
        style_axes(ax)

    handles = [
        Line2D([], [], color=SERIES["pgm_bin"], marker="o", linestyle="-",
               linewidth=1.9, markersize=6.5, markeredgecolor=SERIES["pgm_bin"],
               label="BIN existing"),
        Line2D([], [], color=SERIES["pgm_bin"], marker="o", linestyle="--",
               linewidth=1.9, markersize=6.5, markerfacecolor=SURFACE,
               markeredgecolor=SERIES["pgm_bin"], label="BIN mixed"),
        Line2D([], [], color=SERIES["pgm_rec"], marker="s", linestyle="-",
               linewidth=1.9, markersize=6.5, markeredgecolor=SERIES["pgm_rec"],
               label="REC existing"),
        Line2D([], [], color=SERIES["pgm_rec"], marker="s", linestyle="--",
               linewidth=1.9, markersize=6.5, markerfacecolor=SURFACE,
               markeredgecolor=SERIES["pgm_rec"], label="REC mixed"),
    ]
    fig.legend(
        handles=handles, loc="upper right", bbox_to_anchor=(0.985, 0.985),
        ncol=4, frameon=False, fontsize=8.2, handlelength=2.3,
        columnspacing=1.2,
    )
    fig.suptitle(
        "Existing-key vs 50/50 mixed workload",
        x=0.085, y=0.965, ha="left", fontsize=13, fontweight="semibold",
    )
    fig.text(
        0.085, 0.925,
        "Five seeds, 1M queries; bars are IQR. Solid = existing keys, "
        "dashed/hollow = 50/50 hits and verified misses.",
        ha="left", fontsize=8.8, color=MUTED,
    )
    fig.supxlabel("leaf epsilon ε", x=0.54, y=0.025, fontsize=10)
    fig.supylabel("median latency (ns/query)", x=0.02, y=0.5, fontsize=10)
    fig.savefig(out)
    plt.close(fig)


def plot_lognormal(combined: pd.DataFrame, out: Path) -> None:
    datasets = [("lognormal_1m", "1M"), ("lognormal_10m", "10M")]
    workloads = [(EXISTING, "existing keys"), (MIXED, "50/50 mixed")]

    fig = plt.figure(figsize=(10, 8.2))
    grid = fig.add_gridspec(
        2, 2, top=0.85, bottom=0.095, left=0.085, right=0.985,
        hspace=0.32, wspace=0.18,
    )

    for row, (dataset, size_label) in enumerate(datasets):
        for col, (workload, workload_label) in enumerate(workloads):
            ax = fig.add_subplot(grid[row, col])

            baseline = block_for(
                combined, dataset, "array_lower_bound", workload
            )
            if not baseline.empty:
                baseline_ns = float(
                    numeric(baseline, "latency_median_ns").median()
                )
                ax.axhline(
                    baseline_ns, color=BASELINE, linewidth=1.4,
                    linestyle=(0, (5, 4)), zorder=1,
                )
                ax.annotate(
                    "array", xy=(1.0, baseline_ns),
                    xycoords=("axes fraction", "data"),
                    xytext=(-3, 3), textcoords="offset points",
                    ha="right", fontsize=7, color=MUTED,
                )

            for method in ("pgm_bin", "pgm_rec"):
                sub = block_for(combined, dataset, method, workload)
                if sub.empty:
                    continue
                x, y, yerr = errorbars(sub)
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
            ax.set_title(
                f"lognormal {size_label}, {workload_label}",
                loc="left", fontsize=10, fontweight="semibold", pad=7,
            )
            ax.margins(x=0.08, y=0.14)
            style_axes(ax)

    handles = [
        Line2D([], [], color=SERIES["pgm_bin"], marker="o", linestyle="-",
               linewidth=2, markersize=7, markeredgecolor=SURFACE,
               label=NAMES["pgm_bin"]),
        Line2D([], [], color=SERIES["pgm_rec"], marker="s", linestyle="-",
               linewidth=2, markersize=7, markeredgecolor=SURFACE,
               label=NAMES["pgm_rec"]),
        Line2D([], [], color=BASELINE, linewidth=1.4,
               linestyle=(0, (5, 4)), label="array lower_bound"),
    ]
    fig.legend(
        handles=handles, loc="upper right", bbox_to_anchor=(0.985, 0.985),
        ncol=3, frameon=False, fontsize=8.5, handlelength=2.4,
        columnspacing=1.3,
    )
    fig.suptitle(
        "Lognormal keys: latency vs epsilon",
        x=0.085, y=0.965, ha="left", fontsize=13, fontweight="semibold",
    )
    fig.text(
        0.085, 0.925,
        "Five seeds, 1M queries; bars are IQR. The 50/50 mixed workload uses "
        "verified misses.",
        ha="left", fontsize=8.8, color=MUTED,
    )
    fig.supxlabel("leaf epsilon ε", x=0.54, y=0.025, fontsize=10)
    fig.supylabel("median latency (ns/query)", x=0.02, y=0.5, fontsize=10)
    fig.savefig(out)
    plt.close(fig)


def main(argv: list[str]) -> int:
    five_path = Path(
        argv[1] if len(argv) > 1 else "results/five_seed_summary.csv"
    )
    extension_path = Path(
        argv[2] if len(argv) > 2 else "results/extension_summary.csv"
    )
    if not five_path.is_file() or not extension_path.is_file():
        print("missing summary input", file=sys.stderr)
        return 2

    combined = load_combined(five_path, extension_path)
    out_dir = extension_path.parent
    plot_mixed_uniform_wiki(combined, out_dir / "fig_mixed_workload.png")
    plot_lognormal(combined, out_dir / "fig_lognormal_latency.png")
    print(f"Wrote extension figures to {out_dir}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv))

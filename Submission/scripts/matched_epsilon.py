#!/usr/bin/env python3
"""Matched-epsilon analysis required by the Phase II review proposal.

The review proposal changes the primary comparison from "best tuned
configuration per method" to "same leaf epsilon in each column".  This script
reads the per-seed five-seed matrix and reports, for every dataset and leaf
epsilon:

  * BIN and REC median latency;
  * the absolute and relative (REC/BIN) difference;
  * a paired bootstrap interval over seed blocks for the mean ratio;
  * the small-epsilon pass flag (upper 95% bound < 1);
  * the largest/smallest latency spread at fixed epsilon and its upper bound,
    used for the large-epsilon practical-equivalence rule (<= 1.10).

IMPORTANT: the current matrix has five seeds and one timed batch per seed.  It
is a *preliminary diagnostic*, not the 10-seed x 3-batch confirmatory panel
specified in the proposal.  The intervals below therefore cannot sign off the
Figure 4 conclusion; they only describe the existing data.

Input:  results/results_five_seed.csv
Output: results/matched_epsilon.csv
        results/matched_epsilon_summary.md
"""
from __future__ import annotations

from pathlib import Path

import numpy as np
import pandas as pd

ROOT = Path(__file__).resolve().parents[1]
RESULTS = ROOT / "results"
SOURCE = RESULTS / "results_five_seed.csv"
OUT_CSV = RESULTS / "matched_epsilon.csv"
OUT_MD = RESULTS / "matched_epsilon_summary.md"

DATASETS = {
    "uniform_1m": "uniform 1M",
    "uniform_10m": "uniform 10M",
    "wiki_1m": "wiki 1M",
    "wiki_10m": "wiki 10M",
}
SMALL_EPS = (64, 128, 256)
LARGE_EPS = (512, 1024, 2048)
BOOTSTRAP_REPS = 20_000
BOOTSTRAP_SEED = 2026_12_05
EQUIVALENCE_TOLERANCE = 1.10

# Rows highlighted in the report: the three comparisons listed in Table 1 of
# the review proposal plus the actual smallest best-to-best gap.
HEADLINE = (
    ("uniform_1m", 64),
    ("uniform_10m", 64),
    ("uniform_10m", 128),
    ("wiki_1m", 64),
    ("wiki_10m", 64),
)


def bootstrap_mean_ci(values: np.ndarray, rng: np.random.Generator):
    """Percentile bootstrap interval for the mean of paired seed statistics."""
    values = np.asarray(values, dtype=float)
    draws = rng.integers(0, values.size, size=(BOOTSTRAP_REPS, values.size))
    means = values[draws].mean(axis=1)
    low, high = np.percentile(means, [2.5, 97.5])
    return float(low), float(high)


def normalise(frame: pd.DataFrame) -> pd.DataFrame:
    frame = frame.copy()
    frame["dataset"] = (
        frame["dataset"].astype(str).str.replace("data/", "", regex=False)
    )
    frame["dataset"] = frame["dataset"].str.replace(".bin", "", regex=False)
    frame["mean_ns_per_query"] = pd.to_numeric(
        frame["mean_ns_per_query"], errors="coerce"
    )
    frame["epsilon_leaf"] = pd.to_numeric(frame["epsilon_leaf"], errors="coerce")
    frame["index_bytes"] = pd.to_numeric(frame["index_bytes"], errors="coerce")
    frame["height"] = pd.to_numeric(frame["height"], errors="coerce")
    frame["mismatches"] = pd.to_numeric(frame["mismatches"], errors="coerce")
    return frame


def build_rows(frame: pd.DataFrame, rng: np.random.Generator) -> pd.DataFrame:
    rows: list[dict] = []
    for dataset, label in DATASETS.items():
        block = frame[frame["dataset"] == dataset]
        for epsilon in sorted(
            block.loc[block["method"] == "pgm_bin", "epsilon_leaf"].dropna().unique()
        ):
            bin_rows = block[
                (block["method"] == "pgm_bin")
                & (block["epsilon_leaf"] == epsilon)
            ].set_index("seed")
            rec_rows = block[
                (block["method"] == "pgm_rec")
                & (block["epsilon_leaf"] == epsilon)
            ].set_index("seed")
            seeds = bin_rows.index.intersection(rec_rows.index)
            if seeds.empty:
                continue

            bin_ns = bin_rows.loc[seeds, "mean_ns_per_query"].astype(float)
            rec_ns = rec_rows.loc[seeds, "mean_ns_per_query"].astype(float)
            ratio = (rec_ns / bin_ns).to_numpy()
            spread = (
                np.maximum(bin_ns.to_numpy(), rec_ns.to_numpy())
                / np.minimum(bin_ns.to_numpy(), rec_ns.to_numpy())
            )
            ratio_low, ratio_high = bootstrap_mean_ci(ratio, rng)
            spread_low, spread_high = bootstrap_mean_ci(spread, rng)

            bin_index = float(bin_rows.loc[seeds, "index_bytes"].median())
            rec_index = float(rec_rows.loc[seeds, "index_bytes"].median())
            epsilon_int = int(epsilon)
            rows.append(
                {
                    "dataset": dataset,
                    "dataset_label": label,
                    "epsilon_leaf": epsilon_int,
                    "seeds": int(seeds.size),
                    "bin_median_ns": round(float(bin_ns.median()), 3),
                    "rec_median_ns": round(float(rec_ns.median()), 3),
                    "delta_ns": round(
                        float(rec_ns.median() - bin_ns.median()), 3
                    ),
                    "ratio_of_medians": round(
                        float(rec_ns.median() / bin_ns.median()), 4
                    ),
                    "paired_mean_ratio": round(float(ratio.mean()), 4),
                    "ratio_ci_low": round(ratio_low, 4),
                    "ratio_ci_high": round(ratio_high, 4),
                    "rec_faster_seeds": int((ratio < 1).sum()),
                    "bin_index_bytes": int(bin_index),
                    "rec_index_bytes": int(rec_index),
                    "rec_extra_bytes": int(rec_index - bin_index),
                    "spread_mean": round(float(spread.mean()), 4),
                    "spread_ci_low": round(spread_low, 4),
                    "spread_ci_high": round(spread_high, 4),
                    "small_epsilon": epsilon_int in SMALL_EPS,
                    "small_epsilon_pass": bool(
                        epsilon_int in SMALL_EPS and ratio_high < 1.0
                    ),
                    "large_epsilon": epsilon_int in LARGE_EPS,
                    "large_epsilon_pass": bool(
                        epsilon_int in LARGE_EPS
                        and spread_high <= EQUIVALENCE_TOLERANCE
                    ),
                }
            )
    return pd.DataFrame(rows)


def fmt(value: float, digits: int = 1) -> str:
    return f"{value:.{digits}f}"


def markdown(summary: pd.DataFrame, runs: int, mismatches: int) -> str:
    lines: list[str] = []
    lines.append("# Matched-epsilon analysis (preliminary diagnostic)")
    lines.append("")
    lines.append(
        "Generated by `scripts/matched_epsilon.py` from "
        "`results/results_five_seed.csv`. Primary comparison: the same leaf "
        "epsilon in every column. Tuned optima are reported separately in the "
        "report and are **not** a routing-only comparison."
    )
    lines.append("")
    lines.append(
        "**Protocol caveat.** The existing matrix has five paired seeds and one "
        "timed batch per seed. The review proposal's confirmatory panel needs "
        "10 independent paired seeds and 3 warmed batches per seed, with "
        "balanced method order. These intervals are therefore a diagnostic of "
        "the existing runs, not the preregistered Figure 4 test. Bootstrap: "
        f"{BOOTSTRAP_REPS:,} percentile resamples of seed blocks, numpy seed "
        f"{BOOTSTRAP_SEED}. All {runs} PGM runs in the main matrix report "
        f"{mismatches} mismatches against full-array `lower_bound`."
    )
    lines.append("")
    lines.append("## Highlighted matched-epsilon rows")
    lines.append("")
    lines.append(
        "| Dataset | ε | BIN ns | REC ns | Δ ns (REC−BIN) | REC/BIN | "
        "Paired 95% CI | REC faster (seeds) |"
    )
    lines.append("|---|---:|---:|---:|---:|---:|---|---:|")
    for dataset, epsilon in HEADLINE:
        row = summary[
            (summary["dataset"] == dataset)
            & (summary["epsilon_leaf"] == epsilon)
        ].iloc[0]
        lines.append(
            f"| {row['dataset_label']} | {int(row['epsilon_leaf'])} | "
            f"{fmt(row['bin_median_ns'])} | {fmt(row['rec_median_ns'])} | "
            f"{row['delta_ns']:+.1f} | {row['ratio_of_medians']:.3f} | "
            f"[{row['ratio_ci_low']:.3f}, {row['ratio_ci_high']:.3f}] | "
            f"{int(row['rec_faster_seeds'])}/{int(row['seeds'])} |"
        )
    lines.append("")
    lines.append(
        "The smallest best-to-best gap is uniform 1M at ε=64: 62.8 vs 63.2 ns "
        "(0.4 ns), **not** wiki 10M. At wiki 10M / ε=64 the medians are 153.6 "
        "vs 154.6 ns, so REC is 1.0 ns *slower*, although the paired seed "
        "ratios straddle 1. The uniform 10M / ε=128 cell is the only one with a "
        "REC median below BIN (139.0 vs 132.0 ns, −7.0 ns), and even there the "
        "upper paired bound does not exclude 1."
    )
    lines.append("")
    lines.append("## Small-epsilon rule (REC/BIN upper 95% bound < 1)")
    lines.append("")
    lines.append("| Dataset | ε=64 upper | ε=128 upper | ε=256 upper | Cells passing |")
    lines.append("|---|---:|---:|---:|---:|")
    for dataset, label in DATASETS.items():
        sub = summary[
            (summary["dataset"] == dataset)
            & (summary["epsilon_leaf"].isin(SMALL_EPS))
        ].set_index("epsilon_leaf")
        cells = [float(sub.loc[e, "ratio_ci_high"]) for e in SMALL_EPS]
        passed = int(sub["small_epsilon_pass"].sum())
        lines.append(
            f"| {label} | {cells[0]:.3f} | {cells[1]:.3f} | {cells[2]:.3f} | "
            f"{passed}/3 |"
        )
    total_small = int(summary["small_epsilon_pass"].sum())
    lines.append("")
    lines.append(
        f"**Result: {total_small}/12 small-epsilon cells meet the rule.** No "
        "dataset shows a repeatable REC latency advantage at small epsilon in "
        "the existing five-seed data."
    )
    lines.append("")
    lines.append(
        "## Large-epsilon practical-equivalence rule (spread upper 95% bound "
        "<= 1.10)"
    )
    lines.append("")
    lines.append("| Dataset | ε=512 upper | ε=1024 upper | ε=2048 upper | Cells passing |")
    lines.append("|---|---:|---:|---:|---:|")
    for dataset, label in DATASETS.items():
        sub = summary[
            (summary["dataset"] == dataset)
            & (summary["epsilon_leaf"].isin(LARGE_EPS))
        ].set_index("epsilon_leaf")
        cells = [float(sub.loc[e, "spread_ci_high"]) for e in LARGE_EPS]
        passed = int(sub["large_epsilon_pass"].sum())
        lines.append(
            f"| {label} | {cells[0]:.3f} | {cells[1]:.3f} | {cells[2]:.3f} | "
            f"{passed}/3 |"
        )
    total_large = int(summary["large_epsilon_pass"].sum())
    lines.append("")
    lines.append(
        f"**Result: {total_large}/12 large-epsilon cells meet the equivalence "
        "rule.** The methods do not converge to within 10% at every setting; "
        "wiki 10M is the clearest counterexample (spread 1.18–1.20)."
    )
    lines.append("")
    lines.append("## What this does and does not establish")
    lines.append("")
    lines.append(
        "- It replaces the tuned-optima headline with the preregistered "
        "matched-epsilon comparison and records raw ratios and deltas."
    )
    lines.append(
        "- It does **not** establish the paper's Figure 4 conclusion. There is "
        "no faithful author replay, no PGM-CSS, no original Web-log corpus, and "
        "the 10-seed x 3-batch protocol has not been run. Status: partial / "
        "inconclusive; original-condition test BLOCKED."
    )
    lines.append(
        "- Scale is a hypothesis for any difference, not a demonstrated cause. "
        "Routing-table bytes, layout and cache behaviour were not manipulated "
        "as independent factors."
    )
    return "\n".join(lines) + "\n"


def main() -> int:
    if not SOURCE.is_file():
        raise SystemExit(f"missing input: {SOURCE}")
    frame = normalise(pd.read_csv(SOURCE))
    existing = frame[frame["workload"].fillna("").str.contains("existing")]
    rng = np.random.default_rng(BOOTSTRAP_SEED)
    summary = build_rows(existing, rng)
    summary.to_csv(OUT_CSV, index=False)
    mismatches = int(existing["mismatches"].fillna(0).sum())
    runs = int(len(existing))
    OUT_MD.write_text(markdown(summary, runs, mismatches), encoding="utf-8")
    print(f"Wrote {OUT_CSV} ({len(summary)} rows)")
    print(f"Wrote {OUT_MD}")
    print(
        "small-epsilon pass: "
        f"{int(summary['small_epsilon_pass'].sum())}/12; "
        "large-epsilon equivalence pass: "
        f"{int(summary['large_epsilon_pass'].sum())}/12"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

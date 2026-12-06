#!/usr/bin/env python3
"""Aggregate the five-seed raw CSV into medians and IQRs.

Input:  results/results_five_seed.csv   (from results_to_csv.py)
Output: results/five_seed_summary.csv
"""
from __future__ import annotations

import sys
from pathlib import Path

import pandas as pd

DATASET_LABELS = {
    "uniform_1m": "uniform 1M",
    "uniform_10m": "uniform 10M",
    "wiki_1m": "wiki 1M",
    "wiki_10m": "wiki 10M",
}
DATASET_ORDER = {name: i for i, name in enumerate(DATASET_LABELS)}
METHOD_ORDER = {"array_lower_bound": 0, "pgm_bin": 1, "pgm_rec": 2}

NUMERIC = [
    "mean_ns_per_query",
    "build_ms",
    "index_bytes",
    "leaf_segments",
    "height",
    "mismatches",
    "seed",
]


def main(argv: list[str]) -> int:
    source = Path(argv[1] if len(argv) > 1 else "results/results_five_seed.csv")
    output = Path(argv[2] if len(argv) > 2 else "results/five_seed_summary.csv")
    if not source.is_file():
        print(f"missing input: {source}", file=sys.stderr)
        return 2

    frame = pd.read_csv(source)
    for column in NUMERIC:
        if column in frame:
            frame[column] = pd.to_numeric(frame[column], errors="coerce")

    frame["dataset_key"] = frame["dataset"].map(lambda p: Path(str(p)).stem)
    frame["dataset_label"] = frame["dataset_key"].map(DATASET_LABELS)
    frame["method"] = frame["method"].astype(str)
    if "workload" in frame:
        # Baseline rows in the older five-seed log have no workload field;
        # that matrix only contains the existing-key workload.
        frame["workload"] = frame["workload"].fillna("uniform_existing_rank")

    rows = []
    for (dataset_key, method, epsilon, workload), group in frame.groupby(
        ["dataset_key", "method", "epsilon_leaf", "workload"],
        dropna=False,
        sort=False,
    ):
        latency = group["mean_ns_per_query"].dropna()
        if latency.empty:
            continue
        q1 = latency.quantile(0.25)
        q3 = latency.quantile(0.75)
        build_ms = group["build_ms"].median()
        index_bytes = group["index_bytes"].median()
        leaf_segments = group["leaf_segments"].median()
        height = group["height"].max()
        rows.append(
            {
                "dataset": dataset_key,
                "dataset_label": DATASET_LABELS.get(dataset_key, dataset_key),
                "method": method,
                "workload": "" if pd.isna(workload) else str(workload),
                "epsilon_leaf": "" if pd.isna(epsilon) else int(epsilon),
                "epsilon_inner": (
                    ""
                    if group["epsilon_inner"].dropna().empty
                    else int(group["epsilon_inner"].dropna().iloc[0])
                ),
                "seeds": int(latency.size),
                "latency_median_ns": round(float(latency.median()), 3),
                "latency_q1_ns": round(float(q1), 3),
                "latency_q3_ns": round(float(q3), 3),
                "latency_iqr_ns": round(float(q3 - q1), 3),
                "build_ms_median": (
                    "" if pd.isna(build_ms) else round(float(build_ms), 3)
                ),
                "index_bytes_median": (
                    "" if pd.isna(index_bytes) else int(index_bytes)
                ),
                "leaf_segments_median": (
                    "" if pd.isna(leaf_segments) else int(leaf_segments)
                ),
                "height": "" if pd.isna(height) else int(height),
                "mismatches_total": int(group["mismatches"].fillna(0).sum()),
            }
        )

    summary = pd.DataFrame(rows)
    summary["_dataset_order"] = summary["dataset"].map(DATASET_ORDER).fillna(99)
    summary["_method_order"] = summary["method"].map(METHOD_ORDER).fillna(9)
    summary["_epsilon_order"] = pd.to_numeric(
        summary["epsilon_leaf"], errors="coerce"
    ).fillna(-1)
    summary = summary.sort_values(
        ["_dataset_order", "_method_order", "_epsilon_order"]
    ).drop(columns=["_dataset_order", "_method_order", "_epsilon_order"])

    output.parent.mkdir(parents=True, exist_ok=True)
    summary.to_csv(output, index=False)

    def number(value: object, width: int = 6) -> str:
        return f"{int(value):{width}d}" if value != "" else " " * (width - 1) + "-"

    def milliseconds(value: object) -> str:
        return f"{float(value):.1f} ms" if value != "" else "-"

    print(f"Wrote {len(summary)} groups to {output}")
    for dataset in summary["dataset_label"].drop_duplicates():
        block = summary[summary["dataset_label"] == dataset]
        print(f"\n{dataset}")
        for method in ["array_lower_bound", "pgm_bin", "pgm_rec"]:
            sub = block[block["method"] == method]
            for _, row in sub.iterrows():
                eps = row["epsilon_leaf"]
                label = "array" if method == "array_lower_bound" else f"{method} eps={eps}"
                workload = str(row["workload"])
                if workload.startswith("mixed"):
                    label += " [mixed]"
                elif workload:
                    label += " [existing]"
                print(
                    f"  {label:34s} n={row['seeds']} "
                    f"median={row['latency_median_ns']:8.2f} ns "
                    f"IQR={row['latency_iqr_ns']:6.2f} "
                    f"index={number(row['index_bytes_median'])} B "
                    f"segments={number(row['leaf_segments_median'], 5)} "
                    f"height={number(row['height'], 2)} "
                    f"build={milliseconds(row['build_ms_median'])}"
                )

    incomplete = summary[summary["seeds"] != 5]
    if not incomplete.empty:
        print("\nWARNING: groups without 5 seeds:", file=sys.stderr)
        print(
            incomplete[
                ["dataset", "method", "workload", "epsilon_leaf", "seeds"]
            ].to_string(),
            file=sys.stderr,
        )
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv))

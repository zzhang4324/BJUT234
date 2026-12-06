#!/usr/bin/env python3
"""Convert benchmark key=value logs into the project results CSV.

Usage:
    python scripts/results_to_csv.py results/results.csv results/*.log

The dataset SHA-256 is read from the sidecar JSON written by prepare_data.py.
Missing fields (for example build time of the plain-array baseline) are left
empty rather than invented.
"""
from __future__ import annotations

import csv
import json
import sys
from pathlib import Path

FIELDS = [
    "dataset",
    "dataset_sha256",
    "n",
    "method",
    "epsilon_leaf",
    "epsilon_inner",
    "workload",
    "seed",
    "queries",
    "build_ms",
    "index_bytes",
    "leaf_segments",
    "height",
    "mean_ns_per_query",
    "mismatches",
    "checksum",
]


def parse_line(line: str) -> dict[str, str] | None:
    if "=" not in line:
        return None
    row: dict[str, str] = {}
    for part in line.strip().split(","):
        if "=" in part:
            key, value = part.split("=", 1)
            row[key] = value
    return row if "method" in row else None


def dataset_sha256(dataset: str) -> str:
    sidecar = Path(dataset + ".json")
    if not sidecar.is_file():
        return ""
    try:
        with sidecar.open(encoding="utf-8") as handle:
            return json.load(handle).get("sha256", "")
    except (OSError, json.JSONDecodeError):
        return ""


def main(argv: list[str]) -> int:
    if len(argv) < 3:
        print(__doc__, file=sys.stderr)
        return 2

    out_path = Path(argv[1])
    logs = [Path(arg) for arg in argv[2:]]
    rows: list[dict[str, str]] = []

    for log in logs:
        with log.open(encoding="utf-8") as handle:
            for line in handle:
                parsed = parse_line(line)
                if parsed is None:
                    continue
                row = {field: parsed.get(field, "") for field in FIELDS}
                row["dataset_sha256"] = dataset_sha256(parsed.get("dataset", ""))
                row["source_log"] = log.name
                rows.append(row)

    out_path.parent.mkdir(parents=True, exist_ok=True)
    with out_path.open("w", newline="", encoding="utf-8") as handle:
        writer = csv.DictWriter(handle, fieldnames=FIELDS + ["source_log"])
        writer.writeheader()
        writer.writerows(rows)

    print(f"Wrote {len(rows)} rows to {out_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv))

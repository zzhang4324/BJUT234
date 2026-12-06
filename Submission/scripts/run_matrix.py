#!/usr/bin/env python3
"""Run the five-seed benchmark matrix, resuming from an existing raw log.

Datasets: uniform/wiki at 1M and 10M keys.
Methods: array baseline, PGM-BIN, PGM-REC.
Seeds: 1001..1005, 1,000,000 queries each, leaf epsilons 64..2048.

Runs are sequential on purpose: timing on a shared machine is not meaningful
when benchmark processes compete for cache and CPU.
"""
from __future__ import annotations

import subprocess
import sys
import time
from pathlib import Path

DATASETS = [
    "data/uniform_1m.bin",
    "data/uniform_10m.bin",
    "data/wiki_1m.bin",
    "data/wiki_10m.bin",
]
SEEDS = [1001, 1002, 1003, 1004, 1005]
EPSILONS = [64, 128, 256, 512, 1024, 2048]
QUERIES = 1_000_000
LOG = Path("results/five_seed_raw.log")
EXE_SUFFIX = ".exe" if sys.platform.startswith(("win", "cygwin")) else ""


def parse_key(line: str) -> tuple[str, str, str, str] | None:
    fields: dict[str, str] = {}
    for part in line.strip().split(","):
        if "=" in part:
            key, value = part.split("=", 1)
            fields[key] = value
    if "method" not in fields:
        return None
    return (
        fields.get("dataset", ""),
        fields.get("method", ""),
        fields.get("epsilon_leaf", ""),
        fields.get("seed", ""),
    )


def existing_runs() -> set[tuple[str, str, str, str]]:
    done: set[tuple[str, str, str, str]] = set()
    if not LOG.is_file():
        return done
    with LOG.open(encoding="utf-8") as handle:
        for line in handle:
            key = parse_key(line)
            if key is not None:
                done.add(key)
    return done


def main() -> int:
    build = Path("build")
    baseline_exe = build / f"bench_lower_bound{EXE_SUFFIX}"
    bin_exe = build / f"bench_pgm_bin{EXE_SUFFIX}"
    rec_exe = build / f"bench_pgm_rec{EXE_SUFFIX}"
    for exe in (baseline_exe, bin_exe, rec_exe):
        if not exe.is_file():
            print(f"missing executable: {exe}", file=sys.stderr)
            return 2

    done = existing_runs()
    if done:
        print(f"resuming: {len(done)} run(s) already in {LOG}")

    jobs: list[tuple[str, str, str, str, list[str]]] = []
    for dataset in DATASETS:
        for seed in SEEDS:
            jobs.append(
                (
                    dataset,
                    "array_lower_bound",
                    "",
                    str(seed),
                    [str(baseline_exe), dataset, str(QUERIES), str(seed)],
                )
            )
        for epsilon in EPSILONS:
            for seed in SEEDS:
                jobs.append(
                    (
                        dataset,
                        "pgm_bin",
                        str(epsilon),
                        str(seed),
                        [str(bin_exe), dataset, str(epsilon), str(QUERIES), str(seed)],
                    )
                )
                jobs.append(
                    (
                        dataset,
                        "pgm_rec",
                        str(epsilon),
                        str(seed),
                        [
                            str(rec_exe),
                            dataset,
                            str(epsilon),
                            "4",
                            str(QUERIES),
                            str(seed),
                        ],
                    )
                )

    LOG.parent.mkdir(parents=True, exist_ok=True)
    total = len(jobs)
    started = time.perf_counter()
    for index, (dataset, method, epsilon, seed, command) in enumerate(jobs, 1):
        key = (dataset, method, epsilon, seed)
        if key in done:
            continue
        begin = time.perf_counter()
        completed = subprocess.run(
            command, capture_output=True, text=True, timeout=1800
        )
        if completed.returncode != 0:
            print(
                f"FAILED [{index}/{total}] {dataset} {method} eps={epsilon} "
                f"seed={seed}\n{completed.stderr}",
                file=sys.stderr,
            )
            return 1
        line = completed.stdout.strip()
        with LOG.open("a", encoding="utf-8") as handle:
            handle.write(line + "\n")
        elapsed = time.perf_counter() - begin
        print(
            f"[{index}/{total}] {Path(dataset).stem} {method} eps={epsilon} "
            f"seed={seed} {elapsed:.2f}s",
            flush=True,
        )

    print(f"done: {len(jobs)} jobs in {time.perf_counter() - started:.1f}s")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

#!/usr/bin/env python3
"""Run the extension workload matrix, resuming from an existing raw log.

Extension scope:
  * lognormal 1M/10M: existing-key and 50/50 mixed workloads;
  * uniform/wiki 1M/10M: 50/50 mixed workload (existing results already exist
    in the five-seed matrix).

Each job uses 1M queries and five seeds; runs are sequential.
"""
from __future__ import annotations

import subprocess
import sys
import time
from pathlib import Path

SEEDS = [1001, 1002, 1003, 1004, 1005]
EPSILONS = [64, 128, 256, 512, 1024, 2048]
QUERIES = 1_000_000
LOG = Path("results/extension_raw.log")
EXE_SUFFIX = ".exe" if sys.platform.startswith(("win", "cygwin")) else ""


def datasets_and_workloads() -> list[tuple[str, str]]:
    pairs = [
        ("data/lognormal_1m.bin", "existing"),
        ("data/lognormal_1m.bin", "mixed"),
        ("data/lognormal_10m.bin", "existing"),
        ("data/lognormal_10m.bin", "mixed"),
        ("data/uniform_1m.bin", "mixed"),
        ("data/uniform_10m.bin", "mixed"),
        ("data/wiki_1m.bin", "mixed"),
        ("data/wiki_10m.bin", "mixed"),
    ]
    return pairs


def parse_key(line: str) -> tuple[str, str, str, str, str] | None:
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
        fields.get("workload", ""),
    )


def existing_runs() -> set[tuple[str, str, str, str, str]]:
    done: set[tuple[str, str, str, str, str]] = set()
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

    jobs: list[tuple[str, str, str, str, str, list[str]]] = []
    for dataset, workload in datasets_and_workloads():
        for seed in SEEDS:
            jobs.append(
                (
                    dataset,
                    "array_lower_bound",
                    "",
                    str(seed),
                    workload,
                    [
                        str(baseline_exe),
                        dataset,
                        str(QUERIES),
                        str(seed),
                        workload,
                    ],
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
                        workload,
                        [
                            str(bin_exe),
                            dataset,
                            str(epsilon),
                            str(QUERIES),
                            str(seed),
                            workload,
                        ],
                    )
                )
                jobs.append(
                    (
                        dataset,
                        "pgm_rec",
                        str(epsilon),
                        str(seed),
                        workload,
                        [
                            str(rec_exe),
                            dataset,
                            str(epsilon),
                            "4",
                            str(QUERIES),
                            str(seed),
                            workload,
                        ],
                    )
                )

    LOG.parent.mkdir(parents=True, exist_ok=True)
    total = len(jobs)
    started = time.perf_counter()
    for index, (dataset, method, epsilon, seed, workload, command) in enumerate(
        jobs, 1
    ):
        key = (dataset, method, epsilon, seed, workload)
        if key in done:
            continue
        begin = time.perf_counter()
        completed = subprocess.run(
            command, capture_output=True, text=True, timeout=1800
        )
        if completed.returncode != 0:
            print(
                f"FAILED [{index}/{total}] {Path(dataset).stem} {method} "
                f"eps={epsilon} seed={seed} workload={workload}\n"
                f"{completed.stderr}",
                file=sys.stderr,
            )
            return 1
        line = completed.stdout.strip()
        with LOG.open("a", encoding="utf-8") as handle:
            handle.write(line + "\n")
        elapsed = time.perf_counter() - begin
        print(
            f"[{index}/{total}] {Path(dataset).stem} {method} "
            f"eps={epsilon} seed={seed} workload={workload} {elapsed:.2f}s",
            flush=True,
        )

    print(f"done: {len(jobs)} jobs in {time.perf_counter() - started:.1f}s")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

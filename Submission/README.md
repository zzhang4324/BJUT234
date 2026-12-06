# Reproducing the Static PGM-index (Track 2)

Independent reimplementation and partial replication of:

> P. Ferragina and G. Vinciguerra, **The PGM-index: a fully-dynamic compressed
> learned index with provable worst-case bounds**, *PVLDB* 13(8), 1162–1175, 2020.
> DOI [10.14778/3389133.3389135](https://doi.org/10.14778/3389133.3389135)

Scope: static, in-memory, single-threaded PGM-index. We study a subset of the
Figure 4 routing experiment (PGM-BIN vs. PGM-REC) at matched leaf epsilon and
add full-array binary search as a floor baseline. We do not implement PGM-CSS,
dynamic updates, compression, or autotuning; the author replay and original
Web logs were not obtained. We do not claim the original nanosecond figures on
substitute data or a Figure 4 conclusion-level pass.

## Status

- [x] Deterministic key-file loader and validation
- [x] Ground-truth `lower_bound` contract and boundary tests
- [x] Deterministic existing-key query generator
- [x] Full-array baseline timing harness
- [x] Leaf bounded PLA (streaming convex-hull construction)
- [x] PGM-BIN routing with duplicate/gap/boundary validation
- [x] PGM-REC routing with recursive levels and boundary validation
- [x] DP oracle for minimum segment count on small instances
- [x] Timing harnesses for the array baseline, PGM-BIN and PGM-REC
- [x] SOSD real-data sample (decompressed MD5 verified)
- [x] Five-seed matrix: 1M/10M keys, uniform + wiki, six leaf epsilons
- [x] Figure 4-style space–latency and latency-vs-epsilon figures
- [x] Lognormal keys and 50/50 mixed hit/miss workload extension
- [x] Final report draft in Word (group-specific placeholders remain)
- [x] Phase II review response: matched-ε primary analysis, corrected the
  ε-sweep section (old §6.3, now §6.4) / closest-pair wording / slide 9,
  preregistered pass criteria
- [x] Phase II ledger set: plan, preregistration, provenance, coverage, claims
- [ ] PGM-CSS routing (blocked: no author implementation in the snapshot)
- [ ] Faithful author Figure 4 replay (blocked: original data/driver/SHA)
- [ ] Confirmatory panel: 10 paired seeds × 3 warmed batches
- [ ] Complete group information, repository/video links and export PDF
- [ ] Record the video and publish the repository

The static BIN/REC implementation, correctness suite, five-seed diagnostic
matrix, matched-ε re-analysis and report draft are complete. The review
proposal's original-condition replay, PGM-CSS and 10-seed × 3-batch panel are
not: they are recorded as blocked/unexecuted in `docs/phase2-plan.md`. What
remains for the course is group-specific information, the public deliverables
and the PDF/video export.

## Phase II revision (review proposal)

The review proposal (`检查提案.docx`, 2026-12-05) changed the primary comparison
from "best tuned configuration per method" to **matched leaf epsilon**, and asked
for preregistered pass criteria and provenance/coverage ledgers. This revision
applies those changes:

- `results/matched_epsilon.csv` / `results/matched_epsilon_summary.md`:
  matched-ε medians, paired seed-block bootstrap intervals, and the
  small-/large-ε rule outcomes. Existing data: **0/12** small-ε cells pass the
  upper-bound-<1 rule; **3/12** large-ε cells pass the ≤1.10 equivalence rule.
- Corrected: wiki 10M / ε=64 REC is **1.0 ns slower** (154.6 vs 153.6), not
  faster; the smallest best-to-best gap is **uniform 1M (0.4 ns: 62.8 vs
  63.2)**, not wiki 10M. Report §6.1–6.8 and slide 9 now say this.
- Ledgers: `docs/phase2-plan.md`, `docs/preregistration.md`,
  `docs/materials-ledger.md`, `docs/coverage-ledger.md`,
  `docs/claim-ledger.csv`, `docs/author-request.md`.
- Status: partial/inconclusive. No faithful replay, no PGM-CSS, no original
  Web-log corpus, no 10-seed × 3-batch panel. The Figure 4 conclusion-level
  pass is **not** claimed.

## Requirements

- C++17 compiler with `__int128` support (GCC or Clang; the current PLA uses
  `__int128`, so MSVC is not supported)
- CMake 3.16+
- Python 3.10+ for data preparation (standard library only)
- Python packages for analysis, figures and the report:
  `pip install -r requirements.txt` (`pandas`, `numpy`, `matplotlib`,
  `python-docx`)

On Windows, the recommended setup is **MSYS2 UCRT64**:

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc \
  mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja make git
```

Run all build commands from the “MSYS2 UCRT64” shell.

## Build and test

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

If Ninja is unavailable, omit `-G Ninja`.

The tests cover empty arrays, single elements, duplicate runs, gaps, the first
and last integer, `UINT64_MAX`, random arrays compared against
`std::lower_bound`, malformed key files, and query-trace determinism.

## Data

The key file format is little endian:

| bytes | content |
|---|---|
| `0..7` | `uint64` record count `N` |
| `8..` | `N` sorted `uint64` keys, no padding |

Generate a synthetic smoke dataset (100k uniform keys, seed 555):

```bash
python scripts/prepare_data.py synthetic \
  --distribution uniform --n 100000 --seed 555 --out data/uniform_100k.bin
```

Lognormal inputs:

```bash
python scripts/prepare_data.py synthetic \
  --distribution lognormal --n 1000000 --seed 555 --out data/lognormal_1m.bin
python scripts/prepare_data.py synthetic \
  --distribution lognormal --n 10000000 --seed 555 --out data/lognormal_10m.bin
```

For SOSD `wiki_ts_200M_uint64`, download and verify the file as described in
`results/sosd_data.md` (decompressed MD5
`4f1402b1c476d67f77d2da4955432f7d`), then:

```bash
python scripts/prepare_data.py sample \
  --input data/raw/wiki_ts_200M_uint64 --bits 64 --n 1000000 --out data/wiki_1m.bin
python scripts/prepare_data.py sample \
  --input data/raw/wiki_ts_200M_uint64 --bits 64 --n 10000000 --out data/wiki_10m.bin
```

The raw 1.5 GB file and generated samples are not committed. The fixed-rank
sampling rule, checksums and duplicate statistics are recorded in
`results/sosd_data.md`.

## Benchmarks

```bash
# Full-array baseline
./build/bench_lower_bound data/uniform_100k.bin 1000000 1001

# PGM-BIN with a leaf epsilon of 64
./build/bench_pgm_bin data/uniform_100k.bin 64 1000000 1001

# PGM-REC with leaf / recursive epsilons 64 / 4
./build/bench_pgm_rec data/uniform_100k.bin 64 4 1000000 1001

# 50/50 hits and verified misses (optional last argument)
./build/bench_pgm_bin data/wiki_10m.bin 64 1000000 1001 mixed
```

Both harnesses load the keys and materialise the query trace first, verify
every result against the full-array contract, then warm up and time one batch.
They print `mean_ns_per_query`, a checksum, and (for PGM-BIN) build time, index
bytes and segment count. Index construction and query generation are never
inside the timed region.

The full experiment pipeline is reproducible:

```bash
python scripts/run_matrix.py          # resumable 5-seed matrix
python scripts/results_to_csv.py \
  results/results_five_seed.csv results/five_seed_raw.log
python scripts/analyze_results.py     # medians and IQRs
python scripts/matched_epsilon.py     # matched-epsilon primary analysis
python scripts/plot_results.py        # three report figures
python scripts/capture_environment.py # results/environment.txt

# Extension: lognormal keys and 50/50 mixed workload
python scripts/run_extension.py
python scripts/results_to_csv.py \
  results/results_extension.csv results/extension_raw.log
python scripts/analyze_results.py \
  results/results_extension.csv results/extension_summary.csv
python scripts/plot_extension.py
```

## Five-seed results

Seeds 1001–1005, 1M queries per condition, median latency with IQR. `uniform`
is synthetic 48-bit data; `wiki` is the fixed-rank SOSD sample. Full matrix and
per-seed runs: `results/five_seed_summary.csv`, `results/results_five_seed.csv`.
The table is the **secondary tuned-optima view** (each method may pick a
different ε); the primary matched-ε analysis is in
`results/matched_epsilon.csv`.

| dataset | n | array ns | best PGM-BIN | BIN index | best PGM-REC | BIN speedup |
|---|---:|---:|---|---:|---|---:|
| uniform | 1M | 94.4 | 62.8 (ε=64) | 1.5 KiB | 63.2 (ε=64) | 1.50× |
| uniform | 10M | 196.1 | 125.5 (ε=64) | 15.8 KiB | 132.0 (ε=128) | 1.56× |
| wiki | 1M | 96.5 | 76.6 (ε=256) | 1.0 KiB | 85.5 (ε=64) | 1.26× |
| wiki | 10M | 204.4 | 153.6 (ε=64) | 91.1 KiB | 154.6 (ε=64) | 1.33× |

Figures:

- `results/fig4_space_latency.png` — Figure 4-style space–latency trade-off,
  four datasets, BIN vs REC, IQR bars, array baseline.
- `results/fig_latency_vs_epsilon.png` — latency across the six leaf epsilons.
- `results/fig_build_segments.png` — segment count and single-threaded build
  time across the epsilon sweep.

Observations:

- PGM-BIN reduces median lookup latency by 20.5–36% relative to full-array
  binary search on the four main datasets. Its best leaf epsilon is usually
  64; wiki 1M is the exception, where 256 is marginally better.
- The primary matched-ε comparison does not establish a REC advantage. The
  smallest best-to-best gap is uniform 1M (0.4 ns: 62.8 vs 63.2), not wiki 10M;
  at wiki 10M / ε=64 REC is 1.0 ns **slower** (154.6 vs 153.6). At uniform 10M
  / ε=128 REC is 7.0 ns faster (132.0 vs 139.0), but its paired 95% upper bound
  is 1.003, so it does not pass the preregistered upper-bound-<1 rule. Across
  the 12 small-ε cells, 0 pass; across the 12 large-ε cells, 3 meet the ≤1.10
  practical-equivalence rule. Under mixed workloads REC is about 0.5 ns lower
  than BIN on uniform, well inside the IQR. Scale is a hypothesis for the
  difference, not a demonstrated cause.
- Index space is 1–91 KiB, four to five orders of magnitude below the key
  array; 10M-key builds take 173–335 ms single-threaded.
- Caveats: one machine and compiler, a fixed-rank substitute sample, and only
  key-only arrays. The original paper uses 715M Web-log keys, where the leaf
  routing table is much larger. These results are a partial conceptual
  replication, not a reconstruction of the original numbers.

## Extension workload

Five seeds, 1M queries per condition. Lognormal keys use the generator's
default `mu=20, sigma=1`; the mixed workload is exactly 50/50 hits and verified
misses, with misses placed in gaps inside the key range. Full data:
`results/extension_summary.csv`, `results/results_extension.csv`.

| dataset | workload | array ns | best PGM-BIN | best PGM-REC |
|---|---|---:|---|---|
| lognormal 1M | existing | 94.2 | 68.5 (ε=64) | 75.9 (ε=64) |
| lognormal 1M | mixed | 93.8 | 65.9 (ε=64) | 73.2 (ε=64) |
| lognormal 10M | existing | 199.4 | 125.3 (ε=64) | 133.2 (ε=64) |
| lognormal 10M | mixed | 201.7 | 130.0 (ε=64) | 137.2 (ε=64) |
| uniform 1M | mixed | 94.7 | 64.1 (ε=64) | 63.5 (ε=64) |
| uniform 10M | mixed | 201.0 | 131.0 (ε=64) | 130.5 (ε=128) |
| wiki 1M | mixed | 94.1 | 75.9 (ε=256) | 83.3 (ε=64) |
| wiki 10M | mixed | 200.5 | 154.3 (ε=64) | 155.2 (ε=64) |

Figures: `results/fig_lognormal_latency.png` and
`results/fig_mixed_workload.png`.

Observations:

- Lognormal keys behave like the other datasets: PGM-BIN is 27–37% faster than
  full-array binary search; PGM-REC is slower on every lognormal condition.
- Switching from existing keys to 50/50 mixed queries changes median latency by
  only a few percent for the array baseline and for both PGM variants. The
  ranking of methods is unchanged.
- PGM-REC is within noise of PGM-BIN at uniform 1M/10M under mixed queries, but
  the differences (about 0.5 ns) are well inside the IQR. There is still no
  case where recursion gives a clear, repeatable win at 1M–10M keys.
- An earlier version drew misses uniformly from the 64-bit universe; almost all
  landed above the maximum key and followed one predictable binary-search path,
  making mixed look artificially faster. The final generator prefers in-range
  gaps and verifies every miss, so the baseline stays within about 3% of the
  existing-key workload.

## Report

The final report source is `report/PGM_Index_Track2_Report.docx`. It is built
from the experiment summaries by `scripts/build_report.py`, so the tables and
figures match the CSV artifacts. Before submission:

1. Fill the yellow-highlighted placeholders (group names/majors, contribution
   percentages, course code, repository URL, video link).
2. Open the document in Word and update the table of contents
   (right-click → Update Field, or select all and press F9).
3. Save/export as `BJUT234-report.pdf` (or `<group-id>-report.pdf`). On Windows
   with Word installed, the helper script updates fields and exports:
   `powershell -ExecutionPolicy Bypass -File scripts/export_report_pdf.ps1 -GroupId <group-id>`.

The document contains the title page, group information, abstract, nine
sections, references, deliverable links, reproduction commands, the full
five-seed matrix and a submission checklist.

## Implementation notes

- The leaf builder uses a streaming convex-hull construction with exact
  `__int128` slope/cross-product comparisons, so it requires GCC or Clang.
- Duplicate runs are collapsed to their first rank, matching `lower_bound`.
  A virtual point is inserted at the end of a gap, using the run's last rank;
  a final virtual point maps values above the maximum key to `n`.
- Mixed queries are exactly 50/50 hits and verified misses. Misses prefer an
  in-range gap next to a random existing key, with a random 64-bit fallback
  only when the whole range is densely occupied. This avoids the artefact
  where every miss is larger than the maximum key and follows one predictable
  binary-search path.
- The lookup window is `[pred - epsilon, pred + epsilon + 2)`, and `pred` is
  capped at the next segment's `intercept` (or `n` for the last segment). The
  extra slack and the cap cover gaps, duplicate runs and integer rounding;
  this is deliberately wider than the paper's theoretical `±epsilon` window.
- The author's reference construction clamps the lower PLA constraint at rank
  0 (`max(0, rank - epsilon)`). That excludes feasible lines which predict
  `-epsilon` at rank 0 and can add a segment. Our construction keeps signed
  lower bounds, stores a signed intercept, and clamps the *lookup* prediction
  to 0. The DP oracle confirms the minimum segment count on the tested small
  instances where the clamped version is suboptimal.
- Building is single-threaded and uses one pass per level (no OpenMP).

## Layout

```
include/pgm/       public headers (loader, truth contract, query generator)
src/               implementations
tests/             correctness tests (run with ctest)
bench/             timing harnesses
scripts/           data preparation
data/              generated key files (git-ignored) and data README
results/           curated CSV, plots and environment notes
docs/              plan and deliverable checklist
presentation/      slide deck, speaker script and build scripts
requirements.txt   Python packages for analysis, figures, report and slides
```

## Ground rules

1. The index implementation is our own. The authors’ Apache-2.0 reference
   implementation is used only for semantics and as an optional, separately
   labelled benchmark; it is never part of our measured “our implementation”
   configuration.
2. Correctness precedes timing. Any configuration with a mismatch against the
   ground-truth contract is not timed.
3. Reported slowdowns and regressions are results, not failures.
4. Results on synthetic or sampled data are labelled *substitute data / partial
   conceptual replication*, never as the original Web-log experiment.

## Reference

P. Ferragina, G. Vinciguerra. The PGM-index: a fully-dynamic compressed learned
index with provable worst-case bounds. PVLDB 13(8), 2020.

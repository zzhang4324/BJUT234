# PGM-index Track 2 — Submission package

打包日期：2026-12-05。对应课程 Track 2（研究论文复现）。
本目录是可提交的技术包：源码、正确性测试、实验脚本、全部 curated 结果、
Word/PDF 报告、PPT/讲稿，以及 Phase II 评审响应台账。

> **提交前仍需人工完成**：公开仓库 URL、视频链接。
> 组员姓名/学号、专业、贡献比例、课程、任课教师、组名已填；最终 PDF 已导出为
> `report/BJUT234-report.pdf`（同时保留 `report/XXXX-report.pdf` 副本）。
> 视频本身不在包内，见 `SUBMISSION_CHECKLIST.md`。

## 目录

```
Submission/
  README_SUBMISSION.md     本文件
  SUBMISSION_CHECKLIST.md  提交前检查表（含所有待填项）
  MANIFEST.sha256          本包全部文件的 SHA-256
  README.md                项目 README（结构、依赖、复现）
  CMakeLists.txt           C++17 构建
  include/ src/ tests/ bench/   实现、测试、benchmark
  scripts/                 数据准备、矩阵运行、分析、绘图、环境记录
  results/                 raw 日志、per-run CSV、汇总 CSV、图、matched-ε、环境/构建/测试日志
  docs/                    Phase II 计划、事前登记、材料/覆盖/主张台账
  report/                  Word 报告 + BJUT234-report.pdf（及 XXXX-report.pdf 副本）
  presentation/            PPTX、PDF、讲稿 DOCX/PDF/MD 及图表
  data/                    数据说明、sidecar JSON；不包含大 .bin 文件
```

## 已包含

- **源码（30%）**：自写静态 PGM-index（PLA、PGM-BIN、PGM-REC）、5 个测试二进制、
  3 个 benchmark、数据/矩阵/绘图/分析脚本。
- **报告（50%）**：`report/PGM_Index_Track2_Report.docx` 和
  `report/BJUT234-report.pdf`（组员姓名/学号、专业、贡献比例、课程、任课教师、组名已填；仓库/视频链接仍待填）。
- **演示（20% 的素材）**：`presentation/` 下的 12 页 PPT、PDF 和逐页讲稿；
  视频需自行录制并填入链接。
- **结果**：5-seed 主矩阵、extension 矩阵、smoke、6 张结果图、matched-ε 分析、
  逐 seed 原始日志与 CSV、数据集 sidecar、构建/CTest/环境日志。
- **评审响应**：`docs/phase2-plan.md`、`preregistration.md`、`materials-ledger.md`、
  `coverage-ledger.md`、`claim-ledger.csv`、`author-request.md`。

## 不包含 / 仍受阻

- `data/*.bin` 和 `data/raw/wiki_ts_200M_uint64`：体积约 1.9 GB，按 `data/README.md`
  重新生成或下载；sidecar JSON 保留了 SHA-256、计数和采样规则。
- **视频文件和链接**：无法由脚本生成。
- **PGM-CSS、作者 Figure 4 faithful replay、10 seeds × 3 batches 确认性面板**：
  按检查提案标为 BLOCKED/未执行；报告不声称 Figure 4 结论级复现。
- 仓库 URL、视频链接：报告中仍待填；组员姓名/学号、专业、贡献比例、课程、任课教师、组名已填。

## 复现

在 `Submission/` 根目录：

```bash
# 1. 生成数据（或从原仓库/网盘放入 data/）
python scripts/prepare_data.py synthetic --distribution uniform \
  --n 1000000 --seed 555 --out data/uniform_1m.bin
# wiki 数据下载与 MD5 校验见 results/sosd_data.md

# 2. 构建与测试
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure

# 3. 重跑主矩阵与匹配 ε 分析
python scripts/run_matrix.py
python scripts/results_to_csv.py results/results_five_seed.csv results/five_seed_raw.log
python scripts/analyze_results.py
python scripts/matched_epsilon.py
python scripts/plot_results.py

# 4. 扩展矩阵
python scripts/run_extension.py
python scripts/results_to_csv.py results/results_extension.csv results/extension_raw.log
python scripts/analyze_results.py results/results_extension.csv results/extension_summary.csv
python scripts/plot_extension.py

# 5. 环境与报告
python scripts/capture_environment.py
powershell -ExecutionPolicy Bypass -File scripts/export_report_pdf.ps1 -GroupId <组号>
```

## 结果口径提醒

- **主比较是 matched leaf ε**；tuned optima 只是 secondary，不是 routing-only 证据。
- 现有 5 seeds × 1 batch 只是 preliminary diagnostic：12 个小 ε 格 **0/12** 通过
  REC/BIN 上界 <1；12 个大 ε 格 **3/12** 通过 ≤1.10 等效规则。
- 最小 best-to-best 差距是 uniform 1M 的 0.4 ns（62.8 vs 63.2），不是 wiki 10M。
- wiki 10M / ε=64 的 REC 是 1.0 ns **更慢**（154.6 vs 153.6）。
- 不得把替代数据结果写成原始 715M Web-log 实验，也不得声称 CSS 空间结论。

## 校验

`MANIFEST.sha256` 覆盖本包除自身外的所有文件。可在 `Submission/` 下用
`sha256sum -c MANIFEST.sha256`（Git Bash）或 PowerShell 的 `Get-FileHash` 校验。
`results/SHA256SUMS` 另含结果目录的独立校验和。

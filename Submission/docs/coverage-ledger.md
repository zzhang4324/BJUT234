# 全篇覆盖台账（Full-paper coverage ledger）

> 对应《检查提案》§5 Table 5。状态取值：已实现 / 部分 / 未开始 / 受阻。
> “通过”只表示本条验收目标完成，不表示整篇通过。最后更新：2026-12-05。

## 1. 覆盖表

| 论文条目 | 工作与验收目标 | 仓库证据 | 状态 |
|---|---|---|---|
| §2；Figs. 1–2；Table 1 | 手工与代码走通示例 lookup；对排序 oracle 验证 rank、membership、predecessor、range 端点；把每条 RAM/I/O 界映射到其假设（block size、fanout、output size）；有限输入测试不能证明界 | `include/pgm/pla.hpp`、`pgm_bin.hpp`、`pgm_rec.hpp`；`tests/test_pla.cpp`、`test_pgm_rec.cpp`、`test_pla_oracle.cpp`；报告 §2–4 | 部分：静态 rank/lower_bound 已实现并验证；predecessor/range 与形式化界未写测试 |
| §7.1；Fig. 3；Table 2 | 实现 FITing-Tree shrinking-cone fitter；与 optimal PLA 比叶段数；在 Web logs、Longitude (~166M)、IoT (~26M) 上画 m/n vs ε；覆盖六组 1B-key 合成设置（uniform u=2²²/2³²；Zipf s=1/2；lognormal σ=0.5/1）；按论文 ε 网格；检查逐格下降而不只是最大值 | 无 FITing-Tree 实现；仅 uniform/lognormal/wiki 1M–10M | **未开始**；Longitude/IoT 未下载 |
| §7.2；Figs. 4–5 | 注册的 Fig. 4 检验之外，比较 standalone CSS-tree、B+ tree、two-stage RMI；保留 tuning、page size、RMI model 数、build time、error、byte 定义；区分 Fig. 4 的 CSS over segment starts 与 Fig. 5 的 CSS over data；341 MiB vs ~4 MiB 只作参考例 | BIN/REC × 6 ε × 4 数据集 × 5 seeds；`results/matched_epsilon.csv`；报告 §6 | 部分：BIN/REC 有 diagnostic；**CSS、B+、RMI、Fig. 5 未开始**；原始条件重放受阻；空间 vs CSS 受阻 |
| §3, §7.3；Fig. 6 | 实现 logarithmic merges、insertions、tombstone deletes；1B unique 8-byte keys（uniform），8-byte values，10M ops，ε=64；query fraction 0–1 步长 0.1，剩余均分 insert/delete；匹配目标选择、bulk load、B+ page 128/256/512/1024 B；对 ordered map 验证；记录 512 B 下 80%/90% reads 的异常 | 无动态实现 | **未开始**（Phase I 原计划即排除） |
| §4, §7.4；Fig. 7；Tables 3–4 | 实现 slope sharing 与 succinct intercept storage；分别比较 distinct slopes、slope-only bytes、full-index bytes；含解码时间并逐结果验证；检查 Longitude 在高 ε 可能丢空间；Table 4 full-index saving 35.5–52.2%，不是 slope-only 最大值 | 无压缩实现 | **未开始** |
| §5；§8 boundary | 恢复 variable per-key error budget 与概率传播；检查 expected-cost 论证及假设；§8 明确把实现和实验留给未来：skewed-query 实现是新扩展，不是缺失的原图 | 无 | **未开始**；仅作理论阅读 |
| §6, §7.5；budget cases | 实现 space cap 下 min-time、time cap 下 min-space；重放四案例：Web logs 1 MiB、Longitude 32 KiB、IoT 500 ns、Web logs 800 ns；记录选定 ε、bytes、latency、tol、iterations、tuning time；与同机 grid search 比较；新测量 batch 验证选中设置 | 无 autotuning 实现；`bench/` 只有固定 ε 运行 | **未开始** |
| 原文负例 | 保留作者报告的负例/例外，不选择性删除 | 报告 §6.8；`docs/claim-ledger.csv` | 部分：已知例外已登记；尚缺原文全部负例清单 |

## 2. 方法 × 矩阵完成度

| 方法 | leaf ε 64–2048 | 1M/10M | 原始数据 | 状态 |
|---|---|---|---|---|
| full-array lower_bound | — | 有 | — | 已实现（基线） |
| PGM-BIN（自研） | 6/6 | 有 | 替代数据 | 已实现 |
| PGM-REC（自研） | 6/6 | 有 | 替代数据 | 已实现 |
| PGM-CSS（自研） | 0/6 | 无 | — | **未开始 / 受阻** |
| 作者版 replay | 0/6 | 无 | — | **受阻** |

完整 3 × 6 矩阵未满足；按提案，这最多只能算 partial replication。

## 3. 整篇验收判断

- 原始条件可追溯：**否**（受阻）。
- 全部必做项完成：**否**。
- 各主张按事前登记规则一致：**否**（小 ε 0/12、大 ε 3/12 通过；CSS 受阻）。
- 另一人从原始记录独立重画图表：**否**（尚未指定复核人）。

因此 **不能签署“整篇结论复现成功”**。当前结论：静态 BIN/REC 的 diagnostic 部分复现 + 明确受阻清单。

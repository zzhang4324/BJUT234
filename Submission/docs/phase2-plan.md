# Phase II 修订执行计划（依据《检查提案》）

> 制定日期：2026-12-05。对应 `检查提案.docx`（Phase II proposal）。
> 本文件是修订工作的总入口；课程交付清单仍见 `docs/track2-checklist.md`。

## 0. 结论先行

- 现有 Phase I 结果是 **替代数据上的部分概念复现**，不是 Figure 4 复现。
- 主比较改为 **同叶层 ε（matched leaf ε）**；按 ε 分别调优后的最优点只作次要比对，不能当作 routing-only 证据。
- 原文条件重放（faithful replay）、PGM-CSS、715M Web logs、10 seeds × 3 batches 均未完成。因此当前状态是 **partial / inconclusive**，不签署“整篇结论复现成功”。
- 已按提案修正：报告 ε-sweep 小节（原 §6.3，现 §6.4）的 wiki 10M 方向、最近差距措辞、Slide 9，并新增 matched-ε 分析。

## 1. 两条配置（永不混合）

| 配置 | 定义 | 当前状态 |
|---|---|---|
| Faithful replay（原始条件重放） | 作者 2020 配置：715M Web logs、8 B key + 128 B payload、PGM-BIN/CSS/REC、leaf ε 64–2048、rec ε=4、CSS B=8、10M queries、Xeon Gold / 192 GiB | **BLOCKED**：缺原始 Web logs、2020 历史提交、Figure 4 驱动（含 CSS）、原始点、可比主机 |
| Diagnostic（一次性诊断） | 自研静态实现；替代数据（uniform / lognormal / SOSD wiki 固定秩采样）；1M–10M keys；key-only；BIN/REC + 全数组基线 | 已有 5 seeds × 1 batch 数据；可作机制诊断，不可作 Figure 4 结论 |

规则：

1. 正文先报告 faithful replay 的状态；diagnostic 结果单独列节。
2. 不把两套实现、两种数据或两种调优口径拼成一张 headline 图。
3. 替代数据结果一律标注 “substitute data / partial conceptual replication”。
4. “scale” 只是解释差异的假设，不是已证明的原因；只有单独操纵路由表大小、布局、payload 和缓存因素后才能称为原因。

## 2. 研究问题（修订版）

- **RQ1 · 解释差异**：把“比较口径不同”与“路由表大小、布局、实现、计时”分开；scale 是假设而非已证原因。
- **RQ2 · 复现发表排序**：先重放作者 Figure 4 条件；再用独立代码复现“小 ε 优势、大 ε 收敛”。仅答案正确不构成性能主张的通过。
- **RQ3 · 覆盖全篇**：把每个图、表、调参案例映射到实现/推导、依据和验收记录；任一前置项受阻则不能算全篇通过。

## 3. 原始材料取得决定

- 2026-12-05：建立取得请求模板（`docs/author-request.md`），由实验负责人通过作者项目主页/仓库 issue 发送，保存日期、渠道、请求与答复。
- 请求内容：原始数据/访问说明、预处理、2020 年实验的历史 Git SHA、Figure 4 驱动（含 CSS）、编译 flags、原始作图点、已知勘误。
- 若 2026-12-19 前无答复：diagnostic 分支继续；faithful replay 与“原始条件测试”标 **BLOCKED**。
- 现有 `c6fcf3d34e55` 打包快照只作比较候选，不能证明 2020 配置；作者当前仓库不含 CSS 实现。
- 若数据受限：请求受控运行或签署 manifest；不得公开未获准分发的日志。

## 4. 事前登记的比较与通过标准

完整口径见 `docs/preregistration.md`。摘要：

1. **主比较**：固定同一 leaf ε，比较 BIN / CSS / REC；每个 ε 单独成列。
2. **小 ε（64, 128, 256）**：REC/BIN 的配对 95% 上界 < 1；REC vs CSS 要求中位延迟更低、配对支持、且同一字节口径下索引不更大。
3. **大 ε（512, 1024, 2048）**：固定 ε 下最大/最小延迟比的配对 95% 上界 ≤ 1.10。IQR 重叠不构成等效。
4. **正确性**：所有计时查询对独立 `lower_bound` 零 mismatch；缺键、重复首元素、边界、终止哨兵分别验证；不得全数组回退。
5. **完整性**：3 × 6 矩阵必须齐全；缺方法或替代数据最多只能算 partial replication。

## 5. 执行顺序与当前状态

### A. 重建当前 baseline（已执行）

- [x] 标记 Track 2 源与结果文件；保留原始 CSV / 图 / sidecar。
- [x] 从逐 seed 值重算报告首页三行比较（见 `results/matched_epsilon_summary.md`）。
- [x] 修正报告 ε-sweep 小节（原 §6.3，现 §6.4）：wiki 10M / ε=64 的 REC 是 1.0 ns **更慢**，不是更快。
- [x] 修正“最近差距”措辞：最小 best-to-best 差距是 uniform 1M 的 0.4 ns（62.8 vs 63.2），不是 wiki 10M。
- [x] 修正 Slide 9 与讲稿。
- [x] 新增 matched-ε 主比较表与附录矩阵（`results/matched_epsilon.csv`）。

### B. 先重放作者实验（BLOCKED）

- [ ] 取得并原样运行作者驱动；保存 upstream commit、配置、命令、build log、结果。
- [ ] Figure 4 原图与重放图并排展示；重建代码/替代主机必须显式标注。
- [ ] 不得把现代库运行称作“历史精确重放”。

### C. 换入自研索引（部分完成）

- [x] BIN、REC 在同一 leaf 模型下运行；每个 build 内校验叶段一致。
- [ ] PGM-CSS：作者当前快照无该实现，自研 CSS 尚未完成 → **BLOCKED**。
- [ ] 与作者 build 对照：各层段数、序列化大小、子节点选择、模型精度、gap/重复/哨兵、窗口端点、payload 访问。
- [ ] 团队 signed-bound 改动保留在独立分支/提交说明中。

### D. 可重复性量化（未执行）

- [ ] 10 个独立配对 seed；每 seed 3 个 warmed batch；每 batch 10M queries per method。
- [ ] 平衡执行顺序；同一主机、数据、lookup contract。
- [ ] batch 统计 = elapsed lookup time / query count；先在 seed 内合并 batch，再对 seed block 做配对 bootstrap；所有方法一起保留。
- [ ] 对声明对比计算同时 95% 界；不得把百万条相关请求当独立重复。
- [ ] 归档反号结果与全部有效运行。

## 6. 全篇覆盖

全篇条目见 `docs/coverage-ledger.md`。当前：

- 已实现/部分验证：§2.1–2.2、Fig. 1–2、§7.2 的 BIN/REC 子集、§4 的 offset 语义（静态）。
- 未开始：Fig. 3/Table 2（FITing-Tree cone comparision）、Fig. 5（CSS/B+/RMI）、Fig. 6（动态）、Fig. 7/Tables 3–4（压缩）、§6/§7.5（预算调参）、§8（动态/偏斜扩展）。
- 受阻：原始 Web logs、作者 2020 驱动、CSS、高内存主机。

## 7. 建议排期（从项目启动起，非既定交付日）

| 时间 / 负责人 | 工作与可交接成果 |
|---|---|
| 第 1 周｜数据与实验 | 来源、授权、文件哈希、基准脚本与环境清单；小数据验证编译、内存估算、计时。拿不到原材料则开替代数据分支，faithful 状态保留“受阻”。 |
| 第 2–3 周｜系统实现＋验证 | 先跑作者版，再跑自研版；交付 BIN/CSS/REC × 六档 ε 的参考/自研两套矩阵、配对结果与正确性日志。不得把两套实现中较好的点拼成一张图。 |
| 第 4–5 周｜性能与数据 | 按 `docs/claim-ledger.csv` 逐因子排查；补 Fig. 3/Table 2 与 Fig. 5；输出“哪些差异被实验支持、哪些仍是假说”。 |
| 第 6–8 周｜动态、压缩与调参 | Fig. 6–7、Tables 3–4、四个约束预算案例、理论条目核对；另一人从干净环境复跑。 |

## 8. 提交与签字规则

每项主张一行（`docs/claim-ledger.csv`）：论文定位、条件与偏差、原值/读图值、新值及区间、状态、证据路径、复核人。

状态只取：**一致 / 不一致 / 证据不足 / 前置材料受阻**。替代数据结果另列。

只有同时满足以下条件才可签署“整篇结论复现成功”：

1. 原始条件可追溯；
2. 全部必做项完成；
3. 各主张按事前登记规则一致；
4. 另一人从原始记录独立重画图表。

Fig. 4 通过不等于整篇通过。对尚无容差的图，须在读取新结果前把方向、例外和数值/等效口径补入登记表。

## 9. 当前可交付 / 不可交付

**可交付**：自研静态实现、正确性套件、5-seed diagnostic 矩阵、matched-ε 分析、修正后的报告与 slides、材料/覆盖/主张台账。

**不可交付（明确标注）**：Figure 4 原始条件重放、CSS 对照、原始 Web logs 数值、10 seeds × 3 batches 确认性面板、全篇复现结论。

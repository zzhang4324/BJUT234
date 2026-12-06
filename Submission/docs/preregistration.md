# 事前登记：Figure 4 路由比较（修订版）

> 冻结日期：2026-12-05。对应《检查提案》§1、§3、§4-D。
>
> **诚实地说明**：5-seed diagnostic 数据在本文件冻结前已经存在，因此这份登记对现有数据是“事后口径冻结”，不是盲法预注册；它对后续 10 seeds × 3 batches 确认性面板才是事前登记。现有结果只能称为 preliminary diagnostic。

## 1. 主张边界

- 本登记测试 Figure 4 的 **路由比较**，不测试整篇 PGM-index。
- Figure 4 不是“REC 在六个点全部胜出”的主张。论文报告的是：小 ε 下 REC 查询性能优于 BIN，且相对 CSS 有更好的时空折中；ε 大于 256 后方法表现接近 [1, §7.2, pp. 1170–1171]。
- 正确性通过不等于性能主张通过。反过来，性能差异也不能用“答案仍正确”来解释。
- 不在同一 headline 中混合 faithful replay 与 diagnostic；不混合 BIN/CSS/REC 中“各自最优点”。

## 2. 比较层级

### 2.1 主比较（primary）

固定同一 leaf ε，在每一列比较不同 routing。允许的比较：

| 对比 | 条件 | 主指标 |
|---|---|---|
| REC vs BIN | 同一实现、同一 leaf 模型、同一数据/查询流、同一 ε | 配对 seed-block 的延迟比 REC/BIN |
| REC vs CSS | 同上；CSS 节点参数 B = 2 × 4 = 8 | 配对延迟差 + 同一字节口径的索引大小 |
| CSS vs BIN | 辅助，用于确认空间比较对象 | 索引字节与延迟 |

空间必须与 CSS 比较；不能拿“共享叶层、不存上层”的 BIN 实现来替代 CSS 的空间角色。

### 2.2 次要比对（secondary，仅描述）

对每个方法在六档 ε 中选最低中位延迟，报告“tuned optimum”。这不是 routing-only 比较，不得作为主结论，也不得用来宣称某 routing 更优。

## 3. 数据与工作负载

- 主分析数据：作者原始 715M Web logs；在未取得前，diagnostic 使用 uniform / lognormal / SOSD wiki 固定秩采样，1M 与 10M keys。替代数据结果单独列。
- 每方法每 seed 10M queries；同一 seed 下所有方法共享同一条 query stream。
- 缺键、重复首元素、边界、终止哨兵分别验证；任何配置 mismatch > 0 即不得计时。

## 4. 统计单位与区间

- 统计单位是 **seed block**，不是单条 query。单条 query 高度相关，禁止把数百万请求当独立重复。
- 每个 seed 有 3 个 warmed batch；先在 seed 内把 batch 合并成 seed 统计（elapsed lookup time / query count）。
- 对 seed block 做配对 bootstrap；所有方法一起重采样，保持配对结构。
- 对声明的多个对比使用同时 95% 界（Bonferroni 或 Holm；实现时固定一种并记录）。
- 现有 diagnostic 只有 5 seeds × 1 batch，使用 20,000 次 percentile bootstrap，结果标注为 preliminary，不作为确认性推断。

## 5. 通过规则（proposed，非作者阈值）

### 5.1 正确性与保真

- 所有计时查询对独立 `lower_bound` 零 mismatch；每条 route 都验证。
- 缺键、重复首、gap、边界、哨兵分别有记录；不得全数组回退。
- 完整 3 × 6 矩阵（BIN/CSS/REC × 六档 ε）必须齐全；缺方法或替代数据最多 partial replication。

### 5.2 小 ε：64、128、256

对每个固定设置：

- **REC vs BIN**：REC/BIN 的配对 95% 上界 < 1。
- **REC vs CSS**：REC 中位延迟更低，且有配对支持；同一字节定义下 REC 索引不大于 CSS。
- 无论规则是否通过，都报告原始比值与绝对差。

### 5.3 大 ε：512、1024、2048

- 固定 ε 下，最大/最小延迟比的配对 95% 上界 ≤ **1.10**（当前矩阵只有 BIN/REC；CSS 缺失，因此这不是完整的 3 方法 spread）。
- 这是团队提出的 practical-equivalence 容差，不是论文发表的置信区间。
- IQR 重叠不构成等效。

### 5.4 结论级通过

“Figure 4 conclusion-level pass” 需要：

1. faithful reference replay；且
2. 独立实现面板同时满足小 ε 与大 ε 的 trend tests。

数值 ns / MiB 一致性是另一项检查：须在确认性运行前，用源精度与本机噪声冻结容差；否则只报告偏差，不宣称数值同一。

## 6. 停止与报告规则

- 不因结果不显著而删 ε、换 seed、换基线或改窗口。
- 所有有效运行（含反号、异常、失败配置）归档；失败要写原因。
- 某一格证据不足时写“证据不足”，不能写成通过；前置材料缺失写“前置材料受阻”。
- 替代数据结果永远另列，不能填补原始数据格。
- 事后新增分析必须标注“post hoc”，不得改写已冻结的主比较。

## 7. 当前执行状态（2026-12-05）

| 项目 | 状态 |
|---|---|
| 主比较改为 matched ε | 已执行（diagnostic） |
| 3 × 6 完整矩阵 | **未完成**：CSS 缺失；BIN/REC × 6 ε 已有 |
| 原始条件重放 | **BLOCKED**：原始数据/2020 提交/驱动未取得 |
| 10 seeds × 3 batches | **未执行**：现有 5 seeds × 1 batch |
| 小 ε 规则 | diagnostic: 0/12 格通过 |
| 大 ε 等效规则 | diagnostic: 3/12 格通过 |
| CSS 空间比较 | **BLOCKED** |
| Figure 4 conclusion-level pass | **未通过 / 证据不足** |

现有 diagnostic 明细：`results/matched_epsilon.csv` 与 `results/matched_epsilon_summary.md`。

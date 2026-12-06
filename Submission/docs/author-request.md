# 作者材料取得请求（模板与记录）

> 状态：**未发送**。对外联系需组内授权，由实验负责人发送；本文件只提供模板与记录栏。
> 目标：按《检查提案》§2，在完整运行前确认 Figure 4 的 provenance，而不是只换 seed。

## 1. 发送记录

| 日期 | 渠道 | 发送人 | 附件/链接 | 答复日期 | 答复摘要 |
|---|---|---|---|---|---|
| 待填 | 项目主页 / GitHub issue / 邮件 | 待定 | 本文件 §2 | 待填 | 待填 |

截止规则：若 2026-12-19 前无答复，faithful replay 与“原始条件测试”记为 **BLOCKED**，diagnostic 分支继续；不得把当前 GitHub 快照 `c6fcf3d34e55` 当作 2020 实验配置的证明。

## 2. 请求正文（英文，可直接使用）

Subject: Request for materials to reproduce the Figure 4 routing experiment (PGM-index, PVLDB 2020)

Dear Dr. Ferragina and Dr. Vinciguerra,

We are a student group reproducing the static PGM-index for a database systems course. We have independently implemented the leaf PLA and the BIN/REC routing variants, and we are now trying to replay the Figure 4 experiment rather than only comparing tuned configurations on substitute data.

Could you share, or point us to, the following materials for the 2020 PVLDB paper?

1. The exact Web-log corpus used in §7.2, or access instructions and preprocessing/sort/duplicate rules.
2. The historical Git commit (SHA) corresponding to the 2020 experiments.
3. The Figure 4 benchmark driver, including the PGM-CSS implementation and the CSS node-size parameter (`B = 2 × 4`).
4. Build flags, compiler version, and the query generator (distribution, hit policy, seeds, timer boundaries).
5. The raw Figure 4 data points, or the plotting data behind the vector figure.
6. Any known corrections or clarifications to §7.2 / Figure 4.

If the data cannot be redistributed, we would be grateful for a controlled run or a signed manifest describing the files and preprocessing. We will clearly label any reconstruction or substitute-data result and will not present it as an exact historical replay.

Thank you for your time.

Sincerely,
[Group name / course / institution]
[contact email]

## 3. 若收到材料后的落地动作

1. 记录来源、日期、SHA-256、授权范围。
2. 把 upstream commit、build log、命令、原始结果放入独立的 `reference/` 目录；不覆盖自研实现。
3. 先原样重放，再换入自研 index；两套结果分表。
4. 若 Figure 4 驱动含 CSS，先验证 `B=8` 的节点布局与 payload 访问，再跑 3 × 6 矩阵。
5. 更新 `docs/materials-ledger.md` 与 `docs/claim-ledger.csv`。

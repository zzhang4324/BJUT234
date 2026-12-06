# Track 2 交付检查表

对应课程说明的三项评分：源码 30%、视频 20%、报告 50%。本文件用于组内跟踪，不提交给老师。

## 一、源码（30%）

- [ ] 自写静态 PGM 底层 PLA（可行区域/凸包流式构造）
- [ ] 小规模最少段数 oracle（穷举或 DP）并与流式实现对照
- [ ] PGM-BIN：段起点二分 + 窗口内局部 lower_bound
- [ ] PGM-REC：递归路由，叶层与 BIN 共用
- [ ] 与 `std::lower_bound` 的全量正确性测试
  - [ ] 空数组、单元素、全重复、长重复串
  - [ ] 缺失键、间隙、首尾、`0`、`UINT64_MAX`
  - [ ] 六档 ε × 多种数据 × 1M 查询，mismatches = 0
- [ ] benchmark：输出 `results.csv`（字段见复现指南）
- [ ] 数据准备与查询生成脚本可复现
- [ ] README：结构、依赖、编译与运行方式
- [ ] GitHub 仓库公开
- [ ] 作者源码仅作参考，标注 Apache-2.0 与来源；不混入自写实现

## 二、视频（20%）

- [ ] 5–8 分钟
- [ ] 讲清论文问题、PGM 机制（§2.1–2.2、Figure 2）
- [ ] 展示自己的实现结构与关键代码
- [ ] 展示正确性验证与实验结果图
- [ ] 上传到可访问的网盘，链接写进报告

## 三、报告（50%）

- [x] 组员姓名与学号（LIAO Tianyi 61078658；ZHANG Zhanzhao 61044053）
- [x] 组员本科专业（Data Science / Data Science）
- [x] 贡献声明（LIAO Tianyi 50%；ZHANG Zhanzhao 50%）
- [ ] 论文标题、作者、会议、选择动机
- [ ] 技术方案总结与实现策略
- [ ] 与原文的偏差（substitute data、省略 CSS、规模缩小、仅键无 payload）
- [ ] 核心算法与数据结构说明
- [ ] 正确性验证方法（真值、oracle、边界）
- [ ] 实验设置：机器、编译器、flags、线程、数据校验、seed
- [ ] 结果：Figure 4 风格散点图、构建时间、段数、空间
- [ ] 与原文结果的对比（只作定性/趋势对比，不冒充原数值）
- [ ] Challenges and Lessons Learned
- [ ] References（含被复现论文）
- [ ] 仓库链接 + 视频链接
- [x] 文件名 `BJUT234-report.pdf`

## 四、Phase II 修订响应（检查提案）

- [x] 主比较改为 matched leaf ε（`scripts/matched_epsilon.py`）
- [x] 修正报告 ε-sweep 小节（原 §6.3，现 §6.4）：wiki 10M / ε=64 的 REC 为 1.0 ns 更慢
- [x] 修正最近差距：uniform 1M 0.4 ns（62.8 vs 63.2），不是 wiki 10M
- [x] 修正 Slide 9 与讲稿
- [x] 新增 paired seed-block bootstrap 区间与 pass/fail 记录
- [x] `docs/phase2-plan.md`：执行顺序 A–D、状态、排期、签字规则
- [x] `docs/preregistration.md`：主/次比较、小 ε / 大 ε 规则、统计单位
- [x] `docs/materials-ledger.md`：Table 2 条件、来源、数据集哈希、主机
- [x] `docs/coverage-ledger.md`：全篇覆盖与状态
- [x] `docs/claim-ledger.csv`：逐条主张、原值/新值、状态、证据
- [x] `docs/author-request.md`：作者材料请求模板（未发送；需组内授权）
- [ ] 发送作者请求并记录答复（截止 2026-12-19；无答复则 faithful 标 BLOCKED）
- [ ] PGM-CSS 实现与 3 × 6 完整矩阵
- [ ] 作者 Figure 4 faithful replay
- [ ] 10 paired seeds × 3 warmed batches 确认性面板
- [ ] 另一人从原始日志独立重画图表
- [ ] 整篇结论复现签字（当前 **未通过**）

## 四周进度

### 第 1 周：环境、真值、PLA

- [x] 工具链、仓库骨架、数据加载
- [x] 真值 `lower_bound` 与边界测试
- [x] 查询生成与基线计时
- [x] 读完 §2.1–2.2 与 Figure 2（已对照论文与参考实现语义）
- [x] 底层 PLA（流式凸包）
- [x] PGM-BIN 路由 + 重复键/间隙/边界测试
- [x] 生成 100k 合成数据并跑通测试
- [x] 最小段数 oracle（DP + 线性可行性）
- [x] 生成 1M 合成数据并跑通测试

### 第 2 周：路由与实验工具

- [x] PGM-BIN
- [x] PGM-REC
- [x] 全配置零 mismatch
- [x] `results.csv` 生成脚本（`scripts/results_to_csv.py`）
- [x] 5 seeds × 1M queries 的合成数据实验
- [x] Figure 4 风格散点图（`results/fig4_space_latency.png`）

### 第 3 周：真实数据与结果

- [x] 合成数据 1M / 10M 跑通（seed 1001 冒烟）
- [x] 下载并校验 SOSD wiki 数据（MD5 匹配）
- [x] 抽样 1M / 10M 键（固定 rank 采样）
- [x] 真实数据冒烟实验（seed 1001）
- [x] 5 seeds 正式实验（uniform + wiki，1M/10M）
- [x] 正式实验与 Figure 4 风格图（5-seed 中位数 + IQR）
- [x] 构建时间、索引字节、层高、段数统计
- [x] lognormal 数据与 50/50 命中/未命中 workload 扩展

### 第 4 周：报告与交付

- [x] 最终报告草稿（Word：`report/PGM_Index_Track2_Report.docx`）
- [x] 填写组员姓名/学号、专业、贡献比例、课程、任课教师、组名
- [ ] 填写仓库/视频链接
- [x] 更新 Word 目录并导出 `BJUT234-report.pdf`
- [ ] 视频录制与上传
- [x] README 完善
- [ ] GitHub 仓库公开与 push
- [ ] 组内交叉检查：所有链接可访问、命令可复现

## 时间口径（必须遵守）

- 构建时间：不含加载与排序
- 查询时间：不含构建、查询生成、真值检查、磁盘访问
- 单线程、统一 flags、同一数据与查询序列
- 预热 + 轮换方法顺序
- 报告批量均值的中位数与 IQR，不称单请求 p50/p95
- 索引空间只算索引自有逻辑字节，不含共享键数组

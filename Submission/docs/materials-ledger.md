# 材料与出处台账（Figure 4 controls）

> 对应《检查提案》§2 Table 2 与“Acquisition decision before the full run”。
> 最后更新：2026-12-05。

## 1. 冻结条件与现状

| 条件 | 论文目标 [1] | 当前项目实际 | 状态 / 证据 |
|---|---|---|---|
| Data | ~715M Web-log timestamps | SOSD `wiki_ts_200M_uint64` 固定秩采样 1M / 10M；合成 uniform / lognormal | **替代数据**；source + MD5 + sample SHA-256 见 `results/sosd_data.md`、`results/dataset_stats.json`。不得把 Wikipedia timestamps 等同于 Web logs。 |
| Memory layout | 连续 in-memory records：8 B key + 128 B payload；§7.2 中 slope/intercept 为 double | key-only 数组；上层/叶层元数据另计；`Segment` 记录 key/slope/signed intercept | **偏差**：无 payload；key-only 与论文布局是不同的 build。索引字节只算 segment 记录，不含共享 key 数组。 |
| Routing | BIN / CSS / REC；leaf ε = 64,128,256,512,1024,2048；upper ε = 4；CSS node-size B = 2 × 4 = 8 | BIN / REC；upper ε = 4；CSS 未实现 | **部分**：3 × 6 矩阵不完整；作者当前快照无 CSS；CSS 为 BLOCKED。 |
| Workload | 10M on-the-fly random queries per index | 1M 预生成 existing-key queries；5 seeds；扩展 50/50 mixed | **偏差**：规模、生成方式、batch 数不同；同一 seed 下所有方法共享 trace；生成器/种子固定。 |
| Host | 2.3 GHz Xeon Gold；192 GiB RAM；records alone ~90.6 GiB | Intel Core i9-14900HX；32 GB；Windows 11；GCC 16.2.0 | **偏差**：开发机，不是高内存主机；未测 peak RSS / swap / NUMA / pinning。高内存机器尚未申请到。 |

## 2. 来源与版本

| 对象 | 来源 / 标识 | 校验 | 状态 |
|---|---|---|---|
| 论文 | Ferragina & Vinciguerra, PVLDB 13(8), 1162–1175, 2020；DOI 10.14778/3389133.3389135；§7.2 pp. 1170–1171 | PDF SHA-256 `2b1f8d63…bff6b8`（resource pack manifest） | 已取得 |
| 作者源码快照 | GitHub `gvinciguerra/PGM-index`，commit `c6fcf3d34e55eb0061b01e2f49dfcbdb711f1407` | zip SHA-256 `f59d27cb…6354f9` | 已取得；**只是比较候选，不是 2020 实验配置的证明**；不含 CSS |
| 作者 2020 实验提交 / 驱动 | 未取得 | — | **BLOCKED** |
| Figure 4 原始作图点 | 未取得；论文 PDF 只有矢量图 | — | 仅可读图，不能当原始数据 |
| 原始 Web logs | 未取得 | — | **BLOCKED** |
| SOSD wiki 原始文件 | Harvard Dataverse `doi:10.7910/DVN/JGVF9A/SVN8PI` | 解压后 1,600,000,008 B；MD5 `4f1402b1c476d67f77d2da4955432f7d` 已验证 | 已取得；替代数据 |
| SOSD 论文 | Marcus et al., PVLDB 14(1), 1–13, 2021 | PDF SHA-256 `df93c766…99cbf` | 已取得 |

## 3. 数据集 manifest

固定秩采样规则：`floor(i·(N−1)/(n−1))`；`N = 200,000,000`。采样保留总体分布，但改变局部 gap 与重复串，**不是官方预构建数据集**。

| 数据集 | n | distinct / duplicates | SHA-256 | 生成方式 |
|---|---:|---|---|---|
| uniform 1M | 1,000,000 | 1,000,000 / 0 | `dc000e22e1f5f945c66ed1a8205b7d505033efdaef66df04e43a094423dd2d42` | synthetic uniform 48-bit, seed 555 |
| uniform 10M | 10,000,000 | 10,000,000 / 0 | `5971284d68c352ae4aec45551d8d9ec0b536a768a1010ca84abc38568f31f675` | synthetic uniform 48-bit, seed 555 |
| lognormal 1M | 1,000,000 | 999,607 / 393 | `32eda579e2750edf3560976a9920e88927c0a73e4d0db25088b4f51a11aa0ca5` | μ=20, σ=1, seed 555 |
| lognormal 10M | 10,000,000 | 9,962,792 / 37,208 | `b653f19324adc842c229a3016ccc9e94eeabcab5a927cc157fe361d9d392c0e6` | μ=20, σ=1, seed 555 |
| wiki 1M | 1,000,000 | 999,816 / 184 | `76b7ac027af87ab6545c0bc8669bde0466f4ad5e1e57bf8e4cec8ae5dc71d9eb` | SOSD fixed-rank sample |
| wiki 10M | 10,000,000 | 9,997,577 / 2,423 | `c5ebf09ad57e7f85ace725c98790758c5e89fd73c3d7fb18bb17b899b0772abe` | SOSD fixed-rank sample |

原始 `data/raw/wiki_ts_200M_uint64` 与生成文件不入库；sidecar JSON 在 `data/*.json`。

## 4. 主机、工具链与计时

| 项 | 值 |
|---|---|
| CPU | Intel Core i9-14900HX，24 cores / 32 logical，2.2 GHz base |
| Cache | 32 MB L2 / 36 MB L3（Windows 报告） |
| RAM | 32 GB (34,070,192,128 B) |
| OS | Windows 11 Home China 10.0.26300 |
| Compiler | GCC 16.2.0 (MSYS2 UCRT64) |
| Build | CMake 4.5.1, Ninja, C++17, Release `-O3 -DNDEBUG` |
| Execution | 单线程；一次一个 benchmark 进程 |
| Timed region | 加载、建索引、查询生成、正确性校验、warm-up 均在计时之外 |
| Batches | 现有矩阵：每 seed 1 个 timed batch；提案 D：每 seed 3 个 warmed batch |

未记录/未控制：per-core cache 具体型号、pinning、NUMA、OS 调度、swap、peak RSS。不得用现有数据推断 cache 原因。

## 5. 取得与授权记录

| 日期 | 对象 | 渠道 | 请求内容 | 答复 | 下一步 |
|---|---|---|---|---|---|
| 2026-12-05 | 作者 | 项目主页 / 仓库 issue（模板见 `docs/author-request.md`） | 数据/访问说明、预处理、2020 Git SHA、Figure 4 驱动（含 CSS）、build flags、原始点、勘误 | 尚未发送；需组内授权后由实验负责人发送 | 记录答复；截止 2026-12-19 无答复则 faithful 标 BLOCKED |
| 2026-12-03 | SOSD | Harvard Dataverse | 下载并 MD5 校验 | 已完成 | 保留下载命令与校验记录 |

## 6. 当前不可声称的内容

- 不声称拥有 2020 作者配置或原始 Web logs。
- 不声称 `c6fcf3d34e55` 就是论文实验版本。
- 不声称替代数据上的 ns 数可与论文数值比较。
- 不声称 CSS 已被测试或空间结论已被复现。

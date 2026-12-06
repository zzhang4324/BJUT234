# 提交前检查表

> 技术包已生成；以下项目必须由组内人工完成。全部完成后再导出最终 PDF。

## A. 课程要求的信息（剩余：仓库 URL、视频链接）

- [x] 组员姓名与学号（LIAO Tianyi 61078658；ZHANG Zhanzhao 61044053）
- [x] 组员本科专业（Data Science / Data Science）
- [x] 贡献声明：LIAO Tianyi 50%；ZHANG Zhanzhao 50%
- [x] 课程代码：DSC5003 Storing and Retrieving Data
- [x] 任课教师：YuWing CHAN
- [x] 组号 BJUT234；已导出 `report/BJUT234-report.pdf`
- [ ] 公开 GitHub 仓库 URL（报告 “Links to Deliverables”）
- [ ] 视频链接（报告 “Links to Deliverables”）
- [ ] 逐项删除报告中的黄色高亮占位符
- [ ] 在 Word 中更新目录（右键 → Update Field，或全选 F9），再导出最终 PDF
- [ ] 核对最终 PDF 页数、表格编号、图编号、参考文献

## B. 视频（20%）

- [ ] 录制 5–8 分钟：论文问题、PGM 机制、实现代码、正确性、结果图
- [ ] 上传到 Google Drive / OneDrive / Dropbox 等可访问位置
- [ ] 确认无权限限制；把链接写入报告和 `README.md`
- [ ] 建议按 `presentation/PGM_Index_Track2_Speaker_Script.md` 排练；第 9 页已改为
      matched-ε 口径

## C. 提交前技术核验

- [ ] `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release`
- [ ] `cmake --build build`
- [ ] `ctest --test-dir build --output-on-failure` → 5/5 passed
- [ ] `python scripts/matched_epsilon.py` → 0/12 small-ε, 3/12 large-ε
- [ ] 检查 `results/SHA256SUMS`；`MANIFEST.sha256` 覆盖整个 Submission
- [ ] 确认 `data/*.bin` 与 `data/raw/` 未误入提交包（体积）
- [ ] 确认 `build/`、`__pycache__/`、`.git/` 未误入提交包
- [ ] 若重新生成数据，核对 `data/*.json` 的 SHA-256 与 `results/dataset_stats.json`

## D. 口径与诚实性检查

- [ ] 主比较写的是 **matched leaf ε**；tuned optima 标为 secondary
- [ ] 报告写明 5 seeds × 1 batch 是 preliminary diagnostic，不是 10×3 确认性面板
- [ ] 报告写明 CSS、作者 Figure 4 replay、原始 Web logs 为 BLOCKED/未获取
- [ ] 报告没有把替代数据结果写成原始 715M Web-log 实验
- [ ] 报告没有声称 “整篇结论复现成功” 或 Figure 4 conclusion-level pass
- [ ] wiki 10M / ε=64 写作 REC **1.0 ns 更慢**（154.6 vs 153.6）
- [ ] “最近差距”写作 uniform 1M 的 0.4 ns（62.8 vs 63.2）
- [ ] 报告、PPT、讲稿引用同一份 `results/matched_epsilon.csv`

## E. 打包

- [ ] 最终提交包保留 `README_SUBMISSION.md`、`SUBMISSION_CHECKLIST.md`、`MANIFEST.sha256`
- [ ] 最终 PDF 放在 `report/`，文件名符合 `<组号>-report.pdf`
- [ ] 如需压缩，压缩整个 `Submission/`；不要只压缩源码而漏掉 report/results/presentation
- [ ] 记录提交时间与提交人

## 当前状态（2026-12-05）

| 项目 | 状态 |
|---|---|
| 源码、测试、benchmark | 完成 |
| 5-seed 主矩阵 + extension + smoke | 完成 |
| matched-ε 主比较与 pass/fail | 完成（diagnostic） |
| 报告 DOCX/PDF | 技术内容完成；组员姓名/学号、专业、贡献比例、课程、教师、组名已填；仓库/视频链接待填 |
| PPT/讲稿 | 完成（Phase II 口径；课程、教师、组员已填） |
| PGM-CSS / 作者 replay / 10×3 面板 | BLOCKED / 未执行 |
| 视频 | 未录制 |

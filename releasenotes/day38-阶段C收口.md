---
version: 0.5.0
day: 38
title: 第 38 天 · 阶段 C 收口
---

## 新增

- 阶段 C 总览文档 `principles/day34-38-周期表补全.md`：汇总 D34–D38 的目标、逐日验收、状态快照与遗留技术债。
- `docs/data-sources.md` 新增第 7 节「阶段 C 展示层约定与不确定性」：周期表布局 / 分类推导规则、
  详情面板缺失值（`-`）与氧化态按钮 / 离子半径条件、离子排布规则与示意性质、缓存说明与不确定性边界。
- 版本号升至 `0.5.0`（`--version` 与启动日志显示 `Molecule Viewer v0.5.0`）。

## 改进

- D34–D37 四篇发布说明的 `version` 回填为 `0.5.0`，连同本篇按 `dayNN` 顺序组成阶段 C 的 Release 正文
  （覆盖 `v0.4.0` 之后的全部变化：118 格周期表、元素详情、离子排布并入引擎、配置缓存与 `--dump-cache-stats`）。
- `README.md` 版本段与 devlog 文档索引同步到 `0.5.0` 与阶段 C 收口。
- 收口回归全部通过：clean rebuild 0 warning、`ctest` 3/3（6457 + 48 + 28170 checks）、
  30 条既有 `--dump*` 与 D37 基线逐字节一致、`--dump-cache-stats` 退出码 0；
  wasm（Emscripten 3.1.69）临时套用冻结的 preload / minify 修正后 0 warning 编过并已还原。

## 已知限制

- 本环境无显示服务器，未截 GUI 截图；四面板预期结果见 `principles/day38-阶段C收口.md` §4。
- `CMakeLists.txt` 中两条 Web 修正（`--preload-file=` 单 token 写法、`-sMINIFY_HTML=0`）仍按冻结约定未提交，
  解冻后需补入（备份见 `~/.cache/mv-scripts/web-backup-20261219/CMakeLists.txt`）。
- 能级图仍保留自带洪特分配与不可滚动，留待阶段 D（D39–D42，收口 `0.6.0`）。

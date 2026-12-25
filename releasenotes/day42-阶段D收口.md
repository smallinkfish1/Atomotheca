---
version: 0.6.0
day: 42
title: 第 42 天 · 阶段 D 收口
---

## 新增

- 阶段 D 总览文档 `principles/day39-42-能级图与轨道接入.md`：汇总 D39–D42 的目标、逐日验收、
  阶段结束状态快照与遗留技术债。
- `docs/data-sources.md` 新增第 8 节「阶段 D 展示层约定与不确定性（D39–D42）」：
  能级图行数据来源 / `rank` 排序 / 占位与激发目标行 / f 7 框 / 滚动与 ASCII 宽度；
  轨道面板的亚层来源、价层判据（教学简化）、选中回退、形状按 `l` 过滤与 f 提示；
  明确本阶段不改数据文件与 `--dump*` 输出。
- 版本号升至 `0.6.0`（`--version` 与启动日志显示 `Molecule Viewer v0.6.0`）。

## 改进

- D39–D41 三篇发布说明的 `version` 回填为 `0.6.0`，连同本篇按 `dayNN` 顺序组成阶段 D 的 Release 正文
  （覆盖 `v0.5.0` 之后的全部变化）：
  - 能级图（D39–D40）：逐轨道读引擎 `OrbitalState`，按 `rank` 稳定排序，支持全部 118 元素、
    f 区 7 个框，画布可纵向滚动并在切换元素 / 电荷后自动定位到最高占据亚层；
  - 轨道面板（D41）：亚层下拉来自引擎 `subshells`（默认价层 / `All subshells`，标签如 `3d (6 e-)`），
    元素 / 电荷切换自动回退，形状下拉按 `l` 过滤（既有 s / p / d 九种），选到 f 提示 `f shape not implemented yet`。
- `README.md` 版本段与 devlog 文档索引同步到 `0.6.0` 与阶段 D 收口。
- 收口回归全部通过：clean rebuild 0 warning、`ctest` 3/3（6457 + 48 + 28170 checks）、
  118 元素 `--dump` / `--dump-levels` 遍历 0 失败、30 条既有 `--dump*` 与 D40 基线逐字节一致、
  `--dump-cache-stats` 退出码 0、清理清单 10 项全部通过（glad 3 行、ASCII 0、`main.cpp` 246 行）。

## 修复

- 无。

## 已知限制

- f 轨道形状（7 个实球谐网格）尚未实现，选到 f 亚层只提示不绘制，留待 D50+（见 `devlog/backlog.md`）。
- 价层判据为教学简化（最大占据 n 壳层 + 部分填充 d/f + 邻外层 d/f）；Hg 的 `4f14` 默认不列，
  Cu / Zn / Au 包含满 `d10`，可勾 `All subshells` 查看全部。
- 轨道仍画在分子中心，不跟随选中原子；能级图仅纵向滚动，HiDPI / 小屏布局留给阶段 E（D43–D49）。
- 本环境无显示服务器，未截 GUI 截图；全流程界面预期见 `principles/day42-阶段D收口.md` §2，由用户自查。
- `CMakeLists.txt` 两条 Web 修正与 `web/`、`web.yml`、`src/app/input.cpp` 的 Web 段落继续冻结未提交，
  UI 重做收口后（D50+）处理。

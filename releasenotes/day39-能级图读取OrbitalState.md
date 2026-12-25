---
version: pending
day: 39
title: 第 39 天 · 能级图读取 OrbitalState
---

## 新增

- 无新增命令或数据字段（沿用 D26–D37 的命令行与数据格式）。

## 改进

- 能级图删除 UI 自己的电子配对 / 洪特分配（`splitElectrons()` 与
  `LevelRow::paired / single`），每行 `LevelRow` 直接携带引擎的
  `chemistry::SubshellResult`（`key` / `electrons` / `orbitals`）：
  - 方框数 = `orbitals.size()`（s 1 / p 3 / d 5 / f 7），箭头逐轨道读
    `OrbitalState.spinUp / spinDown`（双占 ↑↓、单占 ↑）；
  - 占位行（next to fill）与虚拟目标行（excitation target）由 `emptySubshell()` 填
    2l+1 个空轨道（`ml` 从 -l 到 +l 与引擎一致），画框 / 鼠标命中只认同一结构；
  - 吸收阶段的瞬时画面只拷贝 HOMO / 目标两行的 `orbitals` 并改自旋标记
    （失电子去最后一个成对轨道的 `spinDown`，否则去最后一个 `spinUp`；目标行首个轨道标
    `spinUp`），不重算排布、不改引擎结果；
  - 悬停提示改为显示电子数 / 容量 / 轨道数；
  - `--dump-levels` ASCII 改读引擎 `orbitals`，行顺序、电子数、箭头与 D38 逐字节一致。
- 现在全仓库只有 `chemistry/electron_config.cpp` 的 `fillOrbitals()` 一份洪特实现。
- 验证：构建 0 warning；`ctest` 3/3（`element_data` 6457 + `crystal_data` 48 +
  `chemistry_data` 28170）；30 条 `--dump*` 逐字节不变；`--dump-levels Cr` 为
  3d 五个单占 + 4s 一个单占，U 的 5f 行画出 7 个框；`main.cpp` 仍 246 行。

## 已知限制

- f 区布局尚未适配：7 个 f 框会超出当前按 d 层预留的窗口宽度，能级图也还不能滚动
  （D40 处理全部元素布局、f 区加宽与滚动定位 HOMO）。
- 吸收阶段只演示「一条箭头从 HOMO 移到空目标层」，不代表真实激发态组态或选择定则（示意）。
- 本日版本号仍为 `0.5.0`，阶段 D 收口（D42）时统一升 `0.6.0`。
- 本环境无显示服务器，未截 GUI 截图；界面预期见 `principles/day39-能级图读取OrbitalState.md` §7。

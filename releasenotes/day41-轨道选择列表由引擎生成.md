---
version: pending
day: 41
title: 第 41 天 · 轨道选择列表由引擎生成
---

## 新增

- 轨道面板（控制面板 `ORBITAL SHAPE`）新增**亚层下拉列表**，选项来自引擎
  `ElectronConfigResult::subshells`（与能级图同一份数据）：
  - 默认只列**价层**：最大占据主壳层；该壳层有 d/f 占据时只列该层 d/f（Fe²⁺ 只列 `3d`），
    否则列该层 s/p（Fe 列 `3d` / `4s`，O 列 `2s` / `2p`），另加部分填充的 d/f 与紧邻外层的 d/f
    （Cu `3d10 4s1`、U `5f3 6d1 7s2`）；
  - `All subshells` 开关列出全部有电子的亚层（阳离子被剥空的亚层不列）；
  - 每项显示 `3d (6 e-)` 这样的标签，按 `(n, l)` 升序排列。
- 选中的 `(n, l)` 存放在 `ui::OrbitalState`（`selectedN` / `selectedL`），不进 `app::AtomState`（D11）；
  切换元素、切换电荷或收起 `All subshells` 后，若选中亚层不在当前列表，自动回退到价层第一个
  （优先能绘制的 s/p/d），H⁺ 等 0 电子状态清空选择并显示提示。
- 形状下拉按选中亚层的角量子数 `l` 过滤（s 1 种 / p 3 种 / d 5 种，共 9 种既有 `ShapeKind`）；
  切换亚层时自动同步到该 `l` 的默认形状（`s` / `p_z` / `d_z2`），同 `l` 内保留用户选的朝向。
- 选中 f 亚层（`l = 3`）时提示 `f shape not implemented yet`，且 3D 视图不绘制轨道形状
  （`OrbitalState::shapeSupported()` 同时约束 `scene` 与 `renderer`）。

## 改进

- 面板在折叠区展开后才向 `g_configEngine` 取当前原子的排布结果：中性取 D37 缓存指针，
  离子现算到局部变量，收起时不再每帧计算。
- 无元素数据 / invalid / 0 电子时保留原有行为：显示提示行，形状下拉仍列出九种形状。

## 修复

- 无。

## 已知限制

- f 轨道形状（`l = 3`）尚未实现（`ShapeKind` 仍只有 s/p/d 共 9 种），只提供提示，7 个形状网格
  见 `devlog/backlog.md`；轨道面板默认不列被剥空的 0 电子亚层。
- 本日版本号仍为 `0.5.0`，阶段 D 收口（D42）时统一升 `0.6.0`。
- 本环境无显示服务器，未截 GUI 截图；界面预期结果见
  `principles/day41-轨道选择列表由引擎生成.md` §7。

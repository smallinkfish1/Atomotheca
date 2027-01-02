---
version: 0.8.0
day: 46
title: 第 46 天 · 阶段 E 预览：Blender 式新工作台（W0 + W1）
---

## 新增（阶段 E · W0 原型 + W1 工作台骨架）

- **新工作台成为默认界面**（`molecule_viewer` 直接启动；隐藏 `--legacy-ui` 可临时回退旧 v0.6.0 独立面板界面，计划在 W2-07 删除）。
- **区域布局树** `app/layout.{h,cpp}`：`split` / `close` / `join`（v1 仅兄弟叶子）/ `setRatio` / `setEditorType` / `computeRects` / `hitTest`；纯逻辑、不依赖 ImGui / GL，CTest 组 `layout`（401 checks）。
- **工作区模型** `ui/workspace_model.{h,cpp}`：`Atom` / `Periodic` / `Energy` 三个工作区 + 预留 `Edit`（灰显）；每个工作区独立 `AreaTree` + 与叶子一一对应的 `EditorInstanceState` 表；切工作区 O(1) 并保留布局/状态；会话级 `OutputLog`（500 行环形）；预置布局：Atom（左 3D 视口 + 右 Properties）、Periodic（左周期表 + 右 Properties）、Energy（左能级图 + 右 Properties），Properties 默认保持最小宽度（ratio 0.85）。CTest 组 `workspace`（344 checks）。
- **编辑器注册表 + 最小主题** `ui/editor_registry.{h,cpp}`、`ui/theme_min.h`：固定 10 类编辑器的名称/图标占位/可用性/多实例/绘制入口签名 `draw(rect, instance, env)`；`View3D` 单实例，`Edit` 预留灰显；6 色最小主题常量。
- **完整工作台宿主** `ui/workspace_host.{h,cpp}`：28 px 顶栏（`Atomotheca` + 工作区标签 + `Edit` 灰显）、区域头（`Menu` + 编辑器名可点选激活 + 活动区域高亮）、区域菜单（`Split Horizontal/Vertical`、`Join Areas`、`Change Editor ▸`、`Close Area`，单 View3D 策略）、分隔条拖动、编辑器绘制分派、视口输入路由（中键环绕 / 滚轮缩放 / 左键拾取，必须从视口内按下，拖分隔条/菜单/Splash 时不响应）。
- **编辑器迁移**：Periodic 周期表、Energy 能级图、Properties（原控制面板全部区块：分子信息 / 选择 / 显示 / 原子模型 / 离子晶体 / 轨道 / 电子云 / 动画 / 光照 / 背景 / 图例 / 键位）、Orbital / Cloud 控件区块、Schematic2D（2D 玻尔视图）、新增 Library（5 个示例分子，点击加载）。旧窗口 wrapper 保留供 `--legacy-ui`。
- **3D 视口**：`render::drawView` / `clearFrame` 按区域矩形 scissor + viewport 绘制并保存/恢复 GL 状态；相机投影按视口宽高比；3D 标签用同一视口矩形换算投影并裁剪在视口内。
- **Splash**：无文件参数启动时显示可关闭浮层（标题/版本、4 个示例分子、`Open...`、`About`、`Close`，`Esc` 或点击外部关闭；Splash 期间不响应视口输入）；带文件参数不显示。
- **`main.cpp` 精简**至 220 行；旧独立面板路径收进 `ui/legacy_ui.{h,cpp}`（仅 `--legacy-ui` 调用）；Web 冻结期维持旧界面。
- **版本**：`0.8.0-alpha1`（`project(VERSION 0.8.0)` + `MV_VERSION_SUFFIX "-alpha1"`，`--version` 打印 `Molecule Viewer v0.8.0-alpha1`）。

## 验证

- Linux Release 构建 0 warning；CTest **9/9**：`element_data` 6457、`crystal_data` 48、`chemistry_data` 28170、`command` 675、`mode` 18、`layout` 401、`workspace` 344、`editor_registry` 369、`viewport` 66。
- `--dump*` / `--dump-cache-stats` 正常；`--help` 除首行版本号外不变；静态检查 glad 3 行 / JSON 3 文件 / 源码非 ASCII 字符串 0。
- 用户已对 W1 进行 GUI 粗验（Splash、三工作区、区域菜单、已迁移编辑器、标签、回退 `--legacy-ui`）并通过。

## 已知限制（预览版）

- 旧快捷键（`P / L / O / C / V / A / N / E / I / Space / Tab / + / -` 等）尚未映射到新工作台，将在 W2 接入（命令系统 + 兼容别名）；`Ctrl+O` 仍弹旧文件对话框（已接受为 W1 已知限制）。
- 布局不持久化：每次启动回到三工作区预置布局（W1–W3 非目标 / backlog）。
- Energy 编辑器的行缓存/提示为会话级共享；Properties 分页 / Outliner / Output / Preferences / 命令条 / 视口工具条 / 导航 gizmo 等待 W2/W3。
- `--legacy-ui` 为临时回退开关（W2-07 删除）。

---
version: 0.3.0
day: 21
title: 第 21 天 · 架构拆分
---

## 新增

- **四层目录结构**：`app/`（状态、相机、场景、输入、命令行）、`render/`（全部 OpenGL）、
  `ui/`（ImGui）、`orbital/`（纯数学与化学数据）。依赖只能单向向下。
- **`app/app_state.h`**：全局状态与常量集中到一处，用 C++17 `inline` 变量，
  链接后只有一份实例 —— 不用再维护「只放定义」的空 .cpp。
- **`app/camera.h`**：球坐标 → 视点 / `view` / `projection` 只有一份实现；
  `fitToRadius()` 取代了 `loadMoleculeFile` 里手算相机距离的三行。
- **`app/cli.cpp`**：`--help` / `--version` 与五个 `--dump*` 从 `main()` 移出。
  `main` 里只剩 `if (opt.exitNow) return opt.exitCode;`。
- **`render/renderer.cpp`**：着色器创建、四组 uniform 位置、三类网格上传、
  三阶段绘制、资源释放，全部收进一个文件。`Resources` 用函数内静态变量持有，
  外部拿不到，只能走接口 —— 分层从「约定」变成「编译器强制」。
- **`ui/control_panel.{h,cpp}`**：主控制面板 + 选择详情 + 3D 原子标签。

## 改进

- **`main.cpp` 从 2200 行降到 368 行**，只保留窗口创建、ImGui 初始化、
  `renderFrame()` 调度、清理四件事。
- **去掉四处重复**：
  - 球坐标公式 2 份 → 1 份（`camera::position`）；
  - 相机距离重算 2 份 → 1 份（`camera::fitToRadius`）；
  - 顶点上传代码 3 份 → 1 份（`uploadMesh`）；
  - 退出收尾 3 处 × 5 行 → 1 个 `shutdownImGui()`。
- **`AppState` 不再持有任何 GPU 句柄**（VAO / VBO / uniform 位置全部搬进
  `renderer.cpp` 的 `Resources`），这份状态现在可以脱离 GL 上下文单独推理。
- **拾取改用 `camera::viewAt(camera::position())`**：明确表达「用松手那一刻的相机」，
  而不是靠两份重复代码各算一遍。

## 修复

- 窗口标题一直写着 `Molecule Viewer - Day 14`（第 15 天起就没人改过），
  改为 `Atomotheca - Molecular & Orbital Viewer`。
- `#ifndef APP_VERSION` 的后备值 `0.2.2-dev` → `0.3.0-dev`。
- `CMakeLists.txt` 的源文件列表按层分组并补注释，新增 5 个编译单元。

## 已知限制

- **无新增用户功能**：菜单、快捷键、命令行参数、面板布局、渲染效果全部与 v0.2.2 一致。
  所有 `--dump*` 输出逐字相同，这是本次重构的验收标准。
- **窗口渲染未实机验证**：开发环境无 GL 上下文，只做到编译级与 `--dump` 级验证。
  GPU 资源位置变了，第一次上机请完整点一遍（球棍 / 填充 / 拾取 / 键角 / 周期表 /
  能级图 / 九个轨道形状 / 电子云 / 自动旋转）。
- **Web 构建未验证**：环境没装 emsdk。`#ifndef __EMSCRIPTEN__` 的边界变了 4 处，
  建议 CI 跑一次 `build-web`。
- `renderer.cpp` 仍有 697 行，后续可按 pass 再拆（需要先把 `Resources` 变成显式依赖）。
- 功能层面的遗留不变：无 f 轨道、点云不跟随原子、径向函数为氢样（Z = 1）。

---
version: 0.7.0
day: 44
title: 第 44 天 · 启动页与 Startup 模式
---

## 新增

- 新增启动页 `src/ui/startup.{h,cpp}`：**无文件参数启动**进入 Startup 模式，不再默认加载甲烷——
  左侧 `~` 列（最多 20 行、随高度减少）、居中 `ATOMOTHECA` 标题（字距 0.13em、随窗口缩放）、
  细分隔线、副标题、版本 / 许可证行（`v0.7.0-alpha2 | MIT License | C++17 / OpenGL 3.3 / Dear ImGui`）、
  5 项菜单（Periodic table `:table` / Molecules `:mol` / Ionic crystals `:crystal` / Settings `:set` / Help `:help`）
  与底部键位提示；支持 `j/k` 移动、`Enter` / 小键盘 `Enter`、数字 `1–5`、`:` 进命令、鼠标悬停与点击。
- 启动页期间通过 `WantCaptureKeyboard / WantCaptureMouse` 挡住旧快捷键（`P / V / Esc` 等）与相机拖拽，
  不修改冻结的 `input.cpp`；鼠标悬停只在鼠标确实移动时移动光标，避免覆盖键盘操作。
- 新增 Molecules 浮层 `src/ui/molecules_panel.{h,cpp}`：列出 `assets/` 下的 `.mol / .pdb` 示例
  （Web 为预加载 10 项清单），点击文件名复用 `scene::loadMoleculeFile` 加载；
  桌面版提供 `Open .mol / .pdb ...` 文件对话框；`New molecule` 提示计划于阶段 G。
- 菜单接线（D44 过渡）：`Periodic table` 打开周期表、`Molecules` 打开示例浮层、
  `Ionic crystals` 切换 NaCl 晶体视图并进入 Normal；`Settings / Help` 以底部状态消息提示尚未上线。
- 新增最小 Command 态：Normal 下按 `;`（`:` 键位）进入 Command（命令行显示琥珀色 `:`），
  `Esc` 返回原模式；从启动页 `:` 进入 Command 时状态栏保持 `Atomotheca` 与 `0,0 All` 上下文。
- `app_state.h`：新增 `enum class ShellMode`（Startup / Normal / Command / Edit）、
  `ShellState{mode=Startup, startupIndex, commandReturn}` 与 `g_molecules`；`theme.h` 新增 `kWave #334154`。
- 启动页 / 底部两行改画在 `ImGui::GetForegroundDrawList()` 上，永远压住独立面板窗口；
  状态消息（成功绿 / 失败红）优先显示在命令行并用 `...` 截断。

## 改进

- 无参数启动：显示启动页，不加载任何分子、不打印分子摘要；带文件参数启动直接进入 Normal 并保持原有 3D 画面。
- 周期表默认关闭（`PeriodicTableState::visible = false`），由启动页菜单或 `P` 键打开。
- `--help` 文案更新为 `omitted opens the startup page (no molecule loaded)`；
  `--version` 与启动页版本行均为 `v0.7.0-alpha2`（预览后缀）。
- 命令行在状态消息有效期优先显示结果消息，随后恢复各模式提示。

## 修复

- 无。

## 已知限制

- Command 态尚无输入框、解析、补全与历史（D45–D46）；`:q` 退出与 `:startup` 返回启动页尚未实现。
- `Settings` / `Help` 仍为占位状态消息（D48 上线）；周期表仍是旧独立 ImGui 窗口，D47 面板注册表统一套壳；
  控制面板 / 能级图 / 轨道面板 / 电子云 / 2D 视图仍未接回绘制（D47）。
- 本次 tag `v0.7.0-alpha2` 是阶段 E 的第 2 天预览（`version` 填 `0.7.0`，CI 截掉 `-alpha2` 后匹配，
  Release 正文含 D43 与 D44 两节）；阶段 E 收口日 D49 仍将统一回填 `1.0.0`。
- `build.yml` 只识别 `-beta` / `-rc` 为 prerelease，`-alpha2` 需在 GitHub Release 页面手动勾选 Pre-release。
- Web 构建未验证（Web 改动冻结）；Web 无参数启动也会进入启动页，示例为预加载清单。
- 无显示服务器环境未自动截屏，GUI 预期结果见原理文档 §10，请自行启动核对。

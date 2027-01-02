# 代码审查复核记录（2027-01-02）

- **来源**：外部 AI 对 `dev-ui-blender` 的只读静态审查（基线 `5a6d611`，版本 `0.8.0-alpha1`）。
- **复核方式**：逐条对照源码与测试；复核时在当前 HEAD 实跑 `ctest --test-dir cmake-build-w0` → 9/9 通过。
- **结论**：F-001..F-005 **全部成立**，无重大误判，两处细节修正（见下）。
- **整改去向**：已纳入 W2 计划——新增前置任务 **W2-00**；F-003 由 **W2-01/W2-02** 拆分 host 吸收；F-004 规则在 **W2-00** 确立、**W2-04/W2-05** 落地。

## 确认结果与去向

| Finding | 结论 | 源码证据 | 去向 |
|---|---|---|---|
| F-001 Energy Editor 无实例级状态隔离 | 成立（MEDIUM） | `src/ui/energy_diagram.cpp:643-658`：`(void)instance;` + `static EnergyDiagramState editorState;`；`src/ui/editor_registry.cpp:18` Energy `multiInstance=true`；共享 `rows` 缓存 / `lastHint` / `scrollToHomoFrames` | **W2-00** |
| F-002 多实例约束未在模型层执行 | 成立（MEDIUM） | `src/ui/workspace_model.cpp:131`（`split`）、`:156`（`setEditorType`）不检查 `editorAllowsMultiInstance` / 可用性；`workspace_host.cpp:253-255`、`:294-300` 仅在菜单层限制单 View3D；`layout.cpp:236-242` 接受任意枚举；当前单 View3D 语义为「每工作区一个」（`findView3D()` 只看 `current()`） | **W2-00** |
| F-003 Workspace Host 职责偏多 | 成立（MEDIUM） | `src/ui/workspace_host.cpp` 实测 545 行（报告写约 546）：`HostState`、splitter、`hostPick`、`handleViewportInput`、`drawAreaMenu`、`drawTopBar`、视口分派、Splash、`WantCaptureKeyboard` 全在同一文件 | **W2-01 / W2-02** 拆分 |
| F-004 全局状态与 Editor Instance State 边界未建立 | 成立（MEDIUM） | 7 个已迁移编辑器绘制入口全部 `(void)instance`（`periodic_table.cpp:106`、`control_panel.cpp:553`、`energy_diagram.cpp:646`、`atom_view_2d.cpp:334`、`library_editor.cpp:37`、`orbital_panel.cpp:292`、`cloud_panel.cpp:96`）；`EditorInstanceState` 字段仅 `workspace_model.h` 与 `tests/` 使用 | **W2-00** 定规则 + `W2-04` / `W2-05` 落地 |
| F-005 非法 WorkspaceId 静默映射到 Atom | 成立（LOW） | `src/ui/workspace_model.cpp:55-59` `workspaceIndex()` 返回 -1；`:119-129` `workspace()` 用 `(idx >= 0) ? idx : 0`；`switchWorkspace` / `resetWorkspace` 正常拒绝非法值 | **W2-00** |

## 细节修正（不影响结论）

1. **F-001 的「滚动位置共享」不准确**：Energy 内部 `##levels` 是 ImGui 子窗口，宿主每区域 `PushID(areaId) + BeginChild("##w0_area")`，滚动偏移由各子窗口自身保存，并非 `EnergyDiagramState` 字段。真正共享的是行缓存、`lastHint` 与 `scrollToHomoFrames`（自动滚到 HOMO 的标志）。
2. **F-003 行数**：实测 545 行（非 546），职责判断成立。

## 已经记录/计划中的部分

- F-001 已在 `docs/development/reports/W1-06.md` 记为已知限制（"W2 再按实例细化"）。
- F-003 的 host 拆分方向与 `W2-01`/`W2-02` 原计划新增 `viewport_chrome` 的方向一致，现明确把 `viewport_input` 也拆出。
- F-002 的「模型允许放多个 View3D，单视口仅 host 策略」是 `W1-02` 计划原文明示的临时取舍；本次改为模型层统一约束。

## 复核时未做的事

- 未修改任何代码；未做 C++ 生命周期、OpenGL 状态隔离、化学数值的深度审查（审查报告第 5 节的风险项保留为后续独立核查方向，不阻塞 W2）。
- 复核只覆盖 `5a6d611` 基线。

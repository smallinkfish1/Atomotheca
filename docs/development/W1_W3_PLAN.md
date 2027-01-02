# W1–W3 细化任务包（T3-02 产出，待用户审批 D-10）

> 产出日期：2027-01-02。前置：W0 已 GO（`reports/T2-05.md`）；Q1–Q8 已确认（`DECISIONS_REQUIRED.md`，全选 A，D-05 Crystal 暂不设）。
> 状态：**D-10 已批准；W1 全部 DONE（W1-01..W1-11，2027-01-02 用户粗验通过；含粗验反馈修复 `7b3b5b4`）**；阶段 E 预览发版：**`v0.8.0-alpha1`**（版本 `0.8.0` + 后缀 `-alpha1`，发版说明见 `devlog` 分支 `day46-阶段E预览-新工作台骨架.md`；tag 由用户打）；**2027-01-02 用户要求把外部代码审查（基线 `5a6d611`）整改纳入 W2**：新增前置任务 **W2-00**（F-001/F-002/F-004/F-005），F-003 host 拆分并入 W2-01/W2-02（详见 `CODE_REVIEW_2027-01-02.md`）；下一步 **W2-00**（W2 9 任务 = W2-00 + W2-01..W2-08 / 5.5–8 开发日）。
> 配套：[EXECUTION_PLAN.md](EXECUTION_PLAN.md)、[TASK_PACKAGES.md](TASK_PACKAGES.md)、[DEPENDENCY_MAP.md](DEPENDENCY_MAP.md)、[DECISIONS_REQUIRED.md](DECISIONS_REQUIRED.md)。
> 通用规则：每任务写 `docs/development/reports/<TASK-ID>.md`，代码/报告提交 `dev-ui-blender`（worktree `../molecule-viewer-blender`），`main` 仅在用户同意时合并；`git add` 只列文件；不碰冻结项（`web/`、`web.yml`、`build.yml`、`src/app/input.cpp` 既有本地改动）；不建 tag、不改 `dev-ui-vim`/`devlog`。模型等级：`快速` / `均衡` / `强推理`；自主性：`AUTO` / `USER_GATE`。

## 0. 总览与估时（W0 后重估；**非承诺**）

| 批次 | 主题 | 任务数 | 估时 | 出口门槛 |
|---|---|---|---|---|
| **W1** | 工作台骨架 + 旧功能保底迁移 | 11（W1-01..W1-11） | 5–7 开发日 | 3 工作区可切换；区域可拆分/合并/调比例/换编辑器；旧功能在粗糙布局内全部可操作；0 warning、ctest 全绿、30 回归；用户 GUI 粗验 |
| **W2** | 功能迁移完成 + 视口交互（含审查整改） | 9（W2-00..W2-08；W2-00 审查整改 0.5–1 开发日） | 5.5–8 开发日 | 功能保全清单逐项通过；F3/`:`/Output；旧独立窗口路径与 `--legacy-ui` 删除；`command`/`mode` 单测按新动作更新全绿；用户 GUI 验收 |
| **W3** | 视觉/响应式/文档测试 | 6（W3-01..W3-06） | 3–5 开发日 | 主题/图标/TTF 字体/帮助/响应式；测试与文档/原理/release notes；用户最终验收 |
| **合计** | | **26** | **14–20 开发日**（中位 ~17；非承诺） | 阶段 E 仍目标 `1.0.0`；预览线 `0.8.0-alphaN`（Q7），tag 由用户打 |

- 自主性：26 个任务中 **25 个 `AUTO`**（AI 按验收自测 + 报告）；**用户门**：D-10 审批本包（W1 前）、W1/W2/W3 出口各一次 GUI 验收（每次约 10–20 分钟）、发版/tag（用户）。
- 模型等级分布：强推理 10（W1-02/04/05/06/07、W2-00/02/03/07、W3-01）；均衡 13；快速 3（W2-06、W3-06 等）。
- 并行性：W1 内 05/06/07 可并行（不同面板文件），但**同一 worktree 串行提交**更稳；W2 内 04/05 可并行。不建议多 agent 并行改同一文件。

## 1. W1 — 工作台骨架 + 旧功能保底迁移

**批次入口**：D-10 批准。**出口**：见 W1-11。

| ID | 任务 / 目标 | 依赖 | 允许修改范围 | 验收 / 测试 | 等级 / 自主 |
|---|---|---|---|---|---|
| **W1-01** | `app/layout` 补 `join(areaId)`（v1 仅兄弟叶子）：当前叶子保留 id 并取代父节点、兄弟叶子及其实例 id 销毁；兄弟是子树时拒绝；active 若指向被销毁兄弟则改为当前区域。补单测（join 成功/拒绝/active/rect 合法）。 | W0 | `src/app/layout.{h,cpp}`、`tests/test_layout.cpp` | 不 include ImGui/GL；`ctest` 全绿（layout 断言新增 ≥12）；0 warning；**预算复核**：现 342 行，join 后预计 ~380 > 350 熔断线 → 报告说明并申请把上限调到 ≤450（不引入新抽象）；30 回归不变 | 均衡 / AUTO |
| **W1-02** | 新增 `ui/workspace_model.{h,cpp}`：`WorkspaceState`（3 个工作区 Atom/Periodic/Energy + 预留 `Edit`：各自 `AreaTree`/`activeAreaId`/`instances: map<AreaId, EditorInstanceState>`；`nextAreaId`；会话级 `OutputLog` 500 行环形）；纯数据 `EditorInstanceState`（Properties 页签、Outliner 折叠/筛选、Output 滚动等）；split/close/join/setEditorType 后实例同步；切工作区 O(1) 保留状态；resetWorkspace；允许模型放多个 View3D 叶子（单视口仅 host 策略）。新增 `tests/test_workspace_model.cpp`（CTest 组 `workspace`，不链 ImGui/GL）。 | W1-01 | 新增 `src/ui/workspace_model.{h,cpp}`、`tests/test_workspace_model.cpp`、`tests/CMakeLists.txt` | 不变量全过：instances key == 叶子集合、active 恒指向现存叶、切工作区往返一致、关最后区域拒绝、join 仅兄弟；0 warning；ctest 8 组 | 强推理 / AUTO |
| **W1-03** | 新增 `ui/editor_registry.{h,cpp}`：`EditorType` 静态元数据表（显示名、图标占位字符、允许条件/绘制函数签名 `draw(rect, instance, env)`）、最小 6 色主题常量（背景/面板/文字/弱文字/选中/错误）放 `ui/theme_min.h`；固定 10 类编辑器，不做插件注册。 | W1-02 | 新增 `src/ui/editor_registry.{h,cpp}`、`src/ui/theme_min.h`（+ CMake） | 无 ImGui/GL 逻辑泄漏到 app 层；host 可通过表查名字/绘制入口；0 warning；ctest 全绿 | 均衡 / AUTO |
| **W1-04** | `workspace_host` 完整版：顶栏 28 px（`Atomotheca` + 工作区标签 `Atom/Periodic/Energy` + 预留 `Edit` 灰显）；按 `workspace_model` 的当前工作区画区域壳；区域头（名称 + 菜单 `Split Horizontal/Vertical`、`Join Areas`、`Change Editor ▸`、`Close Area`）；分隔条拖动；活动区域高亮；区域输入分派给 `editor_registry`；单 View3D 策略（下拉灰显/默认新区域 `Properties`）；`--w0-prototype` 标志暂沿用为「进入新工作台」入口（W1-11 再切默认）。 | W1-02、W1-03 | `src/ui/workspace_host.{h,cpp}`、`src/ui/viewport_rect.h`（如需）、`src/main.cpp`（原型分支改调新 host）、`CMakeLists.txt` | 0 warning；ctest 全绿；30 回归；无 `app_state.h` 新全局；GUI 行为在 W1-11 用户粗验收（AI 代码审查 + 纯逻辑测试覆盖） | 强推理 / AUTO |
| **W1-05** | 迁移 **Periodic** 编辑器：把 `ui/periodic_table.cpp` 的面板内容改为「在给定 rect 内绘制」的 `drawPeriodicEditor(rect, instance, ...)`（内容抽到现有窗口 wrapper 之外的公共函数，旧窗口 wrapper 在 W1 仍可给旧路径用）；编辑器背景/尺寸受 rect 限制，不读 `g_winW/g_winH`。 | W1-03、W1-04 | `src/ui/periodic_table.{h,cpp}`、`src/ui/workspace_host.cpp`（接绘制入口） | 旧路径外观/行为不变（同一内容函数）；新 editor 在 rect 内可滚动/操作；0 warning；ctest/回归不变 | 强推理 / AUTO |
| **W1-06** | 迁移 **Energy** 编辑器：`ui/energy_diagram.cpp` 同法拆出 rect 内绘制入口（保留 ASCII dump 函数不动）；能级点击/激发交互仍可用。 | W1-03、W1-04 | `src/ui/energy_diagram.{h,cpp}`、`workspace_host.cpp` | 同上；`--dump-levels`/`--dump-transition` 输出不变 | 强推理 / AUTO |
| **W1-07** | 迁移 **Properties / Orbital / Cloud / Schematic2D / Library**：`ui/control_panel.cpp` 内容按功能块拆成可在 rect 内绘制的函数（分子信息、渲染模式、标签开关、背景色、电荷/元素、轨道/电子云控件拆到对应块）；`ui/atom_view_2d.cpp` 改为 rect 内绘制（Schematic2D 编辑器）；新增 `ui/library_editor.*`（`assets/*.mol` 示例列表：点击加载，复用 `scene::loadMoleculeFile`）；旧 `drawControlPanel` 窗口 wrapper 继续给 legacy 路径调用同一批内容函数（保持行为等价）。 | W1-03、W1-04 | `src/ui/control_panel.{h,cpp}`、`src/ui/orbital_panel.{h,cpp}`、`src/ui/cloud_panel.{h,cpp}`、`src/ui/atom_view_2d.{h,cpp}`、新增 `src/ui/library_editor.{h,cpp}`、`workspace_host.cpp`、CMake | 所有旧控件在新编辑器 rect 内可用且取值范围/提示不变；旧路径仍可用；0 warning；ctest 全绿；`--dump*` 不变 | 强推理 / AUTO |
| **W1-08** | 3D 标签适配视口矩形：`drawAtomLabels` 改为在 View3D 区域 rect 内绘制（局部原点偏移 + `PushClipRect(rect)`，不溢出到相邻编辑器）；与 `render::drawView` 的视口矩形/投影一致。 | W1-04 | `src/ui/control_panel.cpp`（`drawAtomLabels`）、`src/ui/workspace_host.cpp`、`src/main.cpp` | 标签不乱飞/不越界（GUI 在 W1-11 验收）；无新全局；0 warning；ctest/回归不变 | 均衡 / AUTO |
| **W1-09** | 三工作区预置布局：`workspace_model` 初始化 `Atom`（左 View3D 0.65 + 右 Properties）、`Periodic`（左 Periodic 0.6 + 右 Properties）、`Energy`（左 Energy 0.55 + 右 Properties）；工作区标签点击切换；切回保留布局与实例状态；与 W1-04 接通。 | W1-02、W1-04 | `src/ui/workspace_model.{h,cpp}`、`workspace_host.cpp` | 单测：预置树合法、切工作区往返一致、实例状态保留；ctest 全绿 | 均衡 / AUTO |
| **W1-10** | Splash（Q2）：`cli::Options` 增加「是否显式给分子路径」标记（`--w0-prototype` 等标志不算）；无文件参数启动新工作台时显示可关闭 Splash 浮层（标题/版本、3–4 个示例文件、`Open…`、`About`、`Esc`/点击关闭）；关闭后进入 Atom 工作区（默认甲烷仍加载）。 | W1-04、W1-09 | `src/app/cli.{h,cpp}`、`src/ui/workspace_host.h/.cpp`（或新增 `ui/splash.*`）、`src/main.cpp` | `--help` 文本不变（除 W1-11 约定外）；有文件参数不显示 Splash；GUI 行为 W1-11 验；0 warning；`--version`/`--dump*` 不变 | 均衡 / AUTO |
| **W1-11** | W1 收尾：默认启动切到新工作台（无 `--w0-prototype` 也进；新增临时隐藏 `--legacy-ui` 保留旧界面供 W1 对照与回退，W2-07 删除）；`main.cpp` 目标 ≤ 220 行（当前 288，含 W0 原型旧分支，切默认时清理旧面板绘制调用或移入 legacy 适配）；写 `reports/W1-11.md` 功能保全自查（分子显示/旋转/缩放/拾取/电荷/元素/周期表/能级/轨道/云/2D/原子模型/晶体/标签/打开重载）；提交并交用户 GUI 粗验。 | W1-05..W1-10 | `src/main.cpp`、`src/ui/workspace_host.*`、`src/app/cli.*`、文档/报告 | 0 warning；ctest 全绿（含 workspace）；30 回归；旧快捷键兼容映射暂由 W1-04/W2-06 负责（W1 期间旧 `input.cpp` 键盘/鼠标捕获在默认 workbench 下仍被 `WantCapture*` 压住，`Ctrl+O` 保留临时可用）；用户粗验通过才进 W2 | 均衡 / **USER_GATE** |

### W1 功能保全清单（W1-11 自查 + W2-08 逐项打勾）
分子/晶体/2D 显示与旋转缩放拾取；118 周期表（含氧化态按钮、离子切换）；能级图（激发/回落）；轨道形状（9 种）；电子云；3D 原子模型；离子晶体 NaCl；标签（全部/选中）；轨道/云/原子/晶体互斥；打开/重载文件（含 `Ctrl+O` 临时旧对话框）；`--dump*`/`--version`/`--help` 逐字节不变；默认背景/显示参数初值不变。

## 2. W2 — 功能迁移完成 + 视口交互

**入口**：W1 用户粗验通过（已完成；tag `v0.8.0-alpha1` 已存在）。**出口**：见 W2-08。

| ID | 任务 / 目标 | 依赖 | 允许修改范围 | 验收 / 测试 | 等级 / 自主 |
|---|---|---|---|---|---|
| **W2-00** | **工作台状态模型与约束收口（外部代码审查整改，基线 `5a6d611`，详见 `CODE_REVIEW_2027-01-02.md`）**：① F-001：`drawEnergyEditor` 去掉文件级 `static EnergyDiagramState`，Energy 的实例私有状态（行缓存/`lastHint`/`scrollToHomoFrames`）归 `EditorInstanceState`（可加按编辑器状态子结构/指针），移除 `(void)instance`，多实例互不干扰；② F-002：`WorkspaceModel` 统一校验编辑器类型（拒绝不可用/预留类型；`editorAllowsMultiInstance`：View3D 每工作区至多 1 个），`split`/`setEditorType`/预置与后续恢复共用同一规则，host 菜单改调模型校验；③ F-005：新增显式 `findWorkspace(id)`（无效返回 `nullptr`），`workspace(id)` 对非法 ID 不再静默回退 Atom；④ F-004：明确并写下四层状态归属（Application/Session 共享 → Workspace → Area → Editor Instance 私有，写入 `ARCHITECTURE_REVIEW.md` 与 `workspace_model.h`），Energy 先落地，其余编辑器由 W2-04/W2-05 按规则迁；⑤ 补测试：非法 ID、多实例约束、Energy 两实例状态互不干扰、实例不变量。 | W1-11 | `src/ui/workspace_model.{h,cpp}`、`src/ui/editor_registry.{h,cpp}`、`src/ui/energy_diagram.{h,cpp}`、`src/ui/workspace_host.cpp`（仅菜单改调校验）、`tests/test_workspace_model.cpp`、`tests/test_editor_registry.cpp`、`ARCHITECTURE_REVIEW.md`、`docs/development/reports/W2-00.md` | 0 warning；ctest 全绿且新增断言覆盖 F-001/F-002/F-005（Energy 多实例状态独立、模型拒绝重复 View3D/不可用类型、`findWorkspace` 无效 ID 返回 nullptr）；30 回归不变；不新增 `app_state.h` 全局；报告 `reports/W2-00.md` | 强推理 / AUTO |
| **W2-01** | View3D 视口 chrome：区域头（视口菜单 `View / Fit / Labels`）、左侧工具条（最小：View/Select/Measure 占位或已有动作）、右侧 N 侧栏开关（含显示参数入口）、右上导航 gizmo（+X/+Y/+Z 轴指示，点击吸附视角）；标签叠加在视口内。**审查 F-003**：新增 `viewport_chrome.{h,cpp}`，并把顶栏/区域菜单绘制中至少一类从 host 拆出（如 `area_menu.{h,cpp}`），`workspace_host.cpp` 只留协调与接线，不再堆放新视口绘制/交互。 | W2-00 | `src/ui/workspace_host.*`、新增 `src/ui/viewport_chrome.{h,cpp}`、新增 `src/ui/area_menu.{h,cpp}`（如需）、`src/app/camera.h`（按需）、`src/main.cpp` | 0 warning；ctest 全绿；30 回归；报告记录 `workspace_host.cpp` 拆分前后行数（目标下降）；GUI 在 W2-08 用户验收 | 强推理 / AUTO |
| **W2-02** | 视口交互补全：Shift+MMB 平移（相机 target 偏移，状态放 `camera.h`/小结构，不新增 `app_state.h` g_*）、RMB 上下文菜单（聚焦原子/重置视角/显示标签）、导航 gizmo 点击切视角；滚轮/LMB 拾取保持 W0 语义；Esc 逐层（菜单→弹窗→焦点→清选择）不退出，退出走菜单/F3 `quit`。**审查 F-003**：把 `handleViewportInput`/`hostPick`/MMB/LMB 候选状态从 `workspace_host.cpp` 拆到新增 `src/ui/viewport_input.{h,cpp}`，host 只做每帧调用与模式协调。 | W2-01 | `src/ui/workspace_host.*`、新增 `src/ui/viewport_input.{h,cpp}`、`src/ui/viewport_rect.h`、`src/app/camera.h`、`tests/test_viewport.cpp` | 纯逻辑单测（局部坐标/平移矩阵/边界）；0 warning；ctest 全绿；30 回归；报告记录 host 拆分后行数 | 强推理 / AUTO |
| **W2-03** | 命令系统接入：`app/command.*` 纯逻辑进主程序；动作层从旧的 `panelOrder/openPanel` 改为 workspace/editor 动作（切工作区、聚焦/拆分编辑器、打开面板→切编辑器类型、`view/model/labels/rotate/charge/element/table/levels/orbital/cloud/crystal/molecules` 等映射）；`:` 默认隐藏命令条（`:` 呼出、Esc 收起；输入/补全/历史 UI 从 `dev-ui-vim` 按需移植或重写）；Output 编辑器显示回显/`E:`；`command`/`mode` 单测按新动作更新并全绿（27 条命令保持单一来源）。 | W2-00 | `src/app/command.{h,cpp}`、`src/app/command_table.cpp`、`src/ui/command_line.{h,cpp}`（新增，移植自 dev-ui-vim 或重写）、`src/ui/output_editor.*`（新增）、`src/ui/workspace_host.*`、`src/main.cpp`、`tests/test_command.cpp`、CMake | `command` 组保持并通过（断言按新动作调整，不减少覆盖）；0 warning；ctest 全绿；30 回归；GUI 留验收 | 强推理 / AUTO |
| **W2-04** | Properties 分页 + Outliner：Properties 拆为页签 `View / Atom / Orbital / Cloud / Crystal / Molecule`（内容复用 W1-07 块）；Outliner 编辑器（场景树：分子/晶体/元素、可见性眼睛、选中同步 `g_selected`/`g_atom`）；**审查 F-004**：页签/折叠/筛选等实例私有状态按 W2-00 规则存入 `EditorInstanceState` 扩展字段（不用 static/全局），多实例独立、会话数据共享。 | W2-00 | `src/ui/control_panel.*`、新增 `src/ui/properties_editor.*`、`src/ui/outliner.*`、`src/ui/workspace_model.{h,cpp}`（实例状态字段）、workspace_host、CMake、tests | 页签切换/眼睛开关/选中同步；多实例状态互不干扰（单测）；0 warning；ctest 全绿；GUI 验收 | 强推理 / AUTO |
| **W2-05** | Library / Output / Preferences 编辑器 + 文件流程统一：Library（示例文件 + 最近路径、点击加载/重载）；Output（`OutputLog` 显示、清除、滚动保留）；Preferences（简版：快捷键说明入口/主题信息/版本/关于）；Open/Reload/拖放统一走新 action（替换 `Ctrl+O` 旧对话框，`Ctrl+O` 作为兼容别名触发新 Open）；**审查 F-004**：`OutputLog` 为会话级共享，Output/Library 的滚动等实例状态存 `EditorInstanceState`（不用 static/全局）。 | W2-00、W2-03 | 新增 `src/ui/output_editor.*`、`src/ui/preferences_editor.*`、`src/ui/library_editor.*`、workspace_host、`src/app/scene.*`（如需要）、`src/main.cpp` | 打开/重载/拖放可用；0 warning；ctest 全绿；30 回归；GUI 验收 | 均衡 / AUTO |
| **W2-06** | 旧快捷键兼容别名 + 新输入统一：按 Q5（旧非冲突键 Space/Tab/P/L/O/C/V/A/I/N/E/`=`/`-`/Ctrl+O 保留为别名，`hjkl` 不保留）在新工作台输入层映射到对应动作，写入帮助/键位表；`src/app/input.cpp` 文件本身不改，仅移除 `input::attach` 调用与旧快捷键依赖（为 W2-07 铺路）。 | W2-03、W2-05 | `src/ui/workspace_host.*`、`src/main.cpp`、文档 | 快捷键逐项对照表；0 warning；ctest 全绿；30 回归；GUI 验收 | 均衡 / AUTO |
| **W2-07** | 删除旧路径（W2 出口门槛之一）：删除 `--legacy-ui`、旧 `main.cpp` 独立面板绘制分支、旧顶层窗口 wrapper；`src/app/input.cpp` **退出主目标编译**（文件保留不动，含 main 本地 Web 修复；不进入 W2 之后主程序）；如后续要删除该文件或动其 Web 段，另需用户批准。 | W2-04、W2-05、W2-06 | `src/main.cpp`、`CMakeLists.txt`、`src/ui/control_panel.*` 等（删旧 wrapper）、`workspace_host.*`、文档 | `grep` 确认主程序不再引用旧面板/旧 input；30 回归；ctest 全绿；0 warning；**删除前用户确认**（在 W2 出口验收里一并确认） | 强推理 / **USER_GATE**（删除旧路径确认） |
| **W2-08** | W2 收尾：功能保全清单逐项打勾（对照 §1 清单 + 新交互）；更新主文档/原理/release notes（`version: 0.8.0` 占位，等发版统一回填）；用户 GUI 验收（视口、F3、`:`、Properties、Outliner、Library/Output/Preferences、拖放、快捷键）；复核 W2-00 整改项（含审查 F-001..F-005 关闭证据）。 | W2-00..W2-07 | 文档/报告 | 清单全过；0 warning；ctest 全绿；30 回归；用户验收 | 均衡 / **USER_GATE** |

### W2-00 审查整改对照（来源：外部 AI 审查，基线 `5a6d611`；复核记录 `CODE_REVIEW_2027-01-02.md`）

| 审查 Finding | 复核结论 | 整改任务 |
|---|---|---|
| F-001 Energy Editor 无实例状态隔离（static `EnergyDiagramState`） | 成立（细节：共享的是行缓存/`lastHint`/`scrollToHomoFrames`；滚动偏移由 ImGui 子窗口保存） | **W2-00** |
| F-002 多实例约束只在 Host 菜单层（模型不校验） | 成立（当前单 View3D 为每工作区一个；`split`/`setEditorType` 接受任意类型） | **W2-00** |
| F-003 Workspace Host 职责偏多（545 行） | 成立 | **W2-01** 拆 `viewport_chrome`/`area_menu`（按需）；**W2-02** 拆 `viewport_input` |
| F-004 全局状态与 Editor Instance State 边界未建立（7 个 draw 均 `(void)instance`） | 成立 | **W2-00** 定四层状态归属规则（Energy 先落地）；**W2-04 / W2-05** 按规则迁移其余编辑器实例状态 |
| F-005 非法 WorkspaceId 静默回退 Atom | 成立（LOW） | **W2-00**（`findWorkspace` + 不再静默回退） |

## 3. W3 — 视觉 / 响应式 / 文档测试

**入口**：W2 用户验收通过。**出口**：见 W3-06（之后进入阶段 E 收尾/1.0.0 另议）。

| ID | 任务 / 目标 | 依赖 | 允许修改范围 | 验收 / 测试 | 等级 / 自主 |
|---|---|---|---|---|---|
| **W3-01** | 主题 v2：Blender 风石墨灰配色与层次（面板/区域/边框/选中/弱文字/错误/成功），间距与方角细边框统一，`ui/theme.*` 集中管理；替换 `theme_min.h`；不引第三方主题。 | W2-08 | `src/ui/theme.{h,cpp}`（新增）、`src/app/window.cpp`（样式初始化）、各 ui 绘制色彩处 | 视觉清单（用户 GUI）；无硬编码散落色值（grep 复核）；0 warning；ctest 全绿 | 强推理 / AUTO |
| **W3-02** | 图标集：自绘 16×16 ASCII/ImDrawList 矢量图标（编辑器类型、菜单项、工具条、眼睛/折叠等约 20 个），不搬 Blender GPL 素材；提供 `ui/icons.{h,cpp}` 绘制 API。 | W2-08 | 新增 `src/ui/icons.{h,cpp}`、CMake、引用处 | 图标清单逐项目视；0 warning；ctest 全绿 | 均衡 / AUTO |
| **W3-03** | 字体（Q4 已批）：引入一份小型开源 ASCII TTF（约 100–300 KB，SIL OFL 许可；记录来源/许可文件放 `assets/fonts/`）；启动加载与字号缩放；仅桌面（Web 预加载段落冻结，不改 `web.yml`）；失败回退内置字体。 | W2-08 | `assets/fonts/*`、`src/app/window.cpp`、`CMakeLists.txt`（拷贝资源）、文档 | 许可文件齐全；缺字体时回退；0 warning；ctest 全绿；GUI 视口/文字清晰 | 均衡 / AUTO |
| **W3-04** | 快捷键总表 + Help 编辑器 + 状态栏提示：Help 编辑器（快捷键表、鼠标操作、命令简表、schematic 说明）；状态栏（当前工作区/活动编辑器/选中数/提示消息）；旧快捷键别名可查。 | W2-08 | 新增 `src/ui/help_editor.*`、`workspace_host.*`、文档 | 快捷键表与实现一致（grep/单测对照）；0 warning；ctest 全绿 | 均衡 / AUTO |
| **W3-05** | 响应式与最小尺寸：1280×720 / 1600×900 / 1920×1080 / 小窗（≥640×480）检查与修正；顶栏/工作区标签/区域头/工具条/状态栏布局；最小编辑器 160×120 与分隔条 clamp；小窗可滚动/折叠而非溢出。 | W2-08 | `src/ui/workspace_host.*`、`src/ui/viewport_chrome.*`、`src/ui/theme.*`、`tests/test_layout.cpp`（边界补测） | 各分辨率用户目视通过；纯逻辑边界单测；0 warning；ctest 全绿 | 均衡 / AUTO |
| **W3-06** | 收尾：测试补齐（含 workspace/viewport/layout 边界）、5 份根文档 + README 同步、devlog 原理/发布说明（`version: 0.8.0`）、`W1–W3` 总结、用户最终 GUI 验收。 | W3-01..W3-05 | 文档/测试/报告 | 0 warning；ctest 全绿；30 回归；用户最终验收；发版/tag 由用户决定 | 均衡 / **USER_GATE** |

## 4. 依赖与关键路径

```text
D-10 审批
  └─ W1-01 → W1-02 → W1-03 → W1-04 ─┬─ W1-05 (Periodic)
                                     ├─ W1-06 (Energy)
                                     ├─ W1-07 (Props/Orbital/Cloud/2D/Library)
                                     ├─ W1-08 (labels clip)
                                     └─ W1-09 (workspaces presets)
  W1-05..W1-09 → W1-10 (Splash) → W1-11 (默认切换 + 功能自查) → 用户粗验
  → W2-00 (审查整改) → W2-01 → W2-02 → W2-03 → W2-04/W2-05 → W2-06 → W2-07(删旧路径, 用户确认) → W2-08(用户验收)
  → W3-01..W3-05 → W3-06(用户最终验收)
```

- 关键路径：`W1-01 → W1-02 → W1-04 → W1-07 → W1-11 → W2-00 → W2-01 → W2-02 → W2-03 → W2-07 → W2-08 → W3-01 → W3-05 → W3-06`。
- 可并行：W1-05/06/07/08/09 互不改同一文件（但同一 worktree 串行提交）；W2-04 与 W2-05 可并行（不同新文件）。

## 5. 需要用户确认的门（最小化）

| 门 | 时机 | 内容 |
|---|---|---|
| **D-10（已批准）** | W1 开工前 | 用户 2027-01-02 已批准全部 25 任务（含 layout 预算 ≤450、W1-11 默认切新工作台留 `--legacy-ui`）；同日用户要求追加 **W2-00 审查整改**（AUTO，共 26 任务），无需重新审批。 |
| W1 出口 | W1-11 后 | 约 10–15 分钟 GUI 粗验（3 工作区、Split/Join/Close、旧功能可用）。 |
| W2 出口 | W2-08 后 | GUI 验收 + 确认删除旧路径/`input.cpp` 退出编译（W2-07）。 |
| W3 出口 | W3-06 后 | 最终 GUI 验收；之后发版/tag/是否合并 `main` 由你定。 |

## 6. 不做什么（W1–W3 期间明确不做）

- 不做阶段 F（原子浏览增强）、P（GT 周期表）、G（分子编辑器）、H（晶体创建）、I（Web）；不设 Crystal 工作区（D-05）。
- 不做通用 GUI 框架/任意停靠/多 OS 窗口/布局持久化；不做角落拖动拆分（backlog）。
- 不改冻结项（`web/`、`web.yml`、`build.yml`、`input.cpp` 内容）；不建 tag；不改版本号直到用户要发预览（预览线 `0.8.0-alphaN`）。
- 不重写旧面板业务逻辑（迁移期只做「给定 rect 内绘制 + 状态归属」机械改造；内容重写属后续阶段）。

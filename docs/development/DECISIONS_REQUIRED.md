# 待人工决策清单（DECISIONS_REQUIRED）

> 配套：[EXECUTION_PLAN.md](EXECUTION_PLAN.md)、[TASK_PACKAGES.md](TASK_PACKAGES.md)、[DEPENDENCY_MAP.md](DEPENDENCY_MAP.md)。
> 状态词：`PENDING`（未决）/ `RESOLVED`（用户已定）/ `DEFERRED`（明确推迟到指定任务后再定）。
> 规则：AI 不替用户做产品/架构取舍；`PENDING` 项阻塞对应任务时，该任务标 `WAITING_USER` 而非擅自按默认执行。
> 你可以在任何时候按 `D-编号` 回复，例如“D-01..D-07 按推荐默认；D-08 届时再定”。

## 0. 当前状态总览

| ID | 问题摘要 | 类型 | 阻塞任务 | 当前状态 |
|---|---|---|---|---|
| D-01 | Q2 启动画面（Splash / 直接进 Atom 工作区） | 产品 | 影响 T3-02 与 W1（不阻塞 W0） | RESOLVED（2027-01-01 选 A） |
| D-02 | Q3 命令行 `:` 是否保留为隐藏命令条 | 产品/交互 | 影响 T3-02 与 W2（不阻塞 W0） | RESOLVED（2027-01-01 选 A） |
| D-03 | Q4 是否引入开源 ASCII TTF | 资源/许可 | 影响 W3（不阻塞 W0/W1） | RESOLVED（2027-01-01 选 A） |
| D-04 | Q5 旧快捷键保留 / `hjkl` 退场 | 交互 | 影响 T3-02 与 W2（不阻塞 W0） | RESOLVED（2027-01-01 选 A） |
| D-05 | Q6 工作区清单（是否加 Molecules 等；Crystal 暂不设） | 产品 | 影响 W1 预置布局（不阻塞 W0） | RESOLVED（2027-01-01 选 A；Crystal 暂不设） |
| D-06 | Q7 排期与 Blender UI 预览版本线 | 计划/发布 | 影响 T3-02、里程碑与版本号（不阻塞 W0） | RESOLVED（2027-01-01 选 A） |
| D-07 | Q8 同类编辑器重复打开与 `join` 范围 | 架构/交互 | 影响 T3-02 与 W1（不阻塞 W0） | RESOLVED（2027-01-01 选 A） |
| D-08 | W0 不通过 / 输入路由失败时的方案取舍（含是否解冻 `input.cpp`） | 架构 | 阻塞 W0 后续（仅在 T2-05/异常时触发） | RESOLVED（2027-01-02：W0 GO，未触发；Ctrl+O 按 A 接受为 W0 已知限制，不解冻 `input.cpp`） |
| D-09 | GitHub 手动前置未补齐时的处理（剩余 milestones / Project / Views） | 流程/范围 | 阻塞 T1-02（Batch 1 出口） | RESOLVED（2027-01-01 用户选 C：暂缓 tracker，Batch 1 = DEFERRED） |
| D-10 | 审批 W1–W3 细化任务包后再开工 | 计划 | 阻塞 W1 代码 | RESOLVED（2027-01-02 用户批准全部 25 任务 + 同意 layout 预算 ≤450 + 同意 W1-11 默认切新工作台留 `--legacy-ui`；同日用户要求追加 W2-00 审查整改，W1–W3 共 26 任务） |

**当前已确认、不再询问的事项**：W0 已 GO（2027-01-02）；Ctrl+O 已知限制按 A 接受（D-08 关闭）；Q1 布局方案 A（自研 `app/layout.*`，保持非 docking ImGui 1.90.9，不动 `build.yml`）；旧 Vim UI 成果保留（`dev-ui-vim` / `v0.7.0-alpha1/2` / `devlog`）；main 当前版本 `0.6.0`；W0 之前不写 W1–W3 代码；GitHub tracker 暂缓（2027-01-01，D-09 C）；**Q2–Q8（D-01..D-07）2027-01-01 全部选 A**：Atom 工作区 + 可关闭 Splash、保留隐藏 `:` 命令条、W3 引入小型开源 ASCII TTF、旧非冲突快捷键保留为别名 / `hjkl` 退场、工作区 Atom / Periodic / Energy（**Crystal 暂不设**，阶段 G `Edit`）、阶段 E 延长且预览线 `0.8.0-alphaN`、除 View3D 外允许同类编辑器多实例且 `join` 仅兄弟叶子。

---

## D-01 — Q2：启动画面怎么处理？

- **状态：RESOLVED（2027-01-01）— 用户选 A**：默认进 `Atom` 工作区；无文件参数时显示可关闭的 Splash（浮层，不是模式，W1 实现）。

- **背景**：原 Vim 启动页（Startup 模式）已随回退进入 `dev-ui-vim`，不在 main。Blender 式 UI 需要一个默认首屏；W1 开工前必须定。
- **选项**：
  - **A（推荐）**：默认进入 `Atom` 工作区（挂载默认分子 `assets/methane.mol`，与 v0.6.0 默认一致）；无文件参数启动时同时显示一个可关闭的 **Splash**（版本 / 示例 / Open / About，Esc 或点击关闭；关闭后进入 Atom 工作区）。Splash 只是浮层，不是模式。
  - **B**：不做 Splash，直接进入 `Atom` 工作区（没有首屏菜单；Open 用工具栏/Ctrl+O/拖拽）。
  - **C**：保留类似 Vim 的全屏启动页作为工作区（与 Blender 工作台观感一致性较差）。
- **推荐理由**：A 兼顾新用户发现性与 Blender 工作台「打开即工作区」的直觉；Splash 不引入新模式，成本低；B 最简单但缺省首屏入口。
- **未定影响**：W1 首屏启动逻辑、`Splash` 编辑器/浮层是否进入任务包；不影响 W0。

## D-02 — Q3：命令行 `:` 是否保留？

- **状态：RESOLVED（2027-01-01）— 用户选 A**：保留 `:` 为默认隐藏的快捷命令条，F3 搜索为主入口；复用 main 的命令解析/补全/历史纯逻辑，UI 外壳按需从 `dev-ui-vim` 移植或重写。

- **背景**：main 保留了命令纯逻辑（`app/command.*`、`command_table.cpp`、`app/mode.*` 与两个测试，27 条命令定义），但不在主程序编译；原 UI 输入框/动作层/主题在 `dev-ui-vim`。Blender 方案以 F3 搜索为主。
- **选项**：
  - **A（推荐）**：保留 `:` 为**默认隐藏**的快捷命令条（按 `:` 呼出，Esc 隐藏；F3 搜索为主入口），复用 main 的命令解析/补全/历史纯逻辑；UI 输入框等外壳按需从 `dev-ui-vim` 移植或重写。
  - **B**：完全取消 `:`，只留 F3 搜索；main 的 27 条命令纯逻辑不再接入主程序（是否保留测试由 D-06/后续决定）。
  - **C**：保留常驻命令行（类似原 Vim Shell 底部行）——与 Blender 观感冲突，不推荐。
- **未定影响**：W1/W2 是否移植 `command_line.*`/`theme.*`/动作层；T3-02 任务包范围。

## D-03 — Q4：是否允许引入开源 ASCII TTF 字体？

- **状态：RESOLVED（2027-01-01）— 用户选 A**：允许引入一份小型开源 ASCII TTF（`assets/fonts/` + 许可证），只在 W3 视觉阶段引入。

- **背景**：ImGui 内置字体（ProggyClean）在放大的 Blender 风格 UI 中观感与清晰度有限；引入 TTF 会新增一个随仓库/构建的二进制资源与许可证，且要处理 Web 预加载。
- **选项**：
  - **A（推荐）**：允许引入一份小型开源 ASCII TTF（约 100–300 KB，如 SIL OFL 许可），仅放入 `assets/fonts/` 并附许可证；**只在 W3 视觉阶段**引入，不影响 W0–W2。
  - **B**：不引入 TTF，继续使用 ImGui 内置 ASCII 字体。
- **未定影响**：W3 视觉任务是否需要准备字体资源、许可证文件、`CMake`/Web 预加载改动；不阻塞 W0/W1/W2。

## D-04 — Q5：旧快捷键保留清单与 `hjkl` 退场

- **状态：RESOLVED（2027-01-01）— 用户选 A**：旧非冲突快捷键尽量保留为兼容别名并写入帮助/键位表；`hjkl` 不保留；Esc 语义在 W1/W2 前给出明确映射。

- **背景**：v0.6.0 旧快捷键：`Space`（球棍/空间填充）、`Tab`（控制面板）、`P`（周期表）、`L`（能级图）、`O`（轨道）、`C`（电子云）、`V`（2D/3D）、`A`（原子模型）、`N`/`E`（核/壳层）、`I`（晶体）、`+`/`-`（电荷）、`Ctrl+O`（打开）、`Esc`（原清选择/退出）。`hjkl` 属于原 Vim 方案，从未进入 main。
- **选项**：
  - **A（推荐）**：旧非冲突快捷键尽量保留为兼容别名（在帮助/键位表中标注），新布局下可能改用 MMB/滚轮/工具条；`hjkl` 不保留；Esc 语义在 W1/W2 前给出明确映射（如关闭浮层/菜单/清选择，退出由菜单/F3 或窗口关闭）。
  - **B**：仅保留 `Space` / `+` `-` / `Ctrl+O` 等少数，其余由新 UI 取代。
  - **C**：全部旧快捷键强制保留且绑定不变（可能与新工作台交互冲突）。
- **未定影响**：T3-02 / W2 键位表、Help、键位冲突测试；不阻塞 W0。

## D-05 — Q6：工作区清单是否够用？

- **状态：RESOLVED（2027-01-01）— 用户选 A，并附注「crystal 先不弄」**：工作区 = `Atom` / `Periodic` / `Energy`（+ 阶段 G `Edit`）；Molecules/Library 作为工作区内编辑器；**Crystal 工作区暂不设**（现有 NaCl 晶体能力以后放到 Properties/View，不阻塞 W0）。

- **背景**：Blender 方案预置 3 个工作区：`Atom`（默认）、`Periodic`、`Energy`、（阶段 G 再预留 `Edit`）。现有旧面板还包括 Molecules 示例面板、2D 视图、轨道/电子云等（多数是 Properties/View 内容）。
- **选项**：
  - **A（推荐）**：3 个：`Atom` / `Periodic` / `Energy`，+ 阶段 G `Edit`；Molecules/Library 作为工作区内的编辑器而非独立工作区；**Crystal 暂不设**。
  - **B**：额外增加 `Molecules` 独立工作区（5 个 + `Edit`）。
  - **C**：其他划分（需你给出清单）。
- **未定影响**：W1 预置工作区布局树、迁移落点；不阻塞 W0。

## D-06 — Q7：排期与版本线

- **状态：RESOLVED（2027-01-01）— 用户选 A**：接受阶段 E 延长（W0 后重估、非承诺）与 F/P/G/H 顺延；阶段 E 仍目标 `1.0.0`；Blender UI 预览线另起 `0.8.0-alphaN`；W0 期间不改版本号、不打 tag。

- **背景**：阶段 E 原定 1.0.0 收口；已有历史 Vim 预览 tag `v0.7.0-alpha1`/`v0.7.0-alpha2`（保留）。当前 main 版本 `0.6.0`（无后缀）；Blender UI 的实际工期与预览版本线未定。
- **选项**：
  - **A（推荐）**：接受阶段 E 延长（W0 后重估、非承诺；基准 15–22 天），F/P/G/H 顺延；阶段 E 仍目标 `1.0.0`；**Blender UI 预览线另起 `0.8.0-alphaN`**（避免与已用的 `0.7.0-alpha1/2` 混淆）；W0 期间不改版本号、不打 tag。
  - **B**：沿用 `0.7.0-alpha3` 之后给 Blender UI（与历史 Vim alpha 预览混在一条版本线，不推荐）。
  - **C**：其他版本策略 / 排期调整（请说明）。
- **未定影响**：`CMakeLists.txt` `MV_VERSION_SUFFIX`、里程碑命名（GitHub 已建 `v1.0.0 · Stage E Blender UI`）、发布说明版本回填；不阻塞 W0。

## D-07 — Q8：重复打开同类编辑器与 `join` 范围

- **状态：RESOLVED（2027-01-01）— 用户选 A**：除 `View3D`（v1 host 限 1 个）外允许同类编辑器多实例（独立实例状态、共享会话数据）；`join` v1 仅合并同一父节点的兄弟叶子（兄弟是子树时禁用并留 backlog）。

- **背景**：Blender 方案 v1 只允许一个 `View3D`；其他编辑器类型是否允许同一工作区重复实例、区域合并 `join` 的范围未定。
- **选项**：
  - **A（推荐）**：除 `View3D`（v1 host 策略限 1 个）外，允许同一工作区出现多个同类编辑器（各自独立实例状态、共享会话数据）；`join` v1 仅合并同一父节点的兄弟叶子，兄弟是子树时菜单禁用并留 backlog。
  - **B**：每种编辑器全局单实例（实现更简单，但不能并排比较两个 Properties/Output）。
  - **C**：允许重复打开，但 `join` 也支持跨层几何邻接（W1 成本明显增加，不推荐 v1）。
- **未定影响**：`WorkspaceState` 实例映射、`AreaLayout::join` 语义、W1 任务包复杂度；不阻塞 W0（W0 只需 split/close/rect/hitTest）。

---

## D-08 — W0 不通过 / 输入路由失败时的方案取舍（条件触发）

- **状态：RESOLVED（2027-01-02）— W0 验收 GO，未触发**：用户确认 `Ctrl+O` 仍弹旧 `Open molecule file` 对话框，并选 **A：接受为 W0 已知限制**（不解冻 `src/app/input.cpp`；W1/W2 替换旧输入路径时一并解决）。A/B/C/D 候选仅留备查。

- **触发条件（任一）**：
  1. `WantCaptureMouse` 无法压住冻结的 `src/app/input.cpp` 旧鼠标回调（导致双旋转/误拾取/无法隔离）；
  2. 单全屏主窗口 + 绝对定位子区域的宿主流在 ImGui 焦点/裁剪/弹窗上不可行，备选「每区域一个 NoDeco 顶层窗口」也失败；
  3. `drawView` 的 GL 状态恢复无法在不破坏 ImGui/回归的前提下稳定；
  4. W0 时间盒（硬上限 1.5 天）到达仍无法打通关键验收项。
- **候选方案**：
  - **A**：仅授权解冻 `src/app/input.cpp` 的**最小片段**（如原型模式下增加输入旁路/条件返回，不动 Web 冻结段落），其余仍冻结；需你明确批准并评审 diff。
  - **B**：改用备选宿主方案（per-area 顶层 `NoDeco` 窗口；或固定布局不做拆分，保留工作区切换）。
  - **C**：暂停 W0，重新评估方案 B（ImGui docking 分支）或缩减目标（仅固定工作区、无自定义拆分）。
  - **D**：其他（你指定）。
- **推荐**：按失败点选择；若仅是 `input.cpp` 一行条件旁路可考虑 A（但必须你批准）；若宿主/焦点问题是根因则优先 B/C，不硬撑。
- **当前状态**：`PENDING`（仅在 W0 出现上述失败时触发；T2-04/T2-05 报告会给出证据与推荐）。

## D-09 — GitHub 手动前置的完成/缩减方式

- **状态：RESOLVED（2027-01-01）— 用户选 C**：暂缓 GitHub tracker 落地（Batch 1 = `DEFERRED`），不补建剩余 6 个 milestones / Project / Views，也不创建 12 条 issues；以本地文档 + `docs/development/` 跟踪，直接进入 Batch 2（W0）。
- **实际现状**：8 个自定义 labels 已建；milestone `#1 v1.0.0 · Stage E Blender UI` 已建；其余 6 个 milestones 与 Project 未建；Issues 0（连接器 `issue_write` 实测 `403 Resource not accessible by integration`，只读正常、无写权限；无 `gh` CLI / token）。
- **恢复条件（若以后启用）**：给连接器补 Issues（可选 Projects/Milestones）写权限或重新授权后，按 `docs/github-tracker-setup.md` §4 建 issues（当前 0 条，无重复）；`T1-02` / `T1-03` 保持 `DEFERRED`。

## D-10 — 审批 W1–W3 细化任务包

- **状态：RESOLVED（2027-01-02 用户回复「D-10 批准全部」）**
  - [x] 批准 W1–W3 全部 25 个任务包（W1 11 / W2 8 / W3 6；估 13–19 开发日，非承诺）。
  - [x] **2027-01-02 增补**：用户要求把外部代码审查（基线 `5a6d611`）整改纳入 W2 → 新增前置任务 **W2-00**（F-001/F-002/F-004/F-005，AUTO），F-003 host 拆分并入 W2-01/W2-02；W1–W3 共 **26 任务**（W1 11 / W2 9 / W3 6），估 14–20 开发日，无需重新审批。
  - [x] 同意 W1-01 把 `layout` 行数预算上限由 350 调到 ≤450（不引入新抽象）。
  - [x] 同意 W1-11 将默认启动切到新工作台并保留临时 `--legacy-ui` 到 W2-07 删除。
- **生效**：W1-01 可开工；W1 出口（W1-11 后）仍需用户 GUI 粗验。

---

## 附：不需要现在决策的假设（若你不同意再在开工前指出）

| ID | 假设 | 是否阻塞 |
|---|---|---|
| A-01 | W0 用隐藏标志 `--w0-prototype` 启用，默认仍 v0.6.0 界面；`--help` 不必列该标志 | 不阻塞；若反对请在 T2-02 前说 |
| A-02 | W0 为 0.5–1 天、硬上限 1.5 天；不做主题/字体/图标/旧面板迁移 | 不阻塞 |
| A-03 | 任务报告放 `docs/development/reports/<TASK-ID>.md`，随任务提交 | 不阻塞 |
| A-04 | W0 期间不推 main，只在 `dev-ui-blender` 提交；T2-05 GO 且你同意后再快进 main | 不阻塞 |
| A-05 | Q2–Q8 未定不阻塞 W0 编码，但阻塞 W1 开工与 T3-02 | 不阻塞 W0 |

## 附：回复模板

- 全默认：`D-01..D-07 按推荐默认；D-09 选 A（我这就去建）；D-08/D-10 后续再定`
- 或逐项：`D-01 B；D-02 A；D-03 B；D-04 A；D-05 A；D-06 A（预览线 0.8.0-alphaN）；D-07 A；D-09 B`
- 决策落档由 `T3-01` 执行；`D-09` 当前即可操作（与 Batch 0 无冲突）。

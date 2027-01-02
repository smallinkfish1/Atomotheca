---
doc: handover-report
last_updated: 2027-01-01
baseline_commit: f7e3e70
version: 0.6.0
---

# HANDOVER_REPORT — 交接与下一步

> 本文件回答「现在在哪、等谁决定什么、接下来按什么顺序做、哪些不能碰」。
> 接手前按 §7 顺序读文档；事实清单见 [PROJECT_INVENTORY.md](PROJECT_INVENTORY.md)，状态见
> [IMPLEMENTATION_STATUS.md](IMPLEMENTATION_STATUS.md)，架构/风险见 [ARCHITECTURE_REVIEW.md](ARCHITECTURE_REVIEW.md)，
> 验证基线见 [BUILD_TEST_BASELINE.md](BUILD_TEST_BASELINE.md)。

## §1 当前快照（2027-01-01 回退后）

- 仓库：`main` HEAD `f7e3e70`（`revert(ui): roll back main code to v0.6.0 baseline, keep command pure logic`），版本 `0.6.0`。
- 代码：**v0.6.0 基线** + 保留命令纯逻辑（`src/app/command.{h,cpp}`、`command_table.cpp`、`mode.{h,cpp}` 及 `tests/test_command.cpp`、`test_mode.cpp`；仅测试编译，不在主程序）。
- 分支：
  - `main` = `f7e3e70`：v0.6.0 代码 + 命令纯逻辑 + 已同步的主文档。
  - `dev-ui-vim` = `07ea1b5`：回退前 main，保留完整 D43–D45 Vim 式 Shell 代码与当时文档。
  - `dev-ui-blender` = `f7e3e70`（与 main 同基线，后续文档同步会继续 fast-forward）：Blender 式 UI 开发起点。
  - `devlog` = `ac3be39`：逐日原理 / 截图 / 发布说明（CI Release 正文来源），未动。
- 主文档已于 2027-01-01 同步到回退现状（README/AGENTS/5 份主文档）；旧计划原文仍在 `devlog/archive/`（只读历史）。
- 执行计划：`docs/development/`（14 任务包 / 4 批次）；**Batch 0 工程基线整理已做（T0-01..T0-04，报告在 `docs/development/reports/`）**；**Batch 1 GitHub tracker 暂缓**（用户 2027-01-01 决定；Issues 0 条，连接器无写权限）；**W0 DONE（2027-01-02 用户 GUI 验收 GO）**；**D-10 已批准全部 25 任务（W1–W3；2027-01-02 审查整改追加 W2-00，共 26 任务）**；**W1 全部 DONE（W1-01..W1-11，2027-01-02 用户粗验通过；默认新工作台 + 临时隐藏 `--legacy-ui`，报告 `reports/W1-01..11.md`）**；**阶段 E 预览版 `v0.8.0-alpha1` 已发布（tag/Release 已存在）**；**外部代码审查（基线 `5a6d611`）整改已纳入 W2 计划：下一步 W2-00 → W2-01**。**Q2–Q8 已于 2027-01-01 全部确认（选 A；D-05 Crystal 暂不设）**。
- 冻结未提交（保留不动）：`src/app/input.cpp` 的既有本地改动、`web/`、`.github/workflows/web.yml`。
- 版本 / tag：`CMakeLists.txt` `project(VERSION 0.6.0)`；已有 tag 保留：`v0.6.0`（`d49983b`）、历史 Vim 预览 `v0.7.0-alpha1`（`f5851d8`）/ `v0.7.0-alpha2`（`eca04c4`）；当前 main 未打新 tag。

## §2 最近完成

| 日期 / 范围 | 内容 | 提交 / 证据 |
|---|---|---|
| 2026-12-26 | D43–D45 Vim 式 Shell（主题、启动页、模式状态机、27 条命令、输入框/补全/历史、动作落地） | devlog `ac3be39`；main `c86f5ac`、`b426e20`；完整代码已在 `dev-ui-vim`（`07ea1b5`） |
| 2026-12-31 / 2027-01-01 | Blender 式 UI 对照方案 + 按 6 条评审修订（状态所有权、AreaLayout 范围、单 Viewport 策略、W0、工期重估、迁移优先、方案自身风险） | `1b2bae2`、`f604e79`；原文 `devlog/archive/atomotheca-ui-plans/blender-ui/plan-blender-ui.md` |
| 2027-01-01 | 文档精简为根目录 5 份主文档 + 108 行 AGENTS；旧计划归档 `devlog/archive/` | `333b296`、`07ea1b5` |
| 2027-01-01 | **代码回退到 v0.6.0**（保留命令纯逻辑）+ 建 `dev-ui-vim` / `dev-ui-blender` | `f7e3e70`；验证：0 warning、ctest 5/5、30 条回归、`--version` v0.6.0 |
| 2027-01-01 | 主文档同步到回退现状（本文件等 7 个文档） | 本次提交 `docs: sync main docs with v0.6.0 rollback baseline`（`git log --oneline -3`） |

## §3 当前阻塞与待决策（等待用户）

**Q2–Q8 已确认（2027-01-01，用户全部选 A；详见 [DECISIONS_REQUIRED.md](docs/development/DECISIONS_REQUIRED.md)）**（Q1 已确认 = 方案 A 自研 AreaLayout，不动 ImGui docking / `build.yml`）：

| # | 问题 | 已确认结论（2027-01-01，选 A） |
|---|---|---|
| Q2 | 启动画面 | 默认进 `Atom` 工作区；无文件参数时显示可关闭的 Splash（W1 实现） |
| Q3 | 命令行 `:` | 保留为默认隐藏的快捷命令条，F3 搜索为主；复用 main 命令纯逻辑 |
| Q4 | 字体 | 允许小型开源 ASCII TTF，仅 W3 引入 |
| Q5 | 快捷键 | 旧非冲突键保留为兼容别名；`hjkl` 不保留 |
| Q6 | 工作区清单 | `Atom` / `Periodic` / `Energy`（+ 阶段 G `Edit`）；**Crystal 暂不设**（用户注：crystal 先不弄）；Molecules/Library 作为编辑器 |
| Q7 | 排期与版本线 | 接受阶段 E 延长与 F/P/G/H 顺延；阶段 E 仍目标 `1.0.0`；Blender UI 预览线另起 `0.8.0-alphaN`；W0 期间不改版本号/不打 tag |
| Q8 | 同类编辑器与 `join` | 除 View3D（v1 限 1 个）外允许同类多实例（独立实例状态、共享会话数据）；`join` v1 仅兄弟叶子 |

**用户侧待办**
- ~~回答 Q2–Q8~~（2027-01-01 已确认）。
- ~~T2-05 W0 GUI 验收~~ **已完成（2027-01-02 GO）**；下一步待办：**审批 W1–W3 细化任务包（D-10，已产出 `docs/development/W1_W3_PLAN.md`）**：回复批准全部 / 只批准 W1 / 修改意见。
- GUI 自查（如需）：`./build/molecule_viewer`（本环境无显示服务器，AI 未跑 GUI）；操作/键位见 README 与 `--help`。
- 版本 tag：当前 main 版本 `0.6.0`，不自动打 tag；`v0.6.0` 已存在历史 tag；如要为回退基线打新 tag 需另行命名（用户决定）。
- Windows 实机运行验证（历史未做）。

## §4 下一步（按顺序，不跳步；在 `dev-ui-blender` 分支进行）

先切分支：`git switch dev-ui-blender`（与 main 同步时先 `git merge --ff-only main` 或快进）。Blender UI 代码只进 `dev-ui-blender`，不直接改 main / `dev-ui-vim`。W0 起使用独立 worktree `../molecule-viewer-blender`（检出 `dev-ui-blender`）。

> **2027-01-02 更新**：W0 已 GO（T2-05 DONE）；D-10 已批准、W1 已完成；W1–W3 任务包 26 任务（含审查整改 W2-00，[docs/development/W1_W3_PLAN.md](docs/development/W1_W3_PLAN.md)）；**下一步 W2-00 → W2-01**。

> **2027-01-01 更新**：详细任务拆分见 [docs/development/EXECUTION_PLAN.md](docs/development/EXECUTION_PLAN.md) 与 [TASK_PACKAGES.md](docs/development/TASK_PACKAGES.md)；GitHub tracker（Batch 1）按用户决定暂缓；W0 按 `T2-01..T2-05` 执行，不依赖 Q2–Q8。Q2–Q8 在 W1 开工前定稿（`DECISIONS_REQUIRED.md` D-01..D-07）。

1. ~~等用户回答 Q2–Q8~~ **已完成（2027-01-01，全 A；见 §3 与 DECISIONS_REQUIRED.md）**；W0 按 T2-02..T2-05 推进，W1–W3 细化任务包按已确认答案产出；旧 Vim 计划（D46–D49）不再恢复。
2. **先做 W0 原型验证（决策门，不是可交付 UI）**：时间盒 0.5–1 个开发日，**硬上限 1.5 天**；不进 Release 说明、不迁旧面板、不做主题/图标/字体。
   最小范围：`app/layout.{h,cpp}` 最小组（叶子/切分 + `split` / `close` / `setRatio` / `computeRects` / `hitTest` + 3–5 条单测，加入 CTest 组 `layout`）；
   最小 `workspace_host`（全屏宿主 + 28 px 顶栏 + 左 3D 视口约 60% 宽 + 右占位 + 可拖分隔条 + 区域菜单 Split/Close）；
   非全屏 3D 视口（`render::drawView(rectPx, view, projection)` 雏形 + scissor/viewport + 按矩形宽高比的投影）；
   视口内 MMB 环绕 / 滚轮 / LMB 拾取（局部坐标），视口外不生效；右侧临时 `InputText` 验证焦点与快捷键隔离。
   6 项验收必须逐条给结论：① ImGui 宿主方式选型（先试单全屏 `NoDecoration` 主窗口 + 绝对定位 `BeginChild`，记录选定方案）；
   ② 裁剪与重绘（缩窗 500×350、拖分隔条不溢出/无残影，标签 `PushClipRect`）；③ 输入路由（`WantCaptureKeyboard` 与 **`WantCaptureMouse`**
   能否压住冻结的 `input.cpp` 旧回调；**压不住就停下报告，不擅自改冻结文件**）；④ GL 状态与 HiDPI（逻辑矩形→帧缓冲像素换算单测 scale=1/2、Y 翻转；
   `drawView` 后 ImGui 不错位）；⑤ 相机比例（500×350 与 300×700 球仍正圆）；⑥ 拾取坐标（四角/中心命中一致；`worldToScreen`→`makeRay` 往返误差 <1 px）。
3. **W0 决策门**：通过 → 按实测重估 W1–W3（原基准 W0 0.5–1 + W1 5–7 + W2 5–7 + W3 3–5，总计约 15–22 天，非承诺）并写入主文档后开工；
   不通过 → 带着具体阻塞回来与用户选替代方案（候选：per-area 顶层无装饰窗口宿主、砍拆分只留固定工作区、重新评估方案 B），不硬撑。
4. **W1–W3 迁移硬顺序**：功能保全（旧能力全部可达、行为等价）→ 基础布局可用 → 视口交互（MMB/滚轮/LMB/RMB/F3）→ 视觉打磨（主题/图标/字体，仅 W3）
   → 可选手势（角落拖动拆分，成本 >1 天即砍）。W1–W2 禁止投入图标集/字体/主题精修/动效；W2 结束门槛 = 功能保全清单全打勾 + 删除旧面板独立窗口路径。
5. 命令纯逻辑：main 的 `app/command.*` / `command_table.cpp` / `app/mode.*` 保留；W1/W2 按 Q3 决定是否从 `dev-ui-vim` 移植 `ui/command_line.*`、`ui/shell_actions.*`、`ui/theme.*` 或重写；不要整分支反向合入 `dev-ui-vim`（会把旧 Vim Shell 带回 main）。
6. 不插队：f 轨道形状、点云跟随原子、GT 周期表（S-P）、分子编辑器（S-G）、晶体创建（S-H）、Web（S-I）等 UI 方向和排期确认后按新计划推进。

## §5 不要做 / 雷区

- **不要按旧 Vim 计划继续 D46**；不要把 `dev-ui-vim` 整分支合并回 main；不要修改 `dev-ui-vim` / `devlog` 分支内容。
- **不碰冻结项**：`src/app/input.cpp`（保留既有本地改动，不提交、不修改，除非用户明确解冻）；`web/`、`.github/workflows/web.yml`；`build.yml` 归用户维护不擅改。
- **不自动打 tag**、不 force push、不改写已推送历史；推送仅按既有授权用指定 SSH 命令；`git add` 只列文件，**禁止 `-A`**。
- **不自动启动可见 GUI / 截图**；无法验证的 GUI 项写清 `UNVERIFIED` 并把预期结果写进 devlog 让用户自查。
- **不新增全局状态**：Blender 方案新子系统自持状态（`WorkspaceState` / 实例状态 / host 瞬态）；不做全局大重构。
- **不动归档原文**：`devlog/archive/` 只读；`devlog` 分支的 `principles/` 与 `releasenotes/` 流程照旧保留（见 AGENTS.md）。
- **不 `rm -rf build/`**；全新构建用 `cmake-build-*` 目录；不改用户系统包 / 个人目录 / `.workbuddy` 项目数据。
- **不借迁移重写业务**：旧面板先机械包进 rect 保证可用，不顺手改其内部逻辑。
- **不伪造验证**：未跑测试不写通过；新增告警视为未完成；不为了过测试改正确预期或删旧功能。

## §6 关键风险 watchlist（详见 ARCHITECTURE_REVIEW §6）

| ID | 一句话 | 当前动作 |
|---|---|---|
| W-06 | `WantCaptureMouse` 能否压住冻结 `input.cpp` 的鼠标回调**从未实测** | W0 第 3 项专测；失败即停并上报 |
| W-01 / W-04 | 自研布局滑向通用 GUI 框架；单视口假设被写进模型/接口 | 守 ARCHITECTURE_REVIEW §5 封闭清单与行数预算；模型/接口按 0..N 视口设计并单测 |
| W-02 / W-05 | 迁移量是真正大头（旧面板约 2400 行按独立窗口/像素写死）；旧 Vim UI 仍在 `dev-ui-vim` | 每个编辑器 DoD 含删旧路径；W0 后单列迁移重估；机械改造优先；不反向合入 Vim 分支 |
| W-03 | 借 UI 重做冲动重构全局状态 | 只禁新增、不全面重构；WorkspaceState 自持工作区/实例/瞬态 |
| W-07 | `drawView` GL 状态恢复不干净破坏 ImGui | W0 第 4 项验证；状态成对保存/恢复 |
| W-09 / W-11 | 文档漂移/虚假完成；Q2–Q8 已确认（2027-01-01，全 A） | 每任务更新主文档 + 证据；W1 按已确认答案细化任务包 |
| W-08 / W-10 | 工期被当承诺；Windows/MSVC 告警与 ASCII 回退 | 完成以验收清单为准；ASCII 0 扫描 + Linux 0 warning，Windows 交 CI |

另有两项科学表述缺口（`ARCHITECTURE_REVIEW` D-05 / D-06）：键推断来源（文件键表 vs 共价半径启发式）在 UI 上不可见；
2D 玻尔视图与未来电子动画/能层缩放需显式标注 `schematic`。

## §7 接手快速路径

1. 读文档顺序：`AGENTS.md` → 本文件 → `IMPLEMENTATION_STATUS.md` §1/§2/§6 → `ARCHITECTURE_REVIEW.md` §2/§5/§6 → `BUILD_TEST_BASELINE.md` §1–§4 → `PROJECT_INVENTORY.md` 按需查。
   旧细节才查 `devlog/archive/`（只读参考，非规范）；Vim UI 代码对比看 `dev-ui-vim` 分支。
2. 开工前检查：`git status --short`（确认冻结项仍在、无意外改动）；`git branch -vv`；`./build/molecule_viewer --version`（应为 `v0.6.0`）。
3. 验证命令：`cmake --build build -j$(nproc)`（0 warning）→ `ctest --test-dir build --output-on-failure`（5/5）→ 按
   [BUILD_TEST_BASELINE.md](BUILD_TEST_BASELINE.md) §4 跑 30 条回归 + `--dump-cache-stats` → §5 静态检查。
4. 收尾义务：更新受影响的主文档（通常是 `IMPLEMENTATION_STATUS` + 本文件 + 视情况 `PROJECT_INVENTORY`/`ARCHITECTURE_REVIEW`/`BUILD_TEST_BASELINE`）；
   功能/操作变化时同步 `README.md`；按 devlog 约定写 `principles/dayNN-*.md` 与 `releasenotes/dayNN-*.md`（`devlog` 分支 worktree）；
   提交信息 `feat|fix|docs|refactor(scope): 摘要`，代码与文档分开提交，按授权推送；任务报告写 `docs/development/reports/<TASK-ID>.md`（GitHub tracker 暂缓）。
5. 一次只推进用户指定的一项/一天；不确定的科学/架构/计划问题先提出并给选项，不擅自改方向。

## §8 验证边界声明（当前环境）

- 可验证：Linux 编译（0 warning）、CTest 5 组、30 条 CLI 回归、静态检查、纯逻辑单测、文档内链接与一致性。
- **不可验证**：GUI 视觉与鼠标/键盘交互（无显示服务器）、Windows MSVC 运行、macOS、Web/WASM（冻结）、发布流水线实跑。
  这些项在文档中一律标 `UNVERIFIED`，并在需要时给出用户自查步骤与预期结果；不得写成已验证。

## §9 GitHub tracker

**2027-01-01 用户决定暂缓（Batch 1 = `DEFERRED`）**：任务与技术债跟踪改以本地文档 + `docs/development/`（任务包与 `reports/`）为准。
- 已建：8 个自定义 labels（`epic`、`task`、`tech-debt`、`area: ui`、`area: layout`、`area: render`、`needs-decision`、`blocked`）；Milestone `#1 v1.0.0 · Stage E Blender UI`。
- 未建：其余 6 个 Milestones、Project `Atomotheca Roadmap`、12 条 Issues（E-1、E-2、W0–W3、TD-1..5、DOC-1 均未创建，Issues = 0）。
- 原因：连接器 `issue_write` 返回 `403 Resource not accessible by integration`（只读可用、无 Issues 写权限），且无 milestone/project 创建接口；本机无 `gh` CLI / token。
- 恢复方式：给连接器补 Issues 写权限（可选 Projects/Milestones）后按 [docs/github-tracker-setup.md](docs/github-tracker-setup.md) §4 创建，再把编号回填到本节。

---
doc: development-execution-plan
date: 2027-01-01
status: planning-only (no source edits, no GitHub writes, no git commits this round)
repo_baseline: main c5a9ad9 / code 0.6.0 + retained command pure logic
---

# 开发执行计划（EXECUTION_PLAN）

> 本文件是后续开发的总编排：批次、任务数、执行顺序、分支策略、统一门禁与模型分级。
> 任务细节见 [TASK_PACKAGES.md](TASK_PACKAGES.md)，依赖图见 [DEPENDENCY_MAP.md](DEPENDENCY_MAP.md)，
> 待人工决策见 [DECISIONS_REQUIRED.md](DECISIONS_REQUIRED.md)。
> 范围顺序：**工程基线整理 → GitHub Tracker 落地 → Blender UI W0 原型 → W0 通过后再规划 W1–W3**。
>
> **执行状态（2027-01-01）**：Batch 0（T0-01..T0-04）已执行，报告见 `reports/`；**Batch 1（GitHub tracker）按用户决定 `DEFERRED`**（T1-01 部分完成：8 labels + milestone #1；T1-02 因连接器 `403 Resource not accessible by integration` 无写权限未执行；T1-03 改为记录暂缓）；2027-01-02：**W0 已 GO（T2-01..T2-05 DONE）**；Batch 3 的 **T3-02 已产出 W1–W3 细化任务包**（[W1_W3_PLAN.md](W1_W3_PLAN.md)：26 任务，含 2027-01-02 审查整改追加的 W2-00，估 14–20 开发日，非承诺）；D-10 已批准、W1 已完成，W2 从 W2-00 开工。

## 1. 结论摘要

- **总任务数：14 个 Task Package**；分为 **4 个批次**（Batch 0–3）。
- **10 个可完全自主执行**（AI 无需架构/产品决策即可完成；其中 T1-02/T1-03 仍需等 T1-01 手动前置完成）。
- **1 个必须由用户手动操作**：`T1-01`（补建剩余 Milestones、Project 与 Views）。
- **3 个需要用户决策/验收/审批**：`T2-05`（W0 六项 GUI 验收与 GO/NO-GO）、`T3-01`（回答 Q2–Q8）、`T3-02`（审批 W1–W3 细化任务包）。
- 本轮只读仓库并产出 `docs/development/` 4 份规划文档；**不修改源码、不创建/修改 GitHub Issue、不提交 Git**。
- 现有 Vim UI 历史成果（`dev-ui-vim` 分支 `07ea1b5`、`v0.7.0-alpha1/2` tag、`devlog` 分支）**原样保留**，任何任务都不得删除/改写。

## 2. 当前事实基线（2027-01-01 已读取验证）

| 项 | 事实 |
|---|---|
| Git | 工作目录在 `main`，HEAD `c5a9ad9`（docs 提交）；`dev-ui-blender` = `c5a9ad9`；`dev-ui-vim` = `07ea1b5`；`devlog`（worktree `../molecule-viewer-devlog`）= `ac3be39` |
| 工作区 | ` M src/app/input.cpp`（既有冻结本地改动）；未跟踪 `web/`、`.github/workflows/web.yml`、`outputs/`（工具产物）；均不得擅自提交 |
| 代码 | v0.6.0 回退基线 + 仅测试编译的命令纯逻辑（`src/app/command.{h,cpp}`、`command_table.cpp`、`mode.{h,cpp}`、`tests/test_command.cpp`、`tests/test_mode.cpp`）；不存在 `app/layout.*`、`ui/workspace_host.*`、`ui/viewport_rect.h` 等 Blender UI 实现 |
| 版本 / 测试 | `CMakeLists.txt` `project(VERSION 0.6.0)`；`--version` → `Molecule Viewer v0.6.0`；CTest 5/5（6457 + 48 + 28170 + 675 + 18）；30 条 CLI 回归 29 条与 D41 基线逐字节一致 + `--dump-levels U` 正常 |
| Tag | `v0.6.0`、`v0.7.0-alpha1`、`v0.7.0-alpha2` 等 12 个 tag 保留；当前 main 未打新 tag |
| 主文档 | `AGENTS.md`、5 份根目录主文档、`README.md` 已同步到 v0.6.0 回退现状；`docs/github-tracker-setup.md` 已入库（`c5a9ad9`） |
| GitHub（连接器只读核对） | Labels：默认 10 个 + 自定义 8 个已存在（`epic`/`task`/`tech-debt`/`area: ui`/`area: layout`/`area: render`/`needs-decision`/`blocked`）；Milestones：仅 `v1.0.0 · Stage E Blender UI`（#1），其余 6 个未建；Issues：0；Project/Views：连接器不可见，需用户确认是否已建 |
| 环境边界 | Linux 可编译/run CLI/CTest；**无显示服务器，AI 不能验证 GUI**；Windows/MSVC、macOS、Web 未实机 |

## 3. 不可变约束（所有任务共同遵守）

1. **保留历史成果**：不得删除或改写 `dev-ui-vim`、`devlog` 分支，不得删除/移动/重命名任何 tag，不得 force push、不得 `reset --hard`、不得改写已推送历史；不把 `dev-ui-vim` 整分支合回 main。
2. **不得破坏性 Git**：只用 `git add <明确文件>`、普通 `commit`、普通 `push`（fast-forward only）、`git switch`/`git worktree`；禁止 `git add -A`、禁止 `git clean -fdx`、禁止删除构建目录（用新的 `cmake-build-*` 目录）。
3. **冻结项**：`src/app/input.cpp` 的既有本地改动、`web/`、`.github/workflows/web.yml`、`build.yml` 不提交/不修改（除非用户在 `DECISIONS_REQUIRED` 明确解冻）；`outputs/` 与 `.workbuddy/` 不提交。
4. **分支纪律**：`main` 保持 v0.6.0 基线；W0 代码只在 `dev-ui-blender` 独立 worktree 中提交；`main` 仅在用户同意的检查点 fast-forward。
5. **以代码为准**：不得仅凭旧计划/归档文档判断功能存在；每项任务开工前按 `AGENTS.md` 与 `BUILD_TEST_BASELINE.md` 检查当前代码与基线，归档文档只作参考。
6. **测试与报告**：每个任务完成后必须跑规定验证、提交 Git（本规划轮除外）、生成结构化报告 `docs/development/reports/<TASK-ID>.md`；失败不得伪报通过。
7. **BLOCKED 规则**：同一问题连续 2 次修复失败、或触发任务包中「停止条件」时，停止重试，把状态标为 `BLOCKED` 并提交阻塞报告（现象、复现步骤、已尝试方案、需用户决策的选项）。不得无限重试。
8. **不做未授权扩展**：每个任务严格限制在 `TASK_PACKAGES.md` 的 Allowed Scope 内；需要越界时先停下询问或记入 DECISIONS_REQUIRED。

## 4. 批次与执行顺序

| 批次 | 名称 | 任务 | 出口门槛 |
|---|---|---|---|
| **Batch 0** | 工程基线整理 | T0-01、T0-02、T0-03、T0-04（4 个） | 基线审计/构建/测试/文档一致；`dev-ui-blender` 独立 worktree 就绪；保护引用快照已记录 |
| **Batch 1** | GitHub Tracker 落地（**DEFERRED**，2027-01-01 用户决定） | T1-01（人工）、T1-02、T1-03（3 个） | 暂缓：不建剩余 milestones/Project/Views，不建 issues；现状与恢复步骤见 HANDOVER §9（出口豁免） |
| **Batch 2** | Blender UI W0 原型验证 | T2-01、T2-02、T2-03、T2-04、T2-05（5 个） | 最小 layout + host + 区域渲染 + 视口输入可编可测；6 项 W0 验收单逐条有结论；用户给出 GO/NO-GO |
| **Batch 3** | W0 决策与 W1–W3 规划 | T3-01、T3-02（2 个） | Q2–Q8 决策落档；W1–W3 细化任务包获用户审批 |

批次内顺序与可并行点：

- Batch 0：`T0-01 → T0-02 → T0-03 → T0-04`（T0-02 可在 T0-01 报告初稿后启动；T0-04 必须在 T0-03 之后，保证 worktree 基于最新 main）。
- Batch 1（**DEFERRED**，2027-01-01 用户决定暂缓）：`T1-01 → T1-02 → T1-03` 不执行（按 `DECISIONS_REQUIRED.md` D-09 选 C），Batch 1 出口豁免，直接进入 Batch 2。
- Batch 2：`T2-01 → T2-02 → T2-03 → T2-04 → T2-05`；T2-03 依赖 T2-02 的 host 骨架，T2-04 依赖 T2-03；T2-05 需要用户 GUI 验收。
- Batch 3：`T3-01`（用户给答案后可先执行落档，与 W0 无代码冲突）与 `T2-05` 均满足后才能 `T3-02`。
- 关键路径（2027-01-01 起跳过暂缓的 Batch 1）：`T0-01 → T0-02 → T0-03 → T0-04 → T2-01 → T2-02 → T2-03 → T2-04 → T2-05（用户验收）→ T3-02`。
- 时间盒：W0 合计 0.5–1 开发日，**硬上限 1.5 天**（含 T2-01..T2-04 编码与 AI 侧验证；用户 GUI 验收另计）。到上限未打通 → 走 `T2-05` 的 NO-GO 分支。

## 5. 任务包规范

每个任务包必须包含（详见 TASK_PACKAGES.md）：

- **目标**：一句话可验收的结果。
- **前置依赖 / 分支**：依赖任务 ID、所在分支。
- **允许修改范围**：精确到文件/目录；其他一律禁止。
- **执行步骤**：最小必要步骤，不重写无关代码。
- **验收标准**：可勾检查项（功能、边界、无回归）。
- **测试要求**：具体命令与期望输出；结构/静态检查。
- **交付物**：代码/测试/文档/报告/commit。
- **自主性与人工门**：`AUTO` / `USER_ACTION` / `USER_GATE`。
- **模型能力等级**：`快速` / `均衡` / `强推理`（定义见下）。
- **停止条件 / BLOCKED 处理**。

### 5.1 模型能力等级定义

| 等级 | 适用任务 | 判据 |
|---|---|---|
| **快速** | 机械验证、状态记录、清单核对、简单文档回填 | 步骤确定、无需设计取舍、失败可立即看出 |
| **均衡** | 有明确规格的实现、单测编写、结构化内容创建（如建 issue）、常规文档同步与复盘 | 需要一定代码理解与多步编辑，但设计已给定 |
| **强推理** | 原型架构、ImGui/GL 集成、输入路由、跨模块规划 | 存在未决细节、边界条件多、需要推理与权衡，失败代价高 |

### 5.2 结构化报告模板（每任务结束写入 `docs/development/reports/<TASK-ID>.md`）

```markdown
# <TASK-ID> — <标题>
## STATUS
DONE / BLOCKED / WAITING_USER / NO_CHANGE
## COMMIT
<短 hash>（或"无"及原因）
## CHANGED
- 修改/新增文件（精确路径）
## VERIFICATION
- 运行的命令 + 关键结果（checks 数、exit code、0 warning 等）
- 未运行的项与原因（UNVERIFIED）
## DECISIONS / BLOCKED
- 是否触发人工决策；阻塞原因、复现步骤、已尝试方案、可选方案
## NEXT
- 下一任务 ID 与所需前置
```

### 5.3 标准门禁（除任务另有说明，每任务都要过）

- 构建 0 warning（GCC 14.2.0，Linux Release；新目录或增量）；
- `ctest --test-dir build --output-on-failure` 全绿（当前 5 组；加入 `layout` 后为 6 组）；
- 涉及代码修改时：30 条 CLI 回归（29 条与 D41 基线逐字节一致 + `--dump-levels U`）、`--dump-cache-stats` exit 0；
- 静态检查：glad include 恰好 3 行；`nlohmann/json.hpp` 仅 3 文件；源码字符串非 ASCII = 0；`git diff` 仅限允许范围；
- 文档修改：内部链接检查通过；不改归档原文；不改历史声明；
- 每次推送前确认：不打包冻结文件、不带 `-A`、不 force。

## 6. 分支与提交策略

### 6.1 分支地图

| 分支 | 用途 | 谁写 |
|---|---|---|
| `main` | v0.6.0 基线 + 已同步文档；集成基线 | Batch 0/1 的文档、T1-03；W0 通过并经用户同意后才 fast-forward |
| `dev-ui-vim` | 历史 Vim Shell（`07ea1b5`） | **只读保留**，任何任务不改 |
| `dev-ui-blender` | Blender UI 开发分支；W0 起代码与报告在此提交 | 从 T0-04 起用独立 worktree `../molecule-viewer-blender` |
| `devlog` | 逐日原理/截图/releasenotes | 本计划各任务不改；后续发版/每日记录按既有约定维护 |

### 6.2 提交协议

- Batch 0/1（W0 未开始）：文档与报告提交到 `main`，随后把 `dev-ui-blender` fast-forward 到同一提交并普通推送 `main` + `dev-ui-blender`。
- Batch 2（W0）：切到 worktree `../molecule-viewer-blender`（分支 `dev-ui-blender`）；代码/测试/报告提交在该分支并推送 `origin dev-ui-blender`；**不推送 main**；T2-05 通过且用户同意后，才快进合并 main。
- Batch 3：决策落档与 W1–W3 计划文档提交到 `dev-ui-blender`（如用户同意也可同步 main）；不 force、不打 tag。
- 提交信息：Conventional Commits + 摘要，如 `feat(layout): ...`、`docs(development): ...`、`test(layout): ...`；代码与文档可分开提交；每个任务至少一个提交并在报告中记录 hash。
- 任何任务不得创建 tag、不得删除分支、不得改写历史。发版/tag 永远是用户操作。

## 7. 人工决策与验收点

- **T1-01（用户手动，已暂缓）**：补建 6 个 Milestones、创建 Project + Views + auto-add — 2027-01-01 用户决定暂缓（D-09 C），不再执行。
- **T2-05（用户验收）**：W0 六项验收清单（宿主方式、裁剪重绘、输入路由含 `WantCaptureMouse` 实测、GL 状态与 HiDPI、相机比例、拾取坐标）+ GO/NO-GO；不通过则选择回退方案（见 D-08）。
- **T3-01（用户决策）**：Q2–Q8 共 7 项产品/排期决策（D-01..D-07）。
- **T3-02（用户审批）**：W1–W3 细化任务包审批（D-10）。

## 8. 假设与待确认（非阻塞，默认按此执行）

- **A-01**：W0 原型通过隐藏 CLI 标志 `--w0-prototype` 启用，默认启动仍是 v0.6.0 界面（`--help` 不必公开该标志）；便于 A/B 对比与低风险回退。若你在 T2-02 开工前要求改为默认新 UI，则按决定调整范围。
- **A-02**：W0 任务估算与 W0 时间盒一致（硬上限 1.5 天）；不做主题/图标/字体/旧面板迁移。
- **A-03**：报告目录 `docs/development/reports/` 后续由各任务创建并提交；本规划轮不创建空目录。
- **A-04**：GitHub Project/Views 由用户在 UI 创建；连接器只做 issues 与已有 label/milestone 绑定。
- **A-05**：Q2–Q8 未定不阻塞 W0 编码，但阻塞 W1 开工与 T3-02 细化。

## 9. 规模统计

| 维度 | 统计 |
|---|---|
| 总任务 | **14** |
| 批次 | **4**（基线 4 / GitHub 3 / W0 5 / 收口规划 2） |
| 自主性 | 完全自主 **10**（T0-01..04、T1-02、T1-03、T2-01..04）；用户手动 **1**（T1-01）；用户决策/验收/审批 **3**（T2-05、T3-01、T3-02） |
| 模型能力 | 快速 **5**（T0-02、T0-04、T1-01、T1-03、T3-01）；均衡 **5**（T0-01、T0-03、T1-02、T2-01、T2-05）；强推理 **4**（T2-02、T2-03、T2-04、T3-02） |
| 本轮产出 | 本文件 + TASK_PACKAGES.md + DEPENDENCY_MAP.md + DECISIONS_REQUIRED.md（仅文档，不提交） |

## 10. 启动条件

- 规划确认后，从 `T0-01` 开始；`T1-01` 可立即开始手动准备（labels 已就绪，仅差 6 个 milestones + Project/Views）。
- 每完成一个任务，查看其报告的 `NEXT` 与依赖图，不要跳过 Batch 出口门槛。
- 到 `T2-05` 时停下来等用户 GUI 验收；到 `T3-01` 时等 Q2–Q8 答案；到 `T3-02` 时等用户审批 W1–W3 计划。

## 11. W1–W3 细化任务包（T3-02 产出 2027-01-02；D-10 已批准；W2-00 审查整改已纳入）

- 文档：[W1_W3_PLAN.md](W1_W3_PLAN.md)（**W1 11 / W2 9 / W3 6 = 26 个任务**；估 W1 5–7 / W2 5.5–8 / W3 3–5 开发日，合计 14–20，非承诺）；2027-01-02 用户要求把外部代码审查（基线 `5a6d611`）整改纳入 W2：新增前置任务 **W2-00**（见 `CODE_REVIEW_2027-01-02.md`）。
- 统计：Batch 0–3 规划任务 14 个 + W1–W3 实现任务 26 个 = **40 个任务**（Batch 2 W0 DONE；Batch 1 DEFERRED；W2-00 审查整改增补）。
- W1–W3 期间仍只在 `dev-ui-blender`（worktree `../molecule-viewer-blender`）开发/提交/推送；不合 main、不打 tag、不改版本号（预览线 `0.8.0-alphaN`，tag 用户打）。
- 关键路径与用户门见 `W1_W3_PLAN.md` §4–§5；**审批（D-10）前不得写 W1 代码**。

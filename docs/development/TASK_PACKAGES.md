# 任务包清单（TASK_PACKAGES）

> 配套：[EXECUTION_PLAN.md](EXECUTION_PLAN.md)、[DEPENDENCY_MAP.md](DEPENDENCY_MAP.md)、[DECISIONS_REQUIRED.md](DECISIONS_REQUIRED.md)。
> 通用规则：模型等级 `快速` / `均衡` / `强推理`；自主性 `AUTO` / `USER_ACTION` / `USER_GATE`；
> 每个任务结束必须写 `docs/development/reports/<ID>.md`（模板见 EXECUTION_PLAN §5.2）并按分支协议提交。
> 本文件是规划（2027-01-01）；**2027-01-01 状态：Batch 0 已执行，Batch 1 暂缓（DEFERRED，用户决定），Batch 2 W0 待执行**；W1–W3 的细化任务包由 `T3-02` 在 W0 通过后生成。

---

## Batch 0 — 工程基线整理

### T0-01 基线审计与仓库状态核对

| 项 | 内容 |
|---|---|
| 批次 / 依赖 | Batch 0 / 无 |
| 分支 | `main`（只读） |
| 自主性 / 模型 | `AUTO` / **均衡** |
| 允许范围 | 只读全部仓库；唯一写入：`docs/development/reports/T0-01.md` |
| 禁止 | 不改源码/测试/CMake/文档正文；不 git add/commit（本任务只产出报告；提交由 T0-03 统一处理） |

**目标**：确认 main、`dev-ui-blender`、`dev-ui-vim`、`devlog` 的引用与工作区状态，核对文档声明与实际代码一致，确认 W0 需要的模块尚不存在且没有可复用的现成 Blender UI 实现。

**步骤**
1. 读 `AGENTS.md`、`HANDOVER_REPORT.md`、`IMPLEMENTATION_STATUS.md`、`ARCHITECTURE_REVIEW.md`、`BUILD_TEST_BASELINE.md`、`PROJECT_INVENTORY.md`、`docs/github-tracker-setup.md`。
2. 运行只读检查：`git branch -vv`、`git status --short`、`git log --oneline -6`、`git tag --sort=-v:refname | head -6`、`git worktree list`。
3. 检查 `src/app/`、`src/ui/`、`src/render/renderer.h`、`src/app/input.cpp`、`src/main.cpp`、`tests/CMakeLists.txt`：确认无 `layout.*` / `workspace_host.*` / `viewport_rect.h`，记录 `main.cpp`（246）、`renderer.cpp`（1222）、`app_state.h`（243）等行数，确认冻结项与 `outputs/` 未跟踪状态。
4. 抽查文档声称的关键事实：版本 `0.6.0`、CTest 5 组、27 条保留命令仅在测试编译、分支角色、tag 列表。
5. 输出基线报告：引用表（分支/HEAD/tag）、文件清单核对、文档漂移列表（若无写 `NO_DRIFT`）、未跟踪/冻结清单、对 W0 有用的事实摘要。

**验收标准**
- [ ] 报告列出 4 个分支当前 hash，与 `T0-01` 开工时实际一致（`main`/`dev-ui-blender` 应对齐；若不一致如实报告，不自行改分支）。
- [ ] 报告明确确认 `app/layout.*`、`ui/workspace_host.*`、`ui/viewport_rect.h` 不存在或列出实际路径。
- [ ] 文档/代码不一致项逐条列出（若发现需修，留给 T0-03）。
- [ ] 列出冻结/未跟踪文件，明确不得提交。
- [ ] 没有修改任何源码、未提交 Git。

**测试**：只读命令即可；不要求构建。
**交付物**：`docs/development/reports/T0-01.md`（未提交状态，由 T0-03 提交）。
**停止条件**：若发现分支/HEAD 与预期严重不符（如 `main` 不在 v0.6.0 基线）或源码被意外改动 → 标 `BLOCKED` 报告，不继续后续任务。

---

### T0-02 干净构建与基线验证

| 项 | 内容 |
|---|---|
| 批次 / 依赖 | Batch 0 / T0-01 |
| 分支 | `main` |
| 自主性 / 模型 | `AUTO` / **快速** |
| 允许范围 | 新建独立构建目录 `cmake-build-baseline/`（已 gitignore）；写入 `docs/development/reports/T0-02.md`；**仅当实测与文档不符时**修正 `BUILD_TEST_BASELINE.md` §6/§7 的事实记录 |
| 禁止 | 不删 `build/`；不改源码/测试；不改期望输出以掩盖失败；不改冻结文件 |

**目标**：在干净构建目录重跑基线，证明当前 main 代码（v0.6.0 + 保留命令纯逻辑）构建/测试/回归确实通过，并记录证据。

**步骤 / 测试命令**
```bash
cmake -S . -B cmake-build-baseline -DCMAKE_BUILD_TYPE=Release
cmake --build cmake-build-baseline -j$(nproc)      # 期望 0 warning
ctest --test-dir cmake-build-baseline --output-on-failure   # 期望 5/5
./cmake-build-baseline/molecule_viewer --version   # Molecule Viewer v0.6.0
./cmake-build-baseline/molecule_viewer --dump-cache-stats  # exit 0
```
- 跑 30 条 CLI 回归（清单见 `BUILD_TEST_BASELINE.md` §4；逐条合并 stdout+stderr 并记录 exit code）：期望 3 条错误命令 exit 255，29 条与 `build/regress/d41` 快照逐字节一致，`--dump-levels U` 正常；
- 静态检查：`grep -rnE "^[[:space:]]*#[[:space:]]*include[[:space:]]*<glad" src/` 恰好 3 行；`grep -rln "nlohmann/json.hpp" src/` 恰好 3 文件；源码字符串非 ASCII 扫描 `TOTAL 0`（脚本或等价实现）；
- 记录 checks 数（6457 / 48 / 28170 / 675 / 18）与构建日志 warning 计数。

**验收标准**
- [ ] 新目录配置+构建成功，warning 计数为 0。
- [ ] CTest 5/5，checks 数逐组一致。
- [ ] `--version` 为 `Molecule Viewer v0.6.0`；`--dump-cache-stats` exit 0 且 hits 11682 / misses 118 / pointers stable / results all valid。
- [ ] 30 条回归结果与 §4 期望一致（若不一致，说明具体差异并标 BLOCKED，不修改基线数字）。
- [ ] 静态检查全部通过，结果写入报告。
- [ ] 若与文档基线不符，只做最小事实更新并在报告说明。

**交付物**：`T0-02.md`；必要时对 `BUILD_TEST_BASELINE.md` 的实测记录修正。
**停止条件**：构建失败或出现 warning；CTest 失败；回归出现非预期差异 → 最多尝试 1 次干净目录复测，仍失败则 `BLOCKED` 报告（附日志摘要与复现命令）。

---

### T0-03 文档一致性修正与规划文档入库

| 项 | 内容 |
|---|---|
| 批次 / 依赖 | Batch 0 / T0-01、T0-02 |
| 分支 | `main`（随后 fast-forward `dev-ui-blender` 并推送） |
| 自主性 / 模型 | `AUTO` / **均衡** |
| 允许范围 | `docs/development/*.md`（4 份规划文档与报告目录）、根文档（`AGENTS.md`、`HANDOVER_REPORT.md`、`IMPLEMENTATION_STATUS.md`、`ARCHITECTURE_REVIEW.md`、`BUILD_TEST_BASELINE.md`、`PROJECT_INVENTORY.md`、`README.md`）中**仅事实纠错**；`docs/github-tracker-setup.md` |
| 禁止 | 不改源码/测试/CMake/CI；不改 `devlog/archive/` 原文；不借修文档重写架构结论；不改冻结项 |

**目标**：把 T0-01 发现的事实漂移修到文档，并将本轮 4 份规划文档首次提交入库（后续任务才开始改动代码/远程）。

**步骤**
1. 根据 T0-01 的漂移列表逐项修正相关文档（若 T0-01 报告 `NO_DRIFT`，仅做格式/链接核对，不做语义改写）。
2. 把 4 份 `docs/development/*.md` 纳入本次提交；检查内部相对链接全部存在（README 的 `../../releases` 为合法 GitHub 相对链接，可忽略）。
3. 运行文档门禁：链接检查脚本/等价检查；关键事实 grep（版本 `0.6.0`、测试 5 组、分支 hash、无未更新 `v0.7.0-alpha3` 当前版本声明）。
4. 提交（示例）：`docs(development): add execution plan and sync baseline docs`；把 `dev-ui-blender` fast-forward 到 main 并普通推送 `main`、`dev-ui-blender`。
5. 写报告 `T0-03.md`（包含 commit hash、修正列表、链接检查结果、推送结果）。

**验收标准**
- [ ] T0-01 漂移项全部处理（修正或说明不改的理由）。
- [ ] 4 份规划文档与 `T0-02.md`/`T0-03.md` 已提交并在远端 main 可见。
- [ ] `docs/development/` 内链接有效；根文档无新增死链。
- [ ] `git status` 仍只有既有冻结项/忽略目录未跟踪（不包含 `docs/development` 未跟踪项）。
- [ ] commit 不包含 `src/`、`tests/`、`web/`、`.github/workflows/web.yml`、`input.cpp`、`outputs/`。

**交付物**：commit + `T0-03.md`。
**停止条件**：即使构建/测试失败（属 T0-02）不阻塞纯文档提交；若文档纠错需要改变架构结论或产品口径 → 不擅自改，记入 `DECISIONS_REQUIRED.md` 并只提交确定性部分。

---

### T0-04 开发 worktree 与受保护引用快照

| 项 | 内容 |
|---|---|
| 批次 / 依赖 | Batch 0 / T0-03 |
| 分支 | 创建独立 worktree `../molecule-viewer-blender` 检出 `dev-ui-blender` |
| 自主性 / 模型 | `AUTO` / **快速** |
| 允许范围 | git worktree 元数据、`docs/development/reports/T0-04.md`（提交到 main 或随 T1-03 文档提交） |
| 禁止 | 不删除/重命名分支；不删除/移动 tag；不改写历史；不 force push；不 checkout 覆盖本地未提交改动 |

**目标**：为 Batch 2 准备独立干净工作区，并记录不可变引用快照，防止后续误删 Vim 历史或 tag。

**步骤**
1. 确认 `main` 与 `origin/main`、`dev-ui-blender` 均指向 T0-03 提交。
2. `git worktree add ../molecule-viewer-blender dev-ui-blender`（若已存在则核对检出分支与 HEAD，不重建）。
3. 记录引用快照到报告：`main`/`dev-ui-blender`/`dev-ui-vim`/`origin/devlog` 的 sha；全部 tag 名称与 sha；`git worktree list` 输出。
4. 记录保护规则：`dev-ui-vim`、`devlog`、所有 tags 本计划内只读；不得删除或移动。
5. 报告提交（并入 T1-03 同批文档提交，或单独 `docs(development): record baseline worktree and protected refs`）。

**验收标准**
- [ ] `git worktree list` 含 `../molecule-viewer-blender` 且分支为 `dev-ui-blender`。
- [ ] 报告记录 4 个引用 hash 与 12 个 tag 列表；与当前实际一致。
- [ ] 未修改任何分支指针/tag；`dev-ui-vim` 仍为 `07ea1b5`、`devlog` 仍为 `ac3be39`。
- [ ] 主工作区 `git status` 仍仅既有冻结项/未跟踪工具产物。

**交付物**：可用 worktree + `T0-04.md`。
**停止条件**：worktree add 失败（路径已存在且非预期 / Git 报错）→ 报告并 `BLOCKED`（可换用户指定路径，不擅自删目录）。

---

## Batch 1 — GitHub Tracker 落地（DEFERRED，2027-01-01 用户决定暂缓）

> **状态（2027-01-01）**：`DEFERRED`（`DECISIONS_REQUIRED.md` D-09 选 C）。T1-01 部分完成（8 个自定义 labels + milestone #1）；T1-02 因连接器 `issue_write` 返回 `403 Resource not accessible by integration` 未执行；T1-03 未执行。跟踪改用本地文档 + `docs/development/`。若以后恢复，按 `docs/github-tracker-setup.md` §4 执行。

### T1-01 完成 GitHub 手动前置（用户执行）

| 项 | 内容 |
|---|---|
| 批次 / 依赖 | Batch 1 / 无（可与 Batch 0 并行） |
| 分支 | 无（GitHub 网页操作） |
| 自主性 / 模型 | `USER_ACTION` / **快速**（AI 给清单与核对；用户操作） |
| 允许范围 | GitHub UI：Milestones、Project、Views；AI 侧只读查询 `ui_get` |
| 禁止 | AI 不创建/修改 Milestones、Labels、Projects（连接器无写接口）；不删已有 label/milestone |

**目标**：把 GitHub 侧前置补齐，使 T1-02 能按 `docs/github-tracker-setup.md` 建 12 条 issue。

**现状（连接器核对）**：自定义 8 个 labels 已存在；Milestones 仅 `v1.0.0 · Stage E Blender UI`（#1）；Issues 0；Project/Views 需用户确认/创建。

**用户清单（见 `docs/github-tracker-setup.md` §1–§3）**
1. 补建 6 个 Milestones（Open、无 due date）：`v1.1.0 · Stage F Atomic browsing`、`v1.2.0 · Stage P GT periodic table`、`v1.3.0 · Stage G Molecule editor`、`v1.4.0 · Stage H Crystal creation`、`web-v1.5.0 · Stage I Web/WASM`、`v2.0.0 · Final release`。
2. 新建/确认 Project `Atomotheca Roadmap`（Board 模板），Link repo `smallinkfish1/Atomotheca`。
3. 配置 Views：
   - `Blender UI Board`：Board，Group by `Status`（Todo / In Progress / Done，可加 Blocked）；
   - `All Issues`：Table，列出 Status / Labels / Milestone / Title / Sub-issues；
   - `Stage E · Blender UI`：Table 或 Board，Filter `milestone:"v1.0.0 · Stage E Blender UI"`。
4. 开启 Workflows → Auto-add to project：`is:issue repo:smallinkfish1/Atomotheca`。
5. 回复确认（如“T1-01 完成”）；若选择不建某个 Project/View，需在 `DECISIONS_REQUIRED.md` D-09 记录替代方案。

**验收标准**
- [ ] `ui_get(milestones)` 返回 7 个 milestone，标题与清单一致。
- [ ] `ui_get(labels)` 含 8 个自定义 labels（已满足，复核即可）。
- [ ] 用户确认 Project 已建、三视图已建、auto-add 规则已开（连接器无法读 Project，需用户确认）。

**测试**：AI 只读 `ui_get` 核对 milestones/labels；不写 GitHub。
**交付物**：`T1-01.md`（记录核对结果、用户确认）。
**停止条件**：用户决定不建 Project/某些 milestone → 记入 D-09，按用户选择的缩减方案执行 T1-02；不得猜测或伪造 milestone number。

---

### T1-02 用连接器创建 12 条 Issues 并回读校验

| 项 | 内容 |
|---|---|
| 批次 / 依赖 | Batch 1 / T1-01 |
| 分支 | 无源码改动；报告提交随 T1-03 文档提交 |
| 自主性 / 模型 | `AUTO`（T1-01 完成后） / **均衡** |
| 允许范围 | GitHub Issues（`issue_write`、`update_issue_status`、读回 `list_issues`/`issue_read`/`ui_get`）；写入报告 `docs/development/reports/T1-02.md` |
| 禁止 | 不改仓库源码/测试/字段配置；不创建 label/milestone；不改已存在的标签/里程碑；不重复创建；不设置 assignee（除非用户要求） |

**目标**：按 `docs/github-tracker-setup.md` §4 创建 12 条 issue（E-1、E-2、W0–W3、TD-1..TD-5、DOC-1），设置 labels/milestone/planning status/父子关系并关闭 DOC-1。

**步骤**
1. `ui_get` 确认 milestones（取编号）与 labels 名称；若缺少必要项则暂停报告，不用无效参数硬写。
2. 先创建父 issue `E-1`（epic、area: ui、milestone v1.0.0、Todo），保存其 number。
3. 用 `parent_issue_number` 创建子 issue：`E-2`（Decision）、`W0`、`W1`、`W2`、`W3`（labels/milestone/status 按表；正文含目标、范围 checklist、验收 checklist、依赖、参考路径）。
4. 创建独立技术债 `TD-1`..`TD-5`（无父）；创建 `DOC-1`（documentation，无 milestone，创建后置 `Done` 并 `state=closed` / `state_reason=completed`）。
5. 读回校验：`list_issues`（含 closed）总数 12，open 11 closed 1；`issue_read` 抽查 E-1 的 sub-issues、labels、milestone、status；确认无重复标题。
6. 报告记录每个键对应的 issue number、URL、labels、milestone、status、父子关系。
7. 提交报告（可并入 T1-03 的 docs commit）。

**验收标准**
- [ ] 12 条 issue 全部存在，编号与键映射写入报告。
- [ ] E-2、W0–W3 均挂在 E-1 下；E-1 的 sub-issues 为 5 条。
- [ ] 每条 issue 的 labels/milestone/status 与清单一致（DOC-1 为 Done + closed）。
- [ ] 无重复 issue、无多余测试 issue。
- [ ] issue 正文统一模板，引用文档路径/归档路径正确，且不包含未验证的“已完成”声明。

**测试**：连接器读回核对；无需本地构建。
**交付物**：12 条 issues + `T1-02.md`。
**停止条件**：缺 label/milestone 或连接器写失败 → 停止并 `BLOCKED` 报告（错误信息、影响条目），不绕过校验硬写；不得自动重试超过 1 次同类失败。

---

### T1-03 回填文档 Tracker 映射并推送

| 项 | 内容 |
|---|---|
| 批次 / 依赖 | Batch 1 / T1-02（及 T0-04 报告） |
| 分支 | `main`，随后 fast-forward `dev-ui-blender`，普通推送两者 |
| 自主性 / 模型 | `AUTO` / **快速** |
| 允许范围 | `HANDOVER_REPORT.md` §9、`AGENTS.md` 文档地图、`docs/github-tracker-setup.md`（标记已完成）、`docs/development/reports/T1-03.md`；合并提交 T1-02 报告 |
| 禁止 | 不改源码；不改归档原文；不重写历史文档 |

**目标**：把 GitHub 项目、milestones、12 条 issue 编号映射写回主文档并入库，完成 Batch 1 出口。

**步骤**
1. 在 `HANDOVER_REPORT.md` §9 写入：仓库地址、Project `Atomotheca Roadmap` 链接（用户提供/截图确认的 URL 或项目名说明）、milestone 列表（7 个）、issue 编号 ↔ 键（E-1/E-2/W0–W3/TD-1..5/DOC-1）表。
2. 在 `AGENTS.md` 文档地图加入“任务/技术债/待决策跟踪：GitHub Issues / Milestones / Projects + `HANDOVER_REPORT.md` §9”一行。
3. `docs/github-tracker-setup.md` 状态更新为已落地（标注日期与 issue 编号表链接）。
4. 链接校验、grep 检查（无占位“待回填”）；提交（示例 `docs(development): record GitHub tracker links`）；把 `dev-ui-blender` fast-forward 到 main 并推送 `main` + `dev-ui-blender`。
5. 写 `T1-03.md` 记录 commit hash 与推送结果。

**验收标准**
- [ ] HANDOVER §9 含 project/milestones/12 issue numbers，全部与实际连接器读回一致。
- [ ] AGENTS 文档地图与 setup guide 已同步。
- [ ] 文档内链检查通过；无残留“待 Phase C 创建后回填”占位。
- [ ] main 与 dev-ui-blender 同步到同一提交并已推送（普通 push）；工作区无新增待跟踪项（除既有冻结项/`outputs/`）。

**交付物**：commit + `T1-03.md`；Batch 1 出口达成。
**停止条件**：issue 编号缺失/不一致 → 回退核对 T1-02，不带错号写入；推送被拒（非 fast-forward）→ 停下报告，不 force。

---

## Batch 2 — Blender UI W0 原型（在 `dev-ui-blender` worktree 执行）

> 总时间盒：0.5–1 开发日，硬上限 1.5 天；只用 `../molecule-viewer-blender` 工作区；默认启动行为仍保持 v0.6.0（原型由隐藏 `--w0-prototype` 触发）。

### T2-01 `app/layout` 最小纯逻辑模块与 `layout` CTest 组

| 项 | 内容 |
|---|---|
| 批次 / 依赖 | Batch 2 / T0-04（worktree 就绪）、T1-03（顺序）；分支 `dev-ui-blender` |
| 自主性 / 模型 | `AUTO` / **均衡** |
| 允许范围 | 新增 `src/app/layout.h`、`src/app/layout.cpp`、`tests/test_layout.cpp`；修改 `tests/CMakeLists.txt`（新增 `test_layout` 目标与 `add_test(NAME layout ...)`） |
| 禁止 | 不 include ImGui / GLFW / glad / GL；不改 `src/main.cpp` / `CMakeLists.txt` / 现有测试逻辑；不实现 W1 才要的 `join`/完整工作区模型 |

**目标**：按 `ARCHITECTURE_REVIEW.md` §5 与归档方案 §3.5/§4.5 的封闭范围，实现 W0 最小的区域树与矩形计算，并用无窗口单测锁定边界。

**最小接口范围**（W0 必需；命名可在不违背语义下微调，报告中列最终签名）
- 值类型：`AreaId`（uint32 单调不复用）、`EditorType`（至少含 `View3D`、`Properties`、`Empty` 等 W0 所需；或 W0 子集枚举）、`SplitAxis`（Horizontal/Vertical）、`Rect`（x/y/w/h）、`AreaNode`（leaf: id+editorType；split: axis+ratio+first/second）、`AreaTree`（root、activeAreaId、nextAreaId；可用索引容器避免 unique_ptr 复杂度，但保持值语义/无 ImGui 依赖）。
- 操作（W0 最小封闭集）：`split(areaId, axis, newType)`、`close(areaId)`、`setRatio(splitId, ratio)`、`computeRects(tree, clientRect)`、`hitTest(tree, rects, point)`；`setEditorType` 若成本低可加，非必需。
- 常量：比例 clamp `[0.15, 0.85]`；最小编辑器 `160×120`；分隔条命中 `4 px`（两侧各 2 px）；每工作区最多 8 区域、树深 6（W0 可内置上限并在超限时拒绝）。
- `computeRects` 纯函数：确定性「先保最小、再按比例分配余量」，永不重叠/出界，输出叶子矩形 + 分隔条矩形 + `hitTest` 所需信息。

**测试（`tests/test_layout.cpp`，CTest 组 `layout`）**
- 至少覆盖：① split 产生新 id、原 id 保留、叶子数 +1；② close 后父节点折叠、叶子数 -1、最后一块拒绝；③ ratio clamp 到 0.15/0.85 且 clamp 后 rect 合法；④ `computeRects` 在 500×350、800×600、1440×900 三种客户区下叶子不重叠、不出界、每块尽量 ≥160×120（若整体不足则确定性压缩并在报告说明）；⑤ `hitTest` 能命中 area、splitter（±2 px）与空白；⑥ 全部测试不链 glad/GLFW/ImGui；构建 0 warning；`ctest` 6/6（原 5 + layout）。

**验收标准**
- [ ] 新模块不 include ImGui/GLFW/glad/GL（`grep` 确认）；不依赖全局状态。
- [ ] `ctest --test-dir build --output-on-failure` 6/6 全绿，layout checks 数写入报告。
- [ ] 现有 5 组测试、30 条 CLI 回归不受影响；构建 0 warning。
- [ ] 代码规模 ≤ 约 300 行（`layout.{h,cpp}` 合计；超出需说明并评估是否越过熔断）。
- [ ] 报告列出接口签名、边界处理与已知取舍；commit 到 `dev-ui-blender`。

**交付物**：模块 + 单测 + commit + `T2-01.md`。
**停止条件**：若 `computeRects` 需要迭代/多轮回退才能满足最小尺寸，或实现超过 350 行 → 暂停并报告，评估是否简化 min-size 策略（不引入通用布局框架）。

---

### T2-02 最小 `workspace_host` 原型（顶栏 + 区域 + 分隔条 + 临时 InputText）

| 项 | 内容 |
|---|---|
| 批次 / 依赖 | Batch 2 / T2-01；分支 `dev-ui-blender` |
| 自主性 / 模型 | `AUTO` / **强推理** |
| 允许范围 | 新增 `src/ui/workspace_host.h/.cpp`；修改 `src/app/cli.h`、`src/app/cli.cpp`（新增隐藏标志 `--w0-prototype`，不改变默认调用路径与公开 `--help` 文本）、`src/main.cpp`（仅增加原型分支调度）、`CMakeLists.txt`（加入 `src/app/layout.cpp`、`src/ui/workspace_host.cpp`）；报告 `T2-02.md` |
| 禁止 | 不改 `src/app/input.cpp`（冻结）；不改现有面板逻辑（`control_panel`/`periodic_table` 等）；不在 `app_state.h` 新增 `g_*` 全局；不做主题/图标/字体/视觉打磨；不删除/替换旧 UI 默认路径 |

**目标**：实现最小 ImGui 宿主原型，验证「单全屏 NoDecoration 主窗口 + 绝对定位 BeginChild 区域」方案是否可用（W0 验收第 1 项），并提供后续 T2-03/T2-04 的承载骨架。

**最小行为**
- `--w0-prototype` 启动：创建全屏无装饰宿主窗口（`ImGuiWindowFlags_NoDecoration | NoMove | NoSavedSettings` 等，按实际需要），顶部 28 px 顶栏（文字占位即可），下方用 `app::layout` 切出左侧 3D 视口区域（约 60%）与右侧占位区域（`Properties (placeholder)` 文本 + 一个临时 `ImGui::InputText`）；
- 分隔条可拖动并在拖动时调用 `setRatio`（clamp 生效），松手写回树；区域头/菜单提供 `Split Horizontal` / `Split Vertical` / `Close Area`（单 View3D 策略：从 View3D 拆分时默认新区域为 `Properties`，避免两个 View3D）；
- 区域内容按 rect 通过 `BeginChild`/`SetCursorPos` 绘制，不硬编码整窗坐标；host 自身只负责布局/宿主/区域菜单/输入分派，不写业务逻辑；
- 原型状态自持于 `workspace_host`（或局部静态外的单实例对象），不新增 `app_state.h` 全局；默认（无标志）启动路径、`--help`、`--version`、全部 `--dump*` 完全不变；
- 此时 3D 视口可先画占位背景/文字（真实场景由 T2-03 接入）；右侧 `InputText` 用于验证焦点。

**测试 / 验收**
- [ ] 构建 0 warning；`ctest` 6/6；30 条 CLI 回归不变；`--version` 仍 `v0.6.0`；无新增可见 warning；glad include 仍 3 行。
- [ ] 不带标志启动（由用户 GUI 确认）仍是 v0.6.0 行为；带 `--w0-prototype` 可进入原型（GUI 视觉项汇总到 T2-05 用户验收）。
- [ ] 代码审查项：`app_state.h` 未新增全局；host 不 include glad/GL；`main.cpp` 只新增原型分支调度（记录行数变化）。
- [ ] Split / Close / 拖动分隔条逻辑在无 GUI 的情况下用 layout 单测覆盖的部分全绿；GUI 行为留 T2-05 逐项确认。
- [ ] 单次 commit 至 `dev-ui-blender`（示例 `feat(ui): add minimal workspace host prototype behind --w0-prototype`）。

**交付物**：`workspace_host.*`、CLI 标志、main 调度、CMake 更新、报告、commit。
**停止条件**：单主窗口 + 绝对定位子区域在 ImGui 焦点/裁剪上出现无法继续的问题（如区域无法独立裁剪或弹窗被裁）→ 记录现象，按 W0 方案尝试备选「每区域一个 NoDeco 顶层窗口」一次；仍失败或超时 → `BLOCKED`，提交 T2-05 决策材料（不硬撑）。

---

### T2-03 非全屏 3D 视口渲染与坐标换算

| 项 | 内容 |
|---|---|
| 批次 / 依赖 | Batch 2 / T2-01、T2-02；分支 `dev-ui-blender` |
| 自主性 / 模型 | `AUTO`（代码+单测） / **强推理** |
| 允许范围 | 修改 `src/render/renderer.h/.cpp`（新增 rect 渲染入口）、`src/app/camera.h`（新增按 aspect 的投影入口，保留旧 `projection()`）、`src/ui/workspace_host.*`、`src/main.cpp`（原型模式按 rect 渲染）、新增 `src/ui/viewport_rect.h`（纯数学）、`tests/test_layout.cpp` 或新增 `tests/test_viewport_rect.cpp`（挂入 layout 组或新组）、`tests/CMakeLists.txt`（如新增测试文件/glm include）；报告 `T2-03.md` |
| 禁止 | 不改默认（非原型）渲染路径行为；不改 `input.cpp`；不在 renderer 外写 GL 调用；不破坏 `drawScene` 的三阶段顺序与状态还原；不新增全局 |

**目标**：让 3D 场景只渲染在 View3D 区域矩形内（`glViewport` + `glScissor` 限定，逻辑矩形→帧缓冲像素含 Y 翻转与 HiDPI scale），并让相机投影按该矩形宽高比计算。

**实现要点**
- `src/ui/viewport_rect.h` 纯函数：`logicalRectToFramebuffer(rect, fbW, fbH, scaleX, scaleY)` 或等价签名（输出 GL 左下原点 rect；处理 scale=1/2 与 Y 翻转；不做 ImGui 调用）。
- `render::drawView(const RectPx& rect, const glm::mat4& view, const glm::mat4& projection)`：
  保存当前 viewport/scissor 状态（至少恢复整窗尺寸），`glEnable(GL_SCISSOR_TEST)`，设置 `glViewport`/`glScissor`，在矩形内清颜色+深度并调用现有三阶段绘制（不透明→点云→半透明），结束恢复 scissor/viewport/depthMask/blend/cull 等状态；无视口时不画场景（整窗清 UI 底色）。
  必须保持 `render::drawScene(view, projection)` 旧接口行为不变，供默认模式使用。
- `camera::projection(float aspect)`（或 `projectionForAspect`）按传入宽高比计算；旧 `projection()` 保持用 `g_winW/g_winH`（默认路径不变）。
- `workspace_host` 提供当前 View3D 的逻辑矩形；`main` 在原型模式下由布局取 rect，经 `io.DisplayFramebufferScale`（或 `glfwGetFramebufferSize` 与窗口尺寸）换算为像素 rect，再调用 `drawView`；原型不读取整窗矩形做投影。
- 原型帧顺序：NewFrame → host 绘制 UI/收集视口矩形 → ImGui::Render() → 若原型且有 View3D 则 `drawView`（矩形外清 UI 底色/由 ImGui 背景覆盖）→ `ImGui_ImplOpenGL3_RenderDrawData()` → swap；默认路径仍走 `render::drawScene`。

**测试 / 验收**
- [ ] 纯函数单测：逻辑 rect→帧缓冲 rect 在 scale=1/2、不同 fb 尺寸下结果正确（含 Y 翻转、边界）；`--version`/ctest 6/6（或 7/7 若新增组）；30 条回归不变；0 warning；glad include 仍 3 行。
- [ ] `drawView` 的保存/恢复在代码审查中逐项核对（viewport/scissor/depth mask/blend/cull）；不破坏 ImGui 渲染状态（W0 用户验收项 4）。
- [ ] 默认模式（无 `--w0-prototype`）完全不受影响（用户 GUI 确认 + 回归）。
- [ ] 用户 GUI 待验收项：视口 500×350 / 300×700 球保持正圆不拉伸；缩小窗口与拖动分隔条不溢出、无残影；矩形外不出现 3D 残留；ImGui 绘制不错位（汇总到 T2-05）。

**交付物**：`viewport_rect.h`、`render::drawView`、camera aspect 入口、原型接线、单测、报告、commit。
**停止条件**：GL 状态恢复问题在自测/用户验收中无法解决，或修改影响默认路径回归 → 回退蓝图式最小改动并 `BLOCKED` 报告；不得反复大改 renderer。

---

### T2-04 视口输入路由与焦点隔离

| 项 | 内容 |
|---|---|
| 批次 / 依赖 | Batch 2 / T2-02、T2-03；分支 `dev-ui-blender` |
| 自主性 / 模型 | `AUTO`（代码+纯逻辑单测） / **强推理** |
| 允许范围 | 修改 `src/ui/workspace_host.h/.cpp`（视口内输入处理/悬停捕获/局部坐标拾取）、`src/ui/viewport_rect.h`（新增局部坐标纯函数，如需要）、`tests/test_layout.cpp` 或新增 `tests/test_viewport_input.cpp`（挂入测试）、`tests/CMakeLists.txt`（如新增文件/glm include）；报告 `T2-04.md` |
| 禁止 | **不修改 `src/app/input.cpp`（冻结）**；不改默认模式的旧快捷键行为；不新增 `app_state.h` 全局；不引入新依赖 |

**目标**：在原型模式下实现视口内鼠标导航与拾取，并验证 `WantCaptureMouse` 能否压住旧 `input.cpp` 回调（W0 关键风险 W-06）。

**最小行为（原型模式内、且鼠标在 View3D 矩形内）**
- 视口区域本身让 ImGui 捕获鼠标（例如在视口子窗口/区域上 `BeginChild` 使 hover 时 `WantCaptureMouse=true`；具体手法由 T2-02 宿主形态决定，报告记录实测）；因此旧 `input.cpp` 的 `imguiWantsMouse()` 分支应提前返回，不重复旋转/拾取；
- 中键拖动（MMB）改变 `g_yaw/g_pitch`（复用现有相机全局，clamp pitch 到既有 `±PITCH_LIMIT`，灵敏度沿用 `SENSITIVITY` 或显式常量并注释）；
- 滚轮在视口内缩放 `g_radius`（沿用 `g_radiusMin/Max` 与 0.12 系数；视口外不生效）；
- 左键点击（无拖动，或视口内小型 click 判定）在视口内做拾取：全局鼠标坐标→视口局部坐标（`localX = mouseX - rect.x`, `localY = mouseY - rect.y`），`picking::makeRay(localX, localY, rect.w, rect.h, camera::viewAt(camera::position()), camera::projection(rect.w/rect.h))`，遍历原子球（复用既有 `displayRadius/atomWorldPos` 规则）写入 `g_selected`；Shift+点击 additive；
- 拖动分隔条时不得触发拾取；鼠标在分隔条/右侧占位/视口外时，视口相机与拾取都不生效；
- 右侧临时 `InputText` 聚焦时：键盘输入进入文本框，不触发旧快捷键（`WantCaptureKeyboard`）；原型模式下 `Esc` 先退出文本框/关闭区域菜单/弹窗，不关闭窗口（若做不到需报告，不得改冻结文件冒险）；
- 默认模式仍保持 v0.6.0 输入行为（Esc 清选择/无选中退出、Tab/P/L/O/C/V/A/I/N/E/+/- 等不变）。

**测试 / 验收**
- [ ] 纯函数单测（`test_layout.cpp` 或 `test_viewport_input.cpp`）：全局坐标→视口局部坐标、边界判定（含 rect 原点偏移、负坐标/越界）；`worldToScreen`（以视口局部尺寸/投影）→ `makeRay`（同局部参数）往返误差 <1 px（纯逻辑，不依赖 GL）；构建 0 warning、ctest 全绿（组数按新增测试文件报告）。
- [ ] `grep` 确认 `src/app/input.cpp` 未被修改；默认路径无新快捷键/行为变化；30 条回归不变。
- [ ] 用户 GUI 验收项（汇总 T2-05）：视口内 MMB/滚轮/LMB 生效、视口外无效；拖动分隔条不拾取；InputText 聚焦时按快捷键/数字不触发全局；`WantCaptureMouse` 是否确实压住旧回调（**必须逐项记录结论，不能假设**）。
- [ ] 若 `WantCaptureMouse` 无法压住旧回调（例如视口区域不能设置 capture 或旧回调仍触发双旋转/误拾取）：立即停止编码，记录实测现象，转 `T2-05` 的 NO-GO/决策路径（D-08），不擅自修改 `input.cpp`。

**交付物**：视口输入实现、纯逻辑测试、报告（含 `WantCaptureMouse` 判定方法与结果）、commit。
**停止条件**：上述 `WantCaptureMouse` 失败；或实现需要改冻结 `input.cpp`；或代码需要新增全局机制才能隔离输入 → 停手，提交 `BLOCKED`/决策材料。

---

### T2-05 W0 验证汇总与 GO / NO-GO 决策门

| 项 | 内容 |
|---|---|
| 批次 / 依赖 | Batch 2 / T2-01..T2-04；**需要用户 GUI 验收** |
| 分支 | `dev-ui-blender`（文档/报告提交；不推 main） |
| 自主性 / 模型 | `USER_GATE` / **均衡** |
| 允许范围 | `docs/development/reports/T2-05.md`；按实测更新 `IMPLEMENTATION_STATUS.md` §6/§8、`HANDOVER_REPORT.md` §4、`ARCHITECTURE_REVIEW.md`（W0 结论/风险状态）；不改源码 |
| 禁止 | 不在用户未确认前把 W0 标为通过；不改归档原文；不自行决定 NO-GO 后续方案 |

**目标**：汇总 W0 六项验收结果，给用户一份可执行的自查清单与预期结果，收集用户结论并记录 GO / NO-GO；通过后触发 T3-02，失败则触发 D-08 决策。

**AI 侧步骤（可先完成）**
1. 在 `dev-ui-blender` 跑：构建 0 warning、`ctest` 全绿（记录组数/checks）、30 条 CLI 回归、`--dump-cache-stats`、静态检查（glad 3 行、JSON 3 文件、ASCII 0）、`git diff` 范围核对（不改冻结项、`input.cpp` 未改）。
2. 确认 `--w0-prototype` 默认关闭时 v0.6.0 行为路径未变（代码层面 + CLI 回归）。
3. 写用户验收指引（含具体命令、操作步骤、预期现象、截屏可选）：
   - ① **ImGui 宿主方式**：选定方案是否稳定；区域裁剪正确；右键菜单/弹窗在最上层；活动区域可判定；
   - ② **裁剪与重绘**：缩窗 500×350、拖动分隔条，3D 不溢出/无残影；标签若显示则被裁剪在视口内；
   - ③ **输入路由**：视口内 MMB/滚轮/LMB 生效、视口外无效；拖分隔条不拾取；**`WantCaptureMouse` 压住旧 `input.cpp` 的实测结果**；InputText 聚焦时快捷键不触发；Esc 不误退窗口；
   - ④ **GL 状态与 HiDPI**：`drawView` 后 ImGui 不错位；缩放/最小化恢复；逻辑→帧缓冲换算在 scale=1/2 单测通过；
   - ⑤ **相机比例**：500×350 与 300×700 视口下球体正圆、不拉伸；
   - ⑥ **拾取坐标**：四角/中心点击同一原子命中一致；resize/拖动分隔条后仍正确；单测往返误差 <1 px。
4. 报告中写 AI 已验证项、`UNVERIFIED` 项、等待用户确认项；提交并推送到 `dev-ui-blender`。
5. 用户返回结果后：记录 GO（全部通过或用户接受已知小问题）或 NO-GO（列出卡点），更新文档并提交；GO 且用户同意后才允许把 `dev-ui-blender` fast-forward 到 main 并推送 main（可选，按用户确认）。

**验收标准**
- [ ] 报告含六项逐条：状态（PASS/FAIL/UNVERIFIED）+ 证据/操作步骤 + 用户结论。
- [ ] AI 可验证门禁全部通过：0 warning、ctest 全绿、30 回归、静态检查、无冻结改动。
- [ ] 用户明确给出 GO 或 NO-GO；未答前任务状态 `WAITING_USER`。
- [ ] NO-GO 时列出失败项、现象、已尝试方案与 D-08 候选方案；不得自动启动 W1。
- [ ] 若 GO：更新 `IMPLEMENTATION_STATUS.md`（W0 DONE、W1 待规划）与 `HANDOVER_REPORT.md` 下一步；不改版本号/tag。

**交付物**：`T2-05.md` + 文档状态更新 + commit（`dev-ui-blender`）。
**停止条件**：用户未反馈 → `WAITING_USER`（不无限重试/不反复追问，按约定等待）；测试门禁失败 → 归因对应 W0 任务修复，不在本任务硬修源码。

---

## Batch 3 — 决策落档与 W1–W3 规划

### T3-01 记录 Q2–Q8 决策并同步文档

| 项 | 内容 |
|---|---|
| 批次 / 依赖 | Batch 3 / 用户回答 `DECISIONS_REQUIRED.md` D-01..D-07（可与 Batch 2 并行执行） |
| 分支 | `dev-ui-blender`（文档；用户同意也可同步 main） |
| 自主性 / 模型 | `USER_GATE`（需用户给答案）→ 落档 `AUTO` / **快速** |
| 允许范围 | `HANDOVER_REPORT.md` §3、`IMPLEMENTATION_STATUS.md` §2/§6、`ARCHITECTURE_REVIEW.md` §5（仅应用已确认决策）、`docs/development/DECISIONS_REQUIRED.md`（状态更新）、报告 `T3-01.md` |
| 禁止 | 不替用户选择；答案不完整时不猜；不改代码；不改归档原文 |

**目标**：用户回答 Q2–Q8（D-01..D07）后，把每项结论、理由、影响写回文档并标记状态。

**步骤 / 验收**
- [ ] 在 `DECISIONS_REQUIRED.md` 为 D-01..D-07 填 `RESOLVED` + 用户答案 + 日期。
- [ ] 更新 HANDOVER §3 表格为「已确认」及最终决定；若 Q7 影响阶段 E 版本线/里程碑，仅在文档记录，不改 `CMakeLists`（版本号改动留给后续明确版本任务）。
- [ ] 若 Q3/Q6/Q7 影响 Blender 目标架构摘要（ARCHITECTURE_REVIEW §5），做最小同步；不一致处如实标出。
- [ ] 链接检查；commit（示例 `docs(development): record Blender UI decisions Q2-Q8`）；报告 `T3-01.md`。
- **停止条件**：用户答案不完整或相互冲突 → 保留 `PENDING`，列出缺项，不自行填默认值（除非用户明确说“按推荐默认”）。

**交付物**：决策记录 + 文档同步 + commit + 报告。

---

### T3-02 W1–W3 细化任务规划（W0 通过后）

| 项 | 内容 |
|---|---|
| 批次 / 依赖 | Batch 3 / T2-05 = GO、T3-01 完成 |
| 分支 | `dev-ui-blender`（文档；提交并推分支；是否推 main 按 T2-05 用户确认） |
| 自主性 / 模型 | `USER_GATE`（产出后需用户审批） / **强推理** |
| 允许范围 | 更新/新增 `docs/development/EXECUTION_PLAN.md`（W1–W3 段）、`TASK_PACKAGES.md`、`DEPENDENCY_MAP.md`、`DECISIONS_REQUIRED.md`；可新增 `docs/development/W1_W3_PLAN.md`；报告 `T3-02.md` |
| 禁止 | **不写 W1–W3 代码**；不提前迁移面板/主题/字体；不改变已确认的 W0 结论与 Q2–Q8 决定；不改冻结文件 |

**目标**：基于 W0 实测结论 + Q2–Q8 决策，把 W1–W3 拆成与 TASK_PACKAGES 同等粒度的任务包（前置依赖、允许文件范围、验收、测试、模型等级、自主性、人工门），并更新总任务数与关键路径。

**必须覆盖的 W1–W3 输入（来自 `ARCHITECTURE_REVIEW.md` §5 与归档方案 §8.1/§8.3，需按 Q2–Q8 裁剪）**
- W1：`app/layout`（补 `join`）、`ui/workspace_model`（4 个工作区、`WorkspaceState`、实例状态）、`workspace_host` 完整版、`editor_registry`、4 工作区预置布局、旧面板机械迁入 rect 内绘制（逐个编辑器 DoD）；`main.cpp ≤ 220` 行目标。
- W2：View3D 头部/工具栏/N 侧栏/导航 gizmo；MMB 环绕 / Shift+MMB 平移 / 滚轮 / LMB 拾取 / RMB 菜单 / F3 搜索；Properties 分页、Outliner、Library、2D、Output；命令纯逻辑接入/移植（Q3）；旧独立窗口路径删除；W2 结束门槛 = 功能保全清单全打勾 + 删旧路径。
- W3：主题/图标/字体（仅 Q4 批准后）、快捷键总表与帮助、响应式（1280×720 / 1600×900 / 1920×1080 / 小窗）、测试与文档/原理/release notes。
- 每个 W1–W3 任务必须带：依赖、允许修改范围、验收清单、测试命令（含 `layout`/`command`/`mode` 及 30 条回归）、自主性、模型等级、人工门；明确哪些任务可在 W2 并行、哪些必须等待用户决策。
- 计划需估算 W1–W3 分段区间（W0 后重估、非承诺）并引用 W0 报告中的新风险/耗时。

**验收标准**
- [ ] 新增/更新的 W1–W3 任务包覆盖上述全部功能与功能保全清单，每个都有验收标准与模型等级。
- [ ] 依赖图更新且无环；总任务数、批次、可自主/需决策统计重新给出。
- [ ] 明确“W1 开工前必须用户确认”的事项与“不需要再问用户”的自主范围。
- [ ] 文档链接检查通过；**未修改任何源码/测试/构建文件**。
- [ ] 提交并报告；等待用户审批（`DECISIONS_REQUIRED` D-10），审批前不得开始 W1 代码。

**交付物**：W1–W3 任务包文档 + 更新后的依赖图/执行计划 + `T3-02.md` + commit。
**停止条件**：若 W0 结论暴露方案级问题（D-08 选备选方案），先重做 W0 方案设计再规划 W1–W3；本任务不绕过 W0 门槛直接出 W1–W3 实现计划。

---

## W1–W3 细化任务包（T3-02 产出 2027-01-02；D-10 已批准；含 W2-00 审查整改）

W1–W3 的 26 个任务包（W1 11 / W2 9 / W3 6；含 2027-01-02 审查整改增补的 W2-00；估 14–20 开发日，非承诺）见 **[W1_W3_PLAN.md](W1_W3_PLAN.md)**（已按 Q2–Q8 确认结果与 W0 GO 裁剪）。

## 任务统计

| 批次 | 任务 ID | 数量 |
|---|---|---|
| Batch 0 工程基线整理 | T0-01..T0-04 | 4 |
| Batch 1 GitHub Tracker | T1-01..T1-03 | 3 |
| Batch 2 W0 原型 | T2-01..T2-05 | 5 |
| Batch 3 决策与 W1–W3 规划 | T3-01..T3-02 | 2 |
| **小计（Batch 0–3）** | | **14** |
| W1–W3 实现（T3-02 细化） | W1-01..W1-11、W2-00..W2-08、W3-01..W3-06 | 26 |
| **总计** | | **40** |

- 完全自主（AI 无架构/产品决策即可执行）：T0-01、T0-02、T0-03、T0-04、T1-02、T1-03、T2-01、T2-02、T2-03、T2-04（10 个；其中 T1-02/T1-03 需 T1-01 手动前置完成）。
- 用户手动：T1-01（1 个）。
- 用户决策/验收/审批：T2-05、T3-01、T3-02（3 个）。

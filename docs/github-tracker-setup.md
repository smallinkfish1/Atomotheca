# GitHub Tracker 设置清单（Milestones / Labels / Project / Issues）

> 适用仓库：`smallinkfish1/Atomotheca`（2027-01-01）。
> 背景：main 已回退到 v0.6.0 基线并同步主文档；阶段 E 改为 Blender 式 UI（开发分支 `dev-ui-blender`，基线 `f6dfc2c`）。
> 说明：GitHub 连接器可以创建/更新 issue、子 issue、规划状态、挂已有 label/milestone；**不能创建 Milestones、自定义 Labels、Projects**，所以第 1–3 节需在 GitHub 网页手动完成，第 4 节由连接器执行。
>
> **2027-01-01 执行状态：暂缓（Batch 1 = `DEFERRED`，用户决定）**。已完成：8 个自定义 labels、Milestone `#1 v1.0.0 · Stage E Blender UI`。未完成：其余 6 个 Milestones、Project `Atomotheca Roadmap` + Views、12 条 Issues。原因：连接器 `issue_write` 实测返回 `403 Resource not accessible by integration`（只读接口正常，无 Issues 写权限；本机也无 `gh` CLI / token），且连接器无 milestone/project 创建接口；用户决定暂不启用 GitHub tracker，改为以本地文档 + `docs/development/` 跟踪。以后要恢复：先给连接器补 Issues（可选 Projects/Milestones）写权限或重新授权，再按本文 §4 执行（当前 Issues 仍为 0 条，无重复风险）。

## 0. 当前 GitHub 状态（设置前）

- 仓库：`smallinkfish1/Atomotheca`（默认分支 `main`，另有 `dev-ui-vim`、`dev-ui-blender`、`devlog`）
- Issues：0（暂缓创建）
- Milestones：1（`#1 v1.0.0 · Stage E Blender UI`；其余 6 个未建）
- Projects：未建（暂缓）
- Labels：10 个 GitHub 默认标签（`bug`、`documentation`、`enhancement`、`question`、`good first issue` 等）+ 8 个自定义标签已建（`epic`、`task`、`tech-debt`、`area: ui`、`area: layout`、`area: render`、`needs-decision`、`blocked`）

---

## 1. Milestones（手动创建 7 个；已建 1 个，其余 6 个暂缓）

路径：`Issues` → `Milestones` → `New milestone`。全部保持 **Open**，不填 due date。

| 标题（复制） | Description |
|---|---|
| `v1.0.0 · Stage E Blender UI` | Blender-style workbench on v0.6.0 baseline: W0–W3 + Q2–Q8 decisions; target 1.0.0 |
| `v1.1.0 · Stage F Atomic browsing` | 3D electron motion, shell spacing/focus, 2D textbook schematic, `--dump-schematic` |
| `v1.2.0 · Stage P GT periodic table` | Textbook/GregTech palettes, vector material icons, forms, full view |
| `v1.3.0 · Stage G Molecule editor` | Molecule editor, edit mode, `molfile_writer` |
| `v1.4.0 · Stage H Crystal creation` | 5 built-in crystals, cell 1..3, creation |
| `web-v1.5.0 · Stage I Web/WASM` | Web/WASM release line |
| `v2.0.0 · Final release` | Final close after all stages |

> 说明：`v0.6.0`、`v0.7.0-alpha1/2` 是已有历史 tag/Release，不再建 milestone；`v1.0.0` 里程碑对应当前阶段 E（原 Vim 预览线保留在 `v0.7.0-alpha1/2`，Blender UI 预览版本号待 Q7 决定，倾向 `0.8.0-alphaN`）。

---

## 2. 自定义 Labels（手动创建 8 个；已完成）

路径：`Issues` → `Labels` → `New label`。Color 填 Hex（不带 `#`）。默认的 `bug`、`documentation`、`enhancement`、`question` 继续使用，无需重建。

| 名称（复制） | Color | Description |
|---|---|---|
| `epic` | `5319e7` | Umbrella / phase-level tracking |
| `task` | `1d76db` | Concrete implementation or verification task |
| `tech-debt` | `fbca04` | Known technical debt or refactor |
| `area: ui` | `c5def5` | UI / workspace / panels |
| `area: layout` | `d4c5f9` | AreaLayout / workspace model |
| `area: render` | `bfdadc` | OpenGL rendering / viewport |
| `needs-decision` | `d876e3` | Waiting for owner decision |
| `blocked` | `b60205` | Blocked by another issue or decision |

---

## 3. Project（手动创建 1 个；暂缓，未建）

路径：仓库顶部 `Projects` → `New project`。

1. 模板：**Board**（或先用 Table 再切 Board）；名称：`Atomotheca Roadmap`。
2. 创建后：项目右上角 `…` → **Settings / Link a repository** → 选择 `smallinkfish1/Atomotheca`。
3. 项目右上角 `…` → **Workflows**：
   - 开启 **Auto-add to project**，Filter 填：`is:issue repo:smallinkfish1/Atomotheca`
   - 保存后，仓库里所有新 issue 会自动进入看板。
4. 列（Status 字段）：使用默认 `Todo / In Progress / Done` 即可；如需要可手动加 `Blocked`。
5. 注意：连接器无法写入 Project 的 Status 字段；issue 的 planning status（见第 4 节）由连接器设置，看板列可由你拖动或在 Project 中添加自动化规则。

---

## 4. Issues（第 1–3 节建好后，由连接器创建 12 条；当前暂缓，未执行）

统一正文模板：

```markdown
## 目标 / Summary

## 范围 / Scope
- [ ] ...

## 验收 / Acceptance
- [ ] ...

## 依赖 / Depends on

## 参考 / References
- 文档路径 / 分支
```

创建顺序：先建父 issue `E-1`，再用 `parent_issue_number` 创建 5 个子 issue；技术债与文档记录独立创建。

| 键 | 标题 | Labels | Milestone | 初始规划状态 | 父子 | 正文要点 |
|---|---|---|---|---|---|---|
| E-1 | `[Epic] Stage E: Blender-style UI (v1.0.0)` | `epic`、`area: ui` | `v1.0.0 · Stage E Blender UI` | Todo | 父 | 目标、基线 main/dev-ui-blender = v0.6.0、W0–W3 范围、收口 1.0.0；参考 `ARCHITECTURE_REVIEW.md` §5、`HANDOVER_REPORT.md` §4、`devlog/archive/atomotheca-ui-plans/blender-ui/plan-blender-ui.md` |
| E-2 | `[Decision] Blender UI Q2–Q8` | `needs-decision`、`question` | `v1.0.0 · Stage E Blender UI` | Todo | E-1 子 | Q2 Splash / Q3 `:` 命令条 / Q4 字体 TTF / Q5 快捷键 / Q6 工作区 / Q7 排期与版本线 / Q8 重复打开同类编辑器与 join 范围；含推荐默认与未定影响；Q1 已确认方案 A |
| W0 | `[W0] Prototype validation: layout + non-fullscreen 3D viewport` | `task`、`area: ui`、`area: layout`、`area: render` | `v1.0.0 · Stage E Blender UI` | Todo | E-1 子 | 时间盒 0.5–1 天、硬上限 1.5 天；最小 `app/layout` + `workspace_host` + `drawView(rectPx,...)` + 视口输入；6 项验收（ImGui 宿主选型、裁剪重绘、输入路由含 `WantCaptureMouse` 实测、GL 状态与 HiDPI、相机比例、拾取坐标）；决策门与失败退路；GUI 需用户自查 |
| W1 | `[W1] Workbench skeleton + legacy feature baseline migration` | `task`、`area: ui`、`area: layout` | `v1.0.0 · Stage E Blender UI` | Backlog | E-1 子 | layout join、workspace_model、workspace_host、editor_registry、区域渲染、4 工作区、旧面板机械嵌入 rect 内绘制；迁移 DoD；依赖 W0 + Q2–Q8 |
| W2 | `[W2] Feature migration complete + viewport interaction` | `task`、`area: ui`、`area: render` | `v1.0.0 · Stage E Blender UI` | Backlog | E-1 子 | 视口头部/工具栏/N 侧栏/gizmo、MMB/滚轮/LMB/RMB/F3、Properties 分页、Outliner、Library/2D/Output、隐藏 `:` 命令条与命令纯逻辑接入或移植、删除旧独立窗口路径；W2 门槛 = 功能保全清单打勾 + 删旧路径 |
| W3 | `[W3] Visual polish, responsive layout, docs and tests` | `task`、`area: ui` | `v1.0.0 · Stage E Blender UI` | Backlog | E-1 子 | 主题精修/图标/字体（仅 Q4 批准后）、键位总表与帮助、响应式、测试与文档/发布说明 |
| TD-1 | `[Tech debt][D-05] Mark bond inference source in UI` | `tech-debt`、`area: ui` | `v1.0.0 · Stage E Blender UI` | Todo | — | `Molecule` 增 `bondsInferred` 标记；控制面板/状态栏显示 `bonds: from file` 或 `bonds: inferred (covalent radii)`；行为与测试 |
| TD-2 | `[Tech debt][D-06] Label schematic models` | `tech-debt`、`area: ui` | `v1.0.0 · Stage E Blender UI` | Todo | — | 2D 玻尔视图与未来电子动画/能层缩放标注 schematic；阶段 F 前定契约；避免把示意模型说成真实轨迹/能量标尺 |
| TD-3 | `[Tech debt][D-01] Decide reuse and split of retained command logic` | `tech-debt`、`area: ui` | `v1.0.0 · Stage E Blender UI` | Backlog | — | `app/command.cpp` 352、`command_table.cpp` 445 仅测试编译；W1/W2 决定接入方式、按分类拆 handler；保持 `command_table` 单一来源与 27 条命令测试 |
| TD-4 | `[Tech debt][D-02] Split renderer.cpp passes` | `tech-debt`、`area: render` | 无 | Backlog | — | 1222 行三 pass 共用 `Resources`；独立重构（molecule/orbital/cloud）；验收 30 条回归与 0 warning；不阻塞 W0–W3 |
| TD-5 | `[Tech debt][D-04] Global state guardrail and audit` | `tech-debt`、`area: ui` | `v1.0.0 · Stage E Blender UI` | Backlog | — | 不做全局大重构；新子系统自持状态、禁止新增 `g_*`；WorkspaceState 方案；审计现有使用点 |
| DOC-1 | `[Docs] Sync main docs with v0.6.0 rollback baseline` | `documentation` | 无 | Done + closed | — | 记录已完成的主文档同步（回退、分支角色、测试仍是 5 组、版本 0.6.0）；创建后置 `Done` 并关闭 |

### 各 issue 验收要点（写入正文供实现与复核）

- **W0**：6 项验收（① ImGui 宿主方式选型；② 裁剪与重绘；③ 输入路由，含 `WantCaptureMouse` 压冻结 `input.cpp` 旧回调；④ GL 状态与 HiDPI 换算；⑤ 相机比例；⑥ 拾取坐标往返误差 <1 px）；不通过即停、带结论上报，不擅自改冻结文件。
- **W1**：4 个预置工作区可切换；区域可拆分/合并/调比例/换类型；旧功能在粗糙布局内全部可操作；30 条 `--dump*` 回归不变；0 warning、ctest 全绿。
- **W2**：`ARCHITECTURE_REVIEW.md` §5 / 归档 Blender 方案 §2.2 功能保全清单逐项可验证；旧独立窗口路径删除；`command` / `mode` 单测按新动作更新并全绿。
- **W3**：响应式（1280×720 / 1600×900 / 1920×1080 / 小窗）、快捷键/帮助、主题与图标（Q4 批准后字体）、文档/原理/release notes。
- **TD-1**：`Molecule` 有 `bondsInferred` 标记；UI 可见来源；`--dump*` 输出不变或有说明。
- **TD-2**：2D 视图/相关 UI 与文档标注 schematic；阶段 F 契约落档。
- **TD-3**：决定 `command.*` / `mode.*` 去留与接入方式；如拆分，`command` 675 checks 保持通过或同步更新。
- **TD-4**：renderer 拆分后 0 warning、ctest 5/5、30 条回归；不改变渲染顺序契约。
- **TD-5**：`app_state.h` 使用点清单；无新增 `g_*` 的策略写入 `ARCHITECTURE_REVIEW.md`；WorkspaceState 方案确认。
- **DOC-1**：文档同步提交 `f6dfc2c`；记录说明已归档，状态 Done + closed。

---

## 5. 建完后连接器的后续动作

1. 读取 `ui_get` 的 milestones / labels 确认名称与编号（milestone number 用于建 issue）。
2. 按第 4 节顺序创建 12 条 issue，设置 labels / milestone / planning status / 父子关系；DOC-1 建完置 Done 并关闭。
3. 回读 `list_issues` 校验（12 条、1 条关闭、无重复、子 issue 挂在 E-1 下）。
4. 更新 `HANDOVER_REPORT.md` §9「GitHub tracker」：填 Issue 编号 ↔ 键（E-1/E-2/W0–W3/TD-1..5/DOC-1）、Project 链接、Milestones 列表；同步 `AGENTS.md` 文档地图中的 tracker 指向。
5. 提交文档更新并推送 `main`（同时 fast-forward `dev-ui-blender`，fast-forward only，不 force、不动 `dev-ui-vim`/`devlog`）。

---

## 6. 约束与注意

- 不改代码/测试/CMake/CI/数据；不碰冻结项：`src/app/input.cpp` 本地改动、`web/`、`.github/workflows/web.yml`；`build.yml` 归用户维护。
- 不动 `dev-ui-vim`、`devlog` 分支；不改已有 tag（`v0.6.0`、`v0.7.0-alpha1/2` 保留历史）。
- 连接器不创建 Milestones / Labels / Projects，不写 Project Status；若 `ui_get` 查不到对应 label/milestone 就暂停，不用无效参数硬写。
- 任务/技术债/待决策的权威工程内容仍在根目录主文档；GitHub issues 是跟踪视图，重要变更双向同步（HANDOVER §9 维护编号映射）。

## 7. 相关文件

- 根目录：[AGENTS.md](../AGENTS.md)、[HANDOVER_REPORT.md](../HANDOVER_REPORT.md)、[IMPLEMENTATION_STATUS.md](../IMPLEMENTATION_STATUS.md)、[ARCHITECTURE_REVIEW.md](../ARCHITECTURE_REVIEW.md)、[PROJECT_INVENTORY.md](../PROJECT_INVENTORY.md)、[BUILD_TEST_BASELINE.md](../BUILD_TEST_BASELINE.md)、[README.md](../README.md)
- 归档：[Blender UI 方案](../devlog/archive/atomotheca-ui-plans/blender-ui/plan-blender-ui.md)

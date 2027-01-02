# 任务依赖图（DEPENDENCY_MAP）

> 配套：[EXECUTION_PLAN.md](EXECUTION_PLAN.md)、[TASK_PACKAGES.md](TASK_PACKAGES.md)、[DECISIONS_REQUIRED.md](DECISIONS_REQUIRED.md)。
> 图例：实线箭头 = 必须先完成；`USER` = 需要用户动作/决策/验收；`GATE` = 批次出口门槛；虚线 = 可并行（不改变硬依赖）。

## 1. 总览图（Mermaid）

```mermaid
flowchart TD
  subgraph B0["Batch 0：工程基线整理"]
    T001["T0-01 基线审计<br/>AUTO · 均衡"]
    T002["T0-02 干净构建与基线验证<br/>AUTO · 快速"]
    T003["T0-03 文档修正 + 规划入库<br/>AUTO · 均衡"]
    T004["T0-04 worktree + 保护引用<br/>AUTO · 快速"]
    T001 --> T002 --> T003 --> T004
  end

  subgraph B1["Batch 1：GitHub Tracker"]
    T101["T1-01 手动前置<br/>USER_ACTION · 快速"]
    T102["T1-02 创建 12 条 Issues<br/>AUTO · 均衡"]
    T103["T1-03 回填文档 + 推送<br/>AUTO · 快速"]
    T101 --> T102 --> T103
  end

  subgraph B2["Batch 2：W0 原型验证（dev-ui-blender worktree）"]
    T201["T2-01 app/layout + layout CTest<br/>AUTO · 均衡"]
    T202["T2-02 workspace_host 原型<br/>AUTO · 强推理"]
    T203["T2-03 非全屏视口渲染<br/>AUTO · 强推理"]
    T204["T2-04 视口输入路由<br/>AUTO · 强推理"]
    T205["T2-05 W0 验收 + GO/NO-GO<br/>USER_GATE · 均衡"]
    T201 --> T202 --> T203 --> T204 --> T205
  end

  subgraph B3["Batch 3：决策与 W1–W3 规划"]
    T301["T3-01 记录 Q2–Q8 决策<br/>USER_GATE → AUTO · 快速"]
    T302["T3-02 W1–W3 细化规划<br/>USER_GATE · 强推理"]
    T301 --> T302
    T205 -->|GO| T302
  end

  B0 --> B1
  T004 --> T103
  T103 --> T201
  T101 -.->|可提前并行| T001
  T301 -.->|Q2–Q8 答案可提前给出| T204
  T205 -->|NO-GO| D08["D-08 方案取舍决策<br/>（用户）"]
  D08 -.->|选备选方案| T201
```

> 注：Mermaid 中跨 subgraph 的 `B0 --> B1` 表示批次门槛（Batch 0 出口完成后才进入 Batch 1）；硬依赖以第 2 节表为准。

## 2. 硬依赖表

| 任务 | 直接前置 | 前置类型 | 可开始条件（全部满足） |
|---|---|---|---|
| T0-01 | — | — | 本轮规划文档已产出（未提交也可执行，T0-03 会提交） |
| T0-02 | T0-01 | 任务 | T0-01 报告完成，且无 `BLOCKED` |
| T0-03 | T0-01、T0-02 | 任务 | 基线审计与构建/测试结果已出；规划文档已就绪入库 |
| T0-04 | T0-03 | 任务 | main 与 dev-ui-blender 已同步并推送 |
| T1-01 | — | 用户动作 | 用户按 `docs/github-tracker-setup.md` 操作（可与 Batch 0 并行） |
| T1-02 | T1-01 | 任务（含用户前置） | `ui_get` 确认 7 个 milestones + 8 个 labels 存在，用户确认 Project/Views 就绪 |
| T1-03 | T1-02、T0-04 | 任务 | 12 条 issues 创建并读回校验完成；T0-04 报告完成 |
| T2-01 | T0-04、T1-03 | 任务 | Batch 1 出口达成；`../molecule-viewer-blender` worktree 就绪并同步到最新 `dev-ui-blender` |
| T2-02 | T2-01 | 任务 | T2-01 通过 `layout` CTest、0 warning，模块接口可用 |
| T2-03 | T2-01、T2-02 | 任务 | host 骨架可运行，能在原型模式拿到 View3D 逻辑矩形 |
| T2-04 | T2-02、T2-03 | 任务 | 视口渲染已接入原型，可在视口内做输入路由 |
| T2-05 | T2-01..T2-04 | 任务 + 用户验收 | 四项 W0 编码任务完成；AI 门禁通过；用户完成六项 GUI 自查并给出 GO/NO-GO |
| T3-01 | 用户回答 Q2–Q8 | 用户输入（`USER_GATE`） | 用户对 D-01..D-07 给出答案（或“按推荐默认”） |
| T3-02 | T2-05 = GO、T3-01 | 任务 + 用户门 | W0 通过；Q2–Q8 已落档；T3-02 产出需用户审批（D-10）后才允许 W1 开工 |

> 依赖原则：**严格单线**贯穿关键路径；任何任务在前置未完成或无用户确认时不得提前执行（除图中标注的并行机会）。

## 3. 批次门槛（Gate）

| Gate | 位置 | 通过条件 | 不通过时的处理 |
|---|---|---|---|
| G0 | Batch 0 出口 | T0-01..T0-04 全部 DONE；构建 0 warning、ctest 5/5、30 回归通过；文档无漂移；worktree 就绪；保护引用快照已记录 | 出现阻塞 → 逐任务 `BLOCKED` 报告；不进入 Batch 1 的自动任务（T1-01 用户操作可继续准备） |
| G1 | Batch 1 出口 | T1-01 用户确认；T1-02 12 条 issues 读回校验通过；T1-03 文档映射已提交推送 | 缺 milestone/label → 等 T1-01 补齐；用户放弃某 Project/View → 按 D-09 缩减方案执行；不带错号写入 |

> **2027-01-01 更新**：Batch 1 按用户决定 `DEFERRED`（D-09 C），G1 豁免；`T2-01` 不再等待 `T1-03`，仅依赖 `T0-04`（worktree 就绪）。关键路径跳过 Batch 1：`T0-01 → T0-02 → T0-03 → T0-04 → T2-01 → T2-02 → T2-03 → T2-04 → T2-05（用户验收）→ T3-02`。
| G2 | Batch 2 出口 | T2-01..T2-05 DONE；AI 门禁全过；用户六项验收结论为 GO | NO-GO → 不进入 W1；按 D-08 选备选方案；若 `WantCaptureMouse` 失败 → 停手讨论，不改冻结 `input.cpp` |
| G3 | Batch 3 出口 | T3-01 决策已落档；T3-02 W1–W3 细化任务包产出并获用户审批（D-10） | 用户未审批 → 不启动 W1；W1–W3 计划退回修改 |

## 4. 关键路径与并行机会

**关键路径（14 个节点中的主链）**
`T0-01 → T0-02 → T0-03 → T0-04 → T1-01（用户）→ T1-02 → T1-03 → T2-01 → T2-02 → T2-03 → T2-04 → T2-05（用户）→ T3-02（用户审批）`
（`T3-01` 不在主链上，但必须在 T3-02 之前完成；`T1-01` 可与 Batch 0 并行开始，可缩短等待。）

**可并行（不改变硬依赖）**
- `T1-01`（用户手动建 milestones/Project/Views）可与 Batch 0 同时进行。
- `T3-01`（Q2–Q8 决策记录）可在 Batch 2 期间用户给答案后由 AI 先落档，不必等 T2-05。
- Batch 2 内部不建议并行编码：T2-01 → T2-02 → T2-03 → T2-04 串行，原因是 `workspace_host` / `main.cpp` / `renderer` 接口相互依赖，且 W0 时间盒很短（0.5–1 天，硬上限 1.5 天）。
- 若 W0 通过且后续 W1–W3 获批，W2 的独立编辑器（Properties/Outliner/Library/Output）可在接口冻结后并行给多代理（由 T3-02 规划）；**本计划内不并行**。

**建议执行窗口（非承诺，仅供排序）**
1. Batch 0：0.5–0.75 天（AI 可连续完成）。
2. Batch 1：用户 10–15 分钟手动前置 + AI 0.25–0.5 天。
3. Batch 2：0.5–1 天编码与 AI 验证（硬上限 1.5 天）+ 用户 GUI 验收 15–30 分钟。
4. Batch 3：用户决策 + 0.25–0.5 天规划与审批。
总计约 2–3 个工作日，取决于用户手动与验收响应时间；**不含 W1–W3 实现**。

## 5. 文件/目录所有权映射（避免冲突）

| 范围 | 涉及任务 | 说明 |
|---|---|---|
| `docs/development/`（计划与报告） | T0-01、T0-02、T0-03、T0-04、T1-02、T1-03、T2-05、T3-01、T3-02 | 规划文档 T0-03 首次入库；报告在各自任务提交；W0 阶段提交到 `dev-ui-blender` |
| 根文档（README/AGENTS/5 主文档） | T0-03、T1-03、T2-05、T3-01、T3-02 | 仅事实/状态回填；不改归档原文 |
| `src/app/layout.h/.cpp`、`tests/test_layout.cpp` | T2-01（新增）、T2-02 以后引用 | `layout` 纯逻辑不得 include ImGui/GL |
| `src/ui/viewport_rect.h`（及测试） | T2-03、T2-04 复用 | 纯数学工具；无 ImGui/GL |
| `src/ui/workspace_host.h/.cpp` | T2-02 新增；T2-03/T2-04 修改 | W0 原型宿主；状态自持，不新增 `g_*` |
| `src/app/cli.h/.cpp`、`src/main.cpp`、`CMakeLists.txt` | T2-02、T2-03 | 仅加 `--w0-prototype` 分支与源文件条目；默认路径不变 |
| `src/render/renderer.h/.cpp`、`src/app/camera.h` | T2-03 | 新增 `drawView` / aspect 投影入口，保留旧接口行为 |
| `src/app/input.cpp`、`web/`、`.github/workflows/web.yml`、`build.yml` | **任何任务都不得修改** | 冻结项；仅用户明确解冻（D-08）才可谈 |
| `dev-ui-vim`、`devlog` 分支、所有 tags | **任何任务都不得修改/删除** | 只读保护引用；T0-04 记录快照 |

## 6. 用户输入/决策节点汇总

| 节点 | 任务 | 用户需要做什么 | 影响范围 |
|---|---|---|---|
| USER-1 | T1-01 | 补 6 个 milestones + 建 Project `Atomotheca Roadmap` + 3 个 Views + auto-add 规则（labels 已完成）；回复确认 | T1-02、T1-03、Batch 1 出口 |
| USER-2 | T2-05 | 按六项清单运行 `--w0-prototype` 自查并给 GO/NO-GO | 是否进入 W1（T3-02） |
| USER-3 | T3-01 | 回答 Q2–Q8（D-01..D-07） | W1–W3 方案与版本线 |
| USER-4 | T3-02 | 审批 W1–W3 细化任务包（D-10） | 何时开始 W1 |
| USER-5（条件） | T2-05 NO-GO | 在 D-08 中选备选方案（含是否解冻 `input.cpp`） | W0 返工方向 |

## 7. 依赖不变式（执行时检查）

1. `T1-02` 之前必须 `ui_get` 确认 milestone 与 label 存在；缺失即停，不硬写。
2. `T2-01` 之前必须 `T1-03` 已把文档映射提交并推送，且 `T0-04` worktree 基于最新 `dev-ui-blender`。
3. W0 期间（T2-01..T2-05）不得 `git push origin main`；只在 `dev-ui-blender` 提交与推送；冻结文件 diff 必须为空。
4. `T2-05` 未得到用户 GO 前，禁止启动 `T3-02` 的 W1–W3 规划之外的任何 W1 代码；即使 GO，也需用户批准 T3-02（D-10）后才可开始 W1 实现。
5. 任何任务发现前置未满足或依赖出现 `BLOCKED` → 停止并登记，不跳过、不自行改计划。

## 8. W1–W3 细化依赖（T3-02 产出，2027-01-02；详见 W1_W3_PLAN.md §4）

- 用户门：**D-10 审批** → `W1-01`。
- 关键路径：`W1-01 → W1-02 → W1-04 → W1-07 → W1-11 → W2-00 → W2-01 → W2-02 → W2-03 → W2-07 → W2-08 → W3-01 → W3-05 → W3-06`。
- 审查整改增补（2027-01-02，外部 AI 审查基线 `5a6d611`，复核见 `CODE_REVIEW_2027-01-02.md`）：`W1-11 → W2-00`（状态模型与约束收口，AUTO）→ `W2-01`；F-003 host 拆分并入 `W2-01`/`W2-02`；F-004 规则在 `W2-00` 确立、`W2-04`/`W2-05` 落地。
- 并行点：`W1-05` / `W1-06` / `W1-07` / `W1-08` / `W1-09`（不同文件）；`W2-04` / `W2-05`。
- 用户验收门：`W1-11`（粗验）、`W2-08`（验收；`W2-07` 另需确认删除旧路径）、`W3-06`（最终验收）。

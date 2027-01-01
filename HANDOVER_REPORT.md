---
doc: handover-report
last_updated: 2027-01-01
baseline_commit: 17c7e53
version: 0.7.0-alpha3 (tag pending)
---

# HANDOVER_REPORT — 交接与下一步

> 本文件回答「现在在哪、等谁决定什么、接下来按什么顺序做、哪些不能碰」。
> 接手前按 §7 顺序读文档；事实清单见 [PROJECT_INVENTORY.md](PROJECT_INVENTORY.md)，状态见
> [IMPLEMENTATION_STATUS.md](IMPLEMENTATION_STATUS.md)，架构/风险见 [ARCHITECTURE_REVIEW.md](ARCHITECTURE_REVIEW.md)，
> 验证基线见 [BUILD_TEST_BASELINE.md](BUILD_TEST_BASELINE.md)。

## §1 当前快照（2027-01-01）

- 仓库：`main` 分支，HEAD `17c7e53`（`update:LICENSE`）；`v0.7.0-alpha3` **尚未打 tag**（最新 tag `v0.7.0-alpha2` = `eca04c4`）。
- 代码：阶段 E Vim 式 Shell 做到 **D45**（模式状态机、27 条命令表、Command 输入框、动作落地）；CTest 5/5、30 条 CLI 回归通过、clean 重建 0 warning。
- **方向变更待确认**：用户 2026-12-31 提出把 UI 改为 **Blender 式工作台**；2027-01-01 认可总体方向并给出 6 条修订意见（已写入 `devlog/archive/atomotheca-ui-plans/blender-ui/plan-blender-ui.md` 修订版）。**旧计划 D46–D49 已停止推进**（`SUPERSEDED`），等用户回答 Q2–Q8 后重排。
- 文档：2027-01-01 精简为根目录 **5 份主文档** + 精简 `AGENTS.md`；旧 `devlog/{generalplan,dailyplan,milestone,backlog}.md` 与 `atomotheca-ui-plans/` 原文移入 `devlog/archive/`（只读历史，非规范）。
- 工作区未提交/冻结项（保留不动）：`src/app/input.cpp` 的既有本地修改（` M`）；`web/` 与 `.github/workflows/web.yml`（未跟踪）。**不要提交它们**。

## §2 最近完成

| 日期 / 范围 | 内容 | 提交 / 证据 |
|---|---|---|
| D43–D45（2026-12-26） | 主题与 Shell 骨架 → 启动页与 Molecules 面板 → 模式状态机 / 命令解析 / 27 条命令表 / Command 输入框 / 动作落地；Esc 不再退出（`:q` 退出）；测试增至 5 组 | devlog `ac3be39`；main `c86f5ac`（代码）、`b426e20`（docs）；`principles/day43-…`、`day44-…`、`day45-…` 共 3 篇 |
| Blender UI 方案（2026-12-31 / 2027-01-01） | 初版对照方案；按用户 6 条评审修订（状态所有权、AreaLayout 范围、单 Viewport 策略、W0 原型、工期重估、迁移优先、方案自身风险） | main `1b2bae2`、`f604e79`；原文在 `devlog/archive/atomotheca-ui-plans/blender-ui/plan-blender-ui.md` |
| 文档精简（2027-01-01） | 5 份根目录主文档 + 精简 AGENTS；旧计划归档；README 仅修失效链接 | 本次两次 `docs:` 提交（`git log --oneline -5` 查看）；旧文档入口见 `devlog/archive/README.md` |

## §3 当前阻塞与待决策（等待用户）

**必须先回答的 Q2–Q8**（来自 Blender 方案 §11；Q1 已确认 = 方案 A 自研 AreaLayout，不动 ImGui docking / `build.yml`）：

| # | 问题 | 推荐默认（未回答前不视为已定） | 未定会阻塞什么 |
|---|---|---|---|
| Q2 | 启动画面：可选 Splash（版本/示例/Open/About，Esc/点击关闭），还是直接进 `Atom` 工作区？原 Vim 启动页是否退役？ | `Atom` 工作区 + 无文件参数时显示可关闭的 Splash | W1 的首屏与启动逻辑 |
| Q3 | 命令行 `:` 是否保留为**默认隐藏**的快捷命令条（F3 搜索为主）？ | 保留（D43–D45 解析/补全/历史复用为后端） | 命令 UI 接入方式、`shell_actions` 改造范围 |
| Q4 | 是否允许引入一份小型开源 ASCII TTF（约 100–300 KB，随仓库/构建）以接近 Blender 观感？ | 允许，但只在 **W3 视觉阶段**引入；未批则沿用内置字体 | W3 主题/字体；不影响 W1–W2 |
| Q5 | 旧快捷键（`Space A I O C N E P L V +/-` 等）是否保留为兼容别名？`hjkl` 退场？ | 非冲突键位尽量保留并写进帮助；`hjkl` 不保留 | 新键位表与 Help |
| Q6 | 工作区清单 `Atom / Periodic / Energy / Crystal`（+阶段 G `Edit`）是否够用？是否要单独 `Molecules`？ | 这 4 个 + `Edit` 预留 | 工作区预置布局与迁移落点 |
| Q7 | 排期与版本：接受阶段 E 延长（基准 15–22 天，W0 后重估、非承诺）、F/P/G/H 顺延？预览线继续 `0.7.0-alphaN` 还是新起 `0.8.0-alphaN`？ | 接受顺延；版本线等 W0 通过后再定（草案倾向 `0.8.0-alphaN`） | 版本号、`CMakeLists` 后缀、tag 与发布说明回填 |
| Q8 | 除 View3D（v1 限 1 个）外，允许同一工作区重复打开同类编辑器（独立实例状态、共享会话数据）？`join` v1 仅兄弟叶子？ | 允许重复；`join` 仅兄弟叶子（兄弟是子树时禁用并留 backlog） | 实例状态模型与 W1 布局操作 |

**其他用户侧待办（AI 不代做）**
- 打 tag：`v0.7.0-alpha3` 指向包含 D45 的 main 提交（本次文档重构后也可）；`-alpha` 不会被 CI 自动标 prerelease，需在 GitHub Release 页手动勾 "Set as a pre-release"。
- GUI 自查：按 devlog 分支 `principles/day45-模式状态机与命令表.md` §10 的 24 条清单运行 `./build/molecule_viewer`（本环境无显示器，AI 未跑 GUI）。
- 版本线 / 字体 / 启动页等 Q2–Q8 的最终取舍；Windows 实机运行验证。

## §4 下一步（按顺序，不跳步）

1. **等用户回答 Q2–Q8**（上表）。答案到达后把它们写进本文件 §3（标为已确认）与 [IMPLEMENTATION_STATUS.md](IMPLEMENTATION_STATUS.md) §2/§6，
   并据答案重排阶段 E 的 W0–W3 与版本线；**旧 Vim 计划（D46–D49）不再恢复**。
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
   → 可选手势（角落拖动拆分，成本 >1 天即砍）。W1–W2 禁止投入图标集/字体/主题精修/动效；W2 结束门槛 = 功能保全清单全打勾 + 删除旧 Shell 绘制路径。
5. 悬而未决的 backlog 不清零但不插队：f 轨道形状、点云跟随原子、GT 周期表（S-P）、分子编辑器（S-G）、晶体创建（S-H）、Web（S-I）——都等 UI 方向和排期确认后按新计划推进。

## §5 不要做 / 雷区

- **不要按旧 Vim 计划继续 D46**（参数补全 / Output 浮层 / 面板套壳等）——已被 Blender 方案取代，等重排。
- **不碰冻结项**：`src/app/input.cpp`（保留既有本地改动，不提交、不修改，除非用户明确解冻）；`web/`、`.github/workflows/web.yml`；`build.yml` 归用户维护不擅改。
- **不自动打 tag**、不 force push、不改写已推送历史；推送仅按既有授权用指定 SSH 命令；`git add` 只列文件，**禁止 `-A`**。
- **不自动启动可见 GUI / 截图**；无法验证的 GUI 项写清 `UNVERIFIED` 并把预期结果写进 devlog 让用户自查。
- **不新增全局状态**：Blender 方案期间新子系统自持状态；`g_shell`→`g_workspace` 是唯一替换；不做全局大重构。
- **不动归档原文**：`devlog/archive/` 只读；`devlog` 分支的 `principles/` 与 `releasenotes/` 流程照旧保留（见 AGENTS.md）。
- **不 `rm -rf build/`**；全新构建用 `cmake-build-*` 目录；不改用户系统包 / 个人目录 / `.workbuddy` 项目数据。
- **不借迁移重写业务**：旧面板先机械包进 rect 保证可用，不顺手改其内部逻辑（属后续阶段）。
- **不伪造验证**：未跑的测试不写通过；新增告警视为未完成；不为了过测试改正确预期或删旧功能。

## §6 关键风险 watchlist（详见 ARCHITECTURE_REVIEW §6）

| ID | 一句话 | 当前动作 |
|---|---|---|
| W-06 | `WantCaptureMouse` 能否压住冻结 `input.cpp` 的鼠标回调**从未实测** | W0 第 3 项专测；失败即停并上报 |
| W-01 / W-04 | 自研布局滑向通用 GUI 框架；单视口假设被写进模型/接口 | 守 §5 封闭清单与行数预算；模型/接口按 0..N 视口设计并单测 |
| W-02 / W-05 | 迁移期新旧 UI 并存、迁移量是真正大头（旧面板约 2400 行按顶层窗口写死） | 每个编辑器 DoD 含删旧路径；W0 后单列迁移重估；机械改造优先 |
| W-03 | 借 UI 重做冲动重构 30+ 全局 | 只禁新增、不全面重构；`g_shell`→`g_workspace` 唯一替换 |
| W-07 | `drawView` GL 状态恢复不干净破坏 ImGui | W0 第 4 项验证；状态成对保存/恢复 |
| W-09 / W-11 | 文档漂移/虚假完成；Q2–Q8 未定就开工返工 | 每任务更新主文档 + 证据；W1 开工前 Q2–Q8 必须定稿 |
| W-08 / W-10 | 工期被当承诺；Windows/MSVC 告警与 ASCII 回退 | 完成以验收清单为准；ASCII 0 扫描 + Linux 0 warning，Windows 交 CI |

另有两项科学表述缺口需在下一批小修处理（`ARCHITECTURE_REVIEW` D-05 / D-06）：
键推断来源（文件键表 vs 共价半径启发式）在 UI 上不可见；2D 玻尔视图与未来电子动画/能层缩放需显式标注 `schematic`。

## §7 接手快速路径

1. 读文档顺序：`AGENTS.md` → 本文件 → `IMPLEMENTATION_STATUS.md` §1/§2/§6 → `ARCHITECTURE_REVIEW.md` §2/§5/§6 → `BUILD_TEST_BASELINE.md` §1–§4 → `PROJECT_INVENTORY.md` 按需查。
   旧细节才查 `devlog/archive/`（只读参考，非规范）。
2. 开工前检查：`git status --short`（确认冻结项仍在、无意外改动）；`git log --oneline -5`；`./build/molecule_viewer --version`。
3. 验证命令（改动代码时）：`cmake --build build -j$(nproc)`（0 warning）→ `ctest --test-dir build --output-on-failure`（5/5）→ 按
   [BUILD_TEST_BASELINE.md](BUILD_TEST_BASELINE.md) §4 跑 30 条回归 + `--dump-cache-stats` → §5 静态检查。
4. 收尾义务：更新受影响的主文档（通常是 `IMPLEMENTATION_STATUS` + 本文件 + 视情况 `PROJECT_INVENTORY`/`ARCHITECTURE_REVIEW`/`BUILD_TEST_BASELINE`）；
   功能/操作/CLI 变化时同步 `README.md`；按 devlog 约定写 `principles/dayNN-*.md` 与 `releasenotes/dayNN-*.md`（在 `devlog` 分支 worktree）；
   提交信息 `feat|fix|docs|refactor(scope): 摘要`，代码与文档分开提交，按授权推送 `main` / `devlog`。
5. 一次只推进用户指定的一项/一天；不确定的科学/架构问题先提出并给选项，不擅自改方向。

## §8 验证边界声明（当前环境）

- 可验证：Linux 编译（0 warning）、CTest 5 组、30 条 CLI 回归、静态检查、纯逻辑单测、文档内链接与一致性。
- **不可验证**：GUI 视觉与鼠标/键盘交互（无显示服务器）、Windows MSVC 运行、macOS、Web/WASM（冻结）、发布流水线实跑。
  这些项在文档中一律标 `UNVERIFIED`，并在需要时给出用户自查步骤与预期结果；不得写成已验证。

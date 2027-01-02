---
doc: implementation-status
last_updated: 2027-01-02
baseline_commit: f7e3e70
version: 0.8.0-alpha1
---

# IMPLEMENTATION_STATUS — 计划 vs 实际

> 本文件是「做到哪一步」的唯一来源。只记录状态、证据与差距；能力清单见
> [PROJECT_INVENTORY.md](PROJECT_INVENTORY.md)，架构与目标见 [ARCHITECTURE_REVIEW.md](ARCHITECTURE_REVIEW.md)，
> 下一步与待决策见 [HANDOVER_REPORT.md](HANDOVER_REPORT.md)。
>
> 状态词固定使用：`DONE` / `PARTIAL` / `PLANNED` / `NOT_STARTED` / `PENDING_DECISION` / `FROZEN` /
> `SUPERSEDED` / `UNVERIFIED` / `BLOCKED`。

## §1 当前快照（2027-01-01 回退后）

| 项 | 值 |
|---|---|
| 分支 / HEAD | `dev-ui-blender`（W1 完成，见 `git log`）；`main` 仍是 v0.6.0 代码基线（合回 main 由用户决定） |
| 版本字符串 | `Molecule Viewer v0.8.0-alpha1`（`CMakeLists.txt`: `project(VERSION 0.8.0)` + `MV_VERSION_SUFFIX "-alpha1"`；阶段 E 预览线） |
| 远端分支 | `dev-ui-blender`（W1 完成 + `v0.8.0-alpha1` 版本提交）；`main` = `3662e90`（代码 v0.6.0 基线 + 文档）；`dev-ui-vim` = `07ea1b5`；`devlog` = 新增 day46 发版说明 |
| 代码基线 | v0.6.0（`d49983b`）+ 保留的命令纯逻辑与测试；相对 v0.6.0 额外的源码/测试只有 8 个文件（见 §4） |
| 测试 | CTest **9/9**：`element_data` 6457、`crystal_data` 48、`chemistry_data` 28170、`command` 675、`mode` 18、`layout` 401、`workspace` 344、`editor_registry` 369、`viewport` 66 |
| 构建 / 回归 | Linux Release 构建 0 warning；`--version` → `Molecule Viewer v0.8.0-alpha1`；`--help` 除首行版本号外不变；CLI `--dump*` 正常执行（`build/regress/d41` 快照缺失，未逐字节比对）；`--dump-cache-stats` exit 0 |
| Tag | 已打 tag 保留不动：`v0.6.0`（`d49983b`）、历史 Vim 预览 `v0.7.0-alpha1`（`f5851d8`）/ `v0.7.0-alpha2`（`eca04c4`）；当前 main 未打新 tag |
| 冻结未提交 | `src/app/input.cpp` 的既有本地改动；`web/`、`.github/workflows/web.yml` 未跟踪；均不提交、不修改 |
| 当前主线 | 阶段 E 改为 **Blender 式 UI**（基线 = main `f7e3e70`，开发在 `dev-ui-blender`）；`docs/development/` 执行计划：Batch 0 已完成、Batch 1 GitHub tracker 暂缓、**W0 DONE（2027-01-02 用户验收 GO）**、**D-10 已批准全部 25 任务**、****W1 全部 DONE（W1-01..W1-11，2027-01-02 用户粗验通过；默认切新工作台 + 临时 `--legacy-ui`；报告 `reports/W1-01..11.md`）**；阶段 E 预览发版 **`v0.8.0-alpha1`**（版本 `0.8.0` + `-alpha1`，发版说明 `devlog` 分支 day46，tag 待用户打）；下一步 **W2-00（外部审查整改，2027-01-02 纳入 W2 计划）→ W2-01**；Q2–Q8 已确认（2027-01-01 全 A；D-05 Crystal 暂不设）；原 Vim 计划 D46–D49 不再推进 |

## §2 阶段总表

| ID | 阶段 / 范围 | 版本段 | 原计划日 | 收口 tag | 状态 |
|---|---|---|---|---|---|
| S-A | A 原子与离子补完（D22–D27） | `0.3.x` | D27 | `v0.3.2`（已打） | DONE |
| S-B | B 化学规则引擎与 118 元素数据（D28–D33） | `0.4.x` | D33 | `v0.4.0`（`9e6a25f` 已打） | DONE |
| S-C | C 周期表补全与元素详情 / 离子（D34–D38） | `0.5.x` | D38 | `v0.5.0`（`932c4bb` 已打） | DONE |
| S-D | D 能级图与轨道面板接入新引擎（D39–D42） | `0.6.x` | D42 | `v0.6.0`（`d49983b` 已打） | DONE（当前 main 代码基线） |
| S-E-old | 原 E Vim 式 Shell（D43–D49） | `0.7.0-alphaN`（历史） | D43–D49 | `v0.7.0-alpha1/2`（历史预览） | **已回退**：D43–D45 代码保存在 `dev-ui-vim`（`07ea1b5`）；D46–D49 `SUPERSEDED`，不在 main |
| S-E | E Blender 式工作台（重做，目标 `1.0.0`） | `0.8.0-alphaN`（Q7 已定）→ `1.0.0` | 待重排（W0 → W1–W3） | — | `PARTIAL`（W0 DONE；W1 DONE（用户粗验通过）；预览版 `v0.8.0-alpha1` 待打 tag）：Batch 0 完成；W0 完成；D-10 已批准全部 25 任务；W1-01..W1-11 完成（默认新工作台、三工作区、区域 Split/Join/Close/Change Editor、Periodic/Energy/Properties/Schematic2D/Library 迁移、标签裁剪、Splash、Properties 滚动/最小宽度修复；0 warning、ctest 9/9、`main.cpp` 220 行）；Q2–Q8 已确认；2027-01-02 外部审查整改纳入 W2（新增 W2-00，W1–W3 共 26 任务，见 `docs/development/CODE_REVIEW_2027-01-02.md`）；下一步 W2-00 → W2-01；worktree `../molecule-viewer-blender` |
| S-F | F 原子浏览增强（3D 电子运动、能层间距/聚焦、2D 课本示意图、`--dump-schematic`） | `1.1.0` | 原 D50–D56 | — | PLANNED |
| S-P | P GT 周期表专项 | `1.2.0` | 原 D57–D61 | — | PLANNED |
| S-G | G 分子编辑器 | `1.3.0` | 原 D62–D68 | — | PLANNED |
| S-H | H 晶体 / 晶胞与离子化合物创建 | `1.4.0` | 原 D69–D74 | — | PLANNED |
| S-I | I Web / WebAssembly 网页版（独立线） | `web-v1.5.0` | 原 D75+ | — | PLANNED / 部分代码 `FROZEN`（D27 已打通并实测） |
| S-Z | 最终收口 | `2.0.0` | 待定 | — | PLANNED |

版本规则：阶段 A–D 为 `0.3`–`0.6`；阶段 E（UI 完成）收口即 **`1.0.0`**；之后 F `1.1` / P `1.2` / G `1.3` / H `1.4`；
第三位 = 阶段内第几次发布、只增不复用；Web 线 `web-v1.5.0`；最终 `2.0.0`。`v0.7.0-alpha1/2` 已被历史 Vim 预览占用，
Blender UI 预览线建议另起 `0.8.0-alphaN`（待 Q7 确认）。

## §3 能力核对表（按 PROJECT_INVENTORY §4 的 `F-xx`）

| ID | 状态 | 证据 | 差距 / 备注 |
|---|---|---|---|
| F-01 | DONE | `src/molfile.h`；README 格式说明 | 无键表时按共价半径推断，界面未标注（D-05） |
| F-02 | DONE | Space；`renderer.cpp` | GUI 效果 `UNVERIFIED`（无显示服务器，下同） |
| F-03 | DONE | `app/input.cpp`、`app/camera.h` | 拖拽旋转、滚轮缩放、自动旋转；无 pan |
| F-04 | DONE | `picking.h`、`control_panel.cpp` | 点击 / Shift 加选 / 标签策略 |
| F-05 | DONE | `app/scene.cpp`、`control_panel.cpp` | 键长 / 键角测量 |
| F-06 | DONE | `ui/atom_view_2d.{h,cpp}`、`V` 键 | 旧玻尔视图（同心圆 + 电子点）；阶段 F 改课本式并标 schematic（D-06） |
| F-07 | DONE | 118 格周期表 + 详情面板；`--dump-table` 回归 | 周期表默认可见（P 切换）；GUI 未验证 |
| F-08 | DONE | `chemistry/`；`chemistry_data` 28170 checks；`--dump` / `--dump-shells` / `--dump-cache-stats` | 仅 `charge=0` 缓存；`\|charge\|>8` invalid |
| F-09 | DONE | `ui/energy_diagram.{h,cpp}`；`--dump-levels` 回归 | 默认隐藏（L 切换）；仅纵向滚动 |
| F-10 | DONE | 9 种形状 `orbital/shape.cpp`；`--dump-orbital` 回归 | 无 f 形状（D-09）；相位未染色（D-11） |
| F-11 | DONE | `orbital/cloud.cpp`；`--dump-cloud` 回归 | 仅氢样径向函数；点云不排序（D-08/D-10） |
| F-12 | DONE | `scene/atom_scene.cpp`、`--dump-atom3d` 回归 | 电子静止；与晶体互斥 |
| F-13 | DONE | `data/crystal*.cpp`、`--dump-crystal` 回归；D25 真机截图历史 | 仅 NaCl 一个晶体 |
| F-14 | DONE | `chemistry/transition.*`、`app/excitation.*`；`--dump-transition` 回归 | 无 `excitation.cpp` 单测（D-13）；波长示意值 |
| F-15 | `SUPERSEDED` | 原启动页 `ui/startup.*` 仅在 `dev-ui-vim` 分支 | 不在 main；Blender 方案改为可选 Splash（Q2） |
| F-16 | `SUPERSEDED` | 原 Vim Shell `ui/shell.*`、`theme.*` 仅在 `dev-ui-vim` | 不在 main；Blender 方案重建工作台 |
| F-17 | PARTIAL（仅测试库） | `app/command.*`、`command_table.cpp`、`mode.*` 保留；`command` 675 / `mode` 18 checks | 27 条命令纯逻辑留在 main，但**未接入主程序 UI**（无命令输入框/动作层）；UI 外壳在 `dev-ui-vim`；去留待 W1/W2（D-01） |
| F-18 | `SUPERSEDED` | 原 Molecules 面板 `ui/molecules_panel.*` 仅在 `dev-ui-vim` | 不在 main；Library 编辑器在 Blender W2 |
| F-19 | DONE | `src/app/cli.cpp`；30 条回归基线 | — |

## §4 回退与分支记录（2027-01-01）

| 项 | 内容 |
|---|---|
| 回退提交 | `f7e3e70` `revert(ui): roll back main code to v0.6.0 baseline, keep command pure logic`；main 现为 v0.6.0 代码 + 保留命令纯逻辑 |
| Vim 分支 | `dev-ui-vim` = `07ea1b5`（回退前 main）：含 D43–D45 完整 Vim 式 Shell（启动页、主题、Shell、Command 输入框、27 条命令接线、动作落地、旧面板接回）与当时文档 |
| Blender 分支 | `dev-ui-blender` = `f7e3e70`（与 main 同提交）：Blender 式 UI 开发起点 |
| 从 main 删除的 Vim 外壳文件 | `src/ui/command_line.*`、`molecules_panel.*`、`shell.*`、`shell_actions.*`、`startup.*`、`theme.*`（共 12 个），仅在 `dev-ui-vim` |
| 保留在 main 的命令纯逻辑 | `src/app/command.h/.cpp`、`command_table.cpp`、`mode.h/.cpp`；`tests/test_command.cpp`、`test_mode.cpp`；`tests/CMakeLists.txt` 追加 `command` / `mode` 测试目标（不进入 `molecule_viewer` 可执行文件） |
| 恢复为 v0.6.0 的文件 | `CMakeLists.txt`（版本 `0.6.0`、无后缀）、`src/app/app_state.h`、`src/app/cli.{h,cpp}`、`src/main.cpp`、`src/ui/periodic_table.h` |
| 回退后验证 | 构建 0 warning；ctest 5/5（6457 + 48 + 28170 + 675 + 18）；30 条 CLI 回归 29 条与 D41 基线逐字节一致 + `--dump-levels U` 正常；`--dump-cache-stats` exit 0；glad 3 行、JSON include 3 文件、ASCII `TOTAL 0` |

## §5 原阶段 E 剩余计划（均 `SUPERSEDED`，仅备查）

| 原日 | 原计划内容 | 状态 | 与 Blender 方案的关系 |
|---|---|---|---|
| D46 | 参数补全、Output 浮层、`:dump*` | SUPERSEDED | 命令纯逻辑保留；Output 改为 Output 编辑器；细节待 W1/W2 |
| D47 | 面板注册表、Esc 选择器、现有面板套壳 | SUPERSEDED | 改为编辑器注册表 + AreaLayout host |
| D48 | `hjkl`、Help、`:set`、响应式 | SUPERSEDED | `hjkl` 退场（Q5）；Help/Preferences 与响应式并入 W2/W3 |
| D49 | 阶段 E 收口（`v1.0.0`） | SUPERSEDED | Blender 工作台完成后收口，仍目标 `1.0.0` |

## §6 Blender 式 UI 方案状态（当前主线，待确认）

来源：`devlog/archive/atomotheca-ui-plans/blender-ui/plan-blender-ui.md`（2026-12-31 初版，2027-01-01 按 6 条评审修订）；
对应提交 `1b2bae2`、`f604e79`。**基线改为 main `f7e3e70`（v0.6.0 代码 + 保留命令纯逻辑），开发分支 `dev-ui-blender`。**
原方案中「保留 D43–D45 Vim Shell 命令系统与动作层」调整为：main 保留命令解析/命令表/模式纯逻辑；`command_line.*` /
`shell_actions.*` / `theme.*` 等 UI 外壳在 `dev-ui-vim`，W1/W2 按需移植或重写（见 ARCHITECTURE_REVIEW §5、HANDOVER §4）。

已确认（2027-01-01 用户评审）：布局采用 **方案 A 自研 `app/layout.*` AreaLayout**（非 docking ImGui 1.90.9，不动 `build.yml`）；
旧功能迁到 Editor / Workspace；先 W0 原型验证再定排期。
Batch 0 工程基线（T0-01..T0-04）已完成；Batch 1 GitHub tracker 暂缓；W0 完成（T2-01..T2-05 DONE，用户 2027-01-02 GO；Ctrl+O 按 A 接受为已知限制，`T2-05.md`）；D-10 已批准全部 25 任务；**W1 代码完成（W1-01..W1-11 DONE；默认新工作台 + 临时隐藏 `--legacy-ui`；报告 `reports/W1-01..11.md`），W1-11 = `WAITING_USER`（等用户 GUI 粗验）**。未开始：W2、W3。Q2–Q8 已确认（2027-01-01 全 A；Crystal 暂不设）。工期基准：约 15–22 个开发日（W0 0.5–1 天硬上限 1.5 → W1 5–7 → W2 5–7 → W3 3–5），
**非承诺**，W0 通过后重估。迁移硬顺序：功能保全 → 基础布局 → 视口交互 → 视觉打磨 → 可选手势。

## §7 占位行为与精确文案（`dev-ui-vim` 分支历史 / 当前 main 适用项）

| 位置 | 说明 |
|---|---|
| 当前 main（v0.6.0 界面） | 无命令行/命令表/启动页：`:help` / `:panels` / `:settings` / `:set` / `:edit` / `:write` 等**不可达**（`command_table.cpp` 仅测试编译，保留 27 条纯逻辑定义） |
| 原 Vim 分支（`dev-ui-vim`） | 保留 `E: help panel is available from day 48`、`E: Panels & Views switcher is available from day 47`、`E: settings panel is available from day 48`、`E: :set is available from day 48`、`E: editor is available in stage G`、`E: write is available in stage G` 等占位文案 |
| 轨道选到 f 亚层 | `f shape not implemented yet`（不绘制；当前 main 同样适用） |
| 其他历史占位 | Molecules `New molecule`、启动页 Settings/Help 占位仅存在于 `dev-ui-vim` |

## §8 验证状态矩阵

| 范围 | 状态 | 已做到 | 未做 / 怎么补 |
|---|---|---|---|
| 数据层与纯逻辑（元素/晶体/化学引擎/命令/模式） | 已验证 | CTest 5/5、30 条 `--dump*` 回归、静态检查 | — |
| Linux 原生构建 | 已验证 | 回退后重新配置构建 0 warning、`--version` v0.6.0 | — |
| GUI 视觉与交互（v0.6.0 面板、拾取、测量、跃迁等） | `UNVERIFIED` | 仅代码与单测；历史 D22–D27 曾真机截图 | 本环境无显示服务器；由用户 `./build/molecule_viewer` 自查（README 操作节） |
| Windows MSVC 构建产物运行 | `UNVERIFIED` | CI 编译通过（历史） | 需要 Windows 实机 |
| Web / WASM | `FROZEN` / `UNVERIFIED` | D27 曾用无头 Chromium 实测基础交互 | 改动冻结未提交；完整版留阶段 I |
| macOS | `UNVERIFIED` | 仅路径适配代码 | 未构建/运行 |
| Blender UI W0–W3 | `PARTIAL`（W0 DONE；W1 代码完成，`WAITING_USER` 粗验） | W0 完成（报告 `T2-01..T2-05`）；W1-01..W1-11 完成（报告 `W1-01..11.md`；0 warning、ctest 9/9（workspace 344、editor_registry 369）、`--help` 逐字节不变、`main.cpp` 220 行；`--legacy-ui` 旧路径暂留） | 等用户按 `reports/W1-11.md` 做 W1 GUI 粗验；通过后进 W2-01；预览线 `0.8.0-alphaN`（Q7） |

## §9 维护规则

1. 完成一项工作后：更新本文件对应行 + 证据（文件/命令/测试名）；状态变化同步 §1 快照与 [HANDOVER_REPORT.md](HANDOVER_REPORT.md)。
2. 计划变化（Q2–Q8 有答案等）：先改 §2/§6 与 HANDOVER，再改 [ARCHITECTURE_REVIEW.md](ARCHITECTURE_REVIEW.md)；不改归档原文。
3. 数字以实际运行为准，不凭记忆写 checks 数、行数、tag、issue 编号。
4. 未验证就写 `UNVERIFIED` 并注明验证边界。
5. 任务/技术债/待决策写入 `docs/development/`（任务包与 `reports/<TASK-ID>.md`）并同步相关主文档；GitHub tracker 暂缓（见 HANDOVER §9）。

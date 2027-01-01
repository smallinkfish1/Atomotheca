---
doc: implementation-status
last_updated: 2027-01-01
baseline_commit: 17c7e53
version: 0.7.0-alpha3 (tag pending)
---

# IMPLEMENTATION_STATUS — 计划 vs 实际

> 本文件是「做到哪一步」的唯一来源。只记录状态、证据与差距；能力清单见
> [PROJECT_INVENTORY.md](PROJECT_INVENTORY.md)，架构与目标见 [ARCHITECTURE_REVIEW.md](ARCHITECTURE_REVIEW.md)，
> 下一步与待决策见 [HANDOVER_REPORT.md](HANDOVER_REPORT.md)。
>
> 状态词固定使用：`DONE`（已实现并验证）/ `PARTIAL`（部分可用）/ `PLANNED`（已计划未开始）/
> `NOT_STARTED`（未开始）/ `PENDING_DECISION`（待用户决定）/ `FROZEN`（冻结不碰）/
> `SUPERSEDED`（原计划被新方案取代）/ `UNVERIFIED`（已实现但当前环境未验证）/ `BLOCKED`（被阻塞）。

## §1 当前快照（2027-01-01）

| 项 | 值 |
|---|---|
| 分支 / HEAD | `main`，`17c7e53`（`update:LICENSE`；代码基线 `c86f5ac`，文档基线见 git log） |
| 版本字符串 | `Molecule Viewer v0.7.0-alpha3`（`CMakeLists.txt`: `project(VERSION 0.7.0)` + `MV_VERSION_SUFFIX "-alpha3"`） |
| Tag | 最新已打 `v0.7.0-alpha2`（`eca04c4`）；`v0.7.0-alpha3` **尚未打**（由用户打，`-alpha` 需手动勾 pre-release） |
| 测试 | CTest 5/5 通过：`element_data` 6457、`crystal_data` 48、`chemistry_data` 28170、`command` 675、`mode` 18 |
| 构建 | Linux Release clean 重建 0 warning；30 条 `--dump*` 回归通过（明细见 [BUILD_TEST_BASELINE.md](BUILD_TEST_BASELINE.md) §6） |
| 冻结未提交 | `src/app/input.cpp` 的既有本地改动；`web/`、`.github/workflows/web.yml` 未跟踪；均不提交、不修改 |
| 当前主线 | 阶段 E 的 Vim 式 Shell 做到 D45；**原 D46–D49 已被 Blender 式 UI 方案取代，待用户确认 Q2–Q8 并先做 W0**；不要再按旧 Vim 计划继续 D46 |

## §2 阶段总表

| ID | 阶段 / 范围 | 版本段 | 原计划日 | 收口 tag | 状态 |
|---|---|---|---|---|---|
| S-A | A 原子与离子补完（D22–D27） | `0.3.x` | D27 | `v0.3.2`（已打） | DONE |
| S-B | B 化学规则引擎与 118 元素数据（D28–D33） | `0.4.x` | D33 | `v0.4.0`（`9e6a25f` 已打） | DONE |
| S-C | C 周期表补全与元素详情 / 离子（D34–D38） | `0.5.x` | D38 | `v0.5.0`（`932c4bb` 已打） | DONE |
| S-D | D 能级图与轨道面板接入新引擎（D39–D42） | `0.6.x` | D42 | `v0.6.0`（`d49983b` 已打） | DONE |
| S-E | E UI 重做（原 Vim 式 Shell D43–D49，目标 `1.0.0`） | `0.7.0-alphaN` → `1.0.0` | D43–D49 | 未收口 | **进行中**：D43–D45 `DONE`；D46–D49 `SUPERSEDED`（被 Blender 方案取代，等用户确认后重排） |
| S-E-B | Blender 式工作台方案（替代 D46 之后） | 待定（`0.7.0-alphaN` 或 `0.8.0-alphaN`，Q7） | 待重排 W0 → W1–W3 | — | `PENDING_DECISION`：仅完成设计草案与评审修订，未开工 |
| S-F | F 原子浏览增强（3D 电子运动、能层间距/聚焦、2D 课本示意图、`--dump-schematic`，原 D50–D56） | `1.1.0` | D50–D56 | — | PLANNED（未开始，设计见归档 `generalplan.md` §F1–F6） |
| S-P | P GT 周期表专项（原 D57–D61） | `1.2.0` | D57–D61 | — | PLANNED（计划见归档 `atomotheca-ui-plans/gt-periodic-table/`） |
| S-G | G Vim 式分子编辑器（原 D62–D68） | `1.3.0` | D62–D68 | — | PLANNED（计划见归档 `vim-ui/plan-vim-ui.md` 等） |
| S-H | H 晶体 / 晶胞与离子化合物创建（原 D69–D74） | `1.4.0` | D69–D74 | — | PLANNED |
| S-I | I Web / WebAssembly 网页版（独立线） | `web-v1.5.0` | D75+ | — | PLANNED / 部分代码 `FROZEN`（D27 已打通并实测，完整版未做） |
| S-Z | 最终收口 `2.0.0` | `2.0.0` | 待定 | — | PLANNED |

版本规则（详见归档 `generalplan.md` §10）：阶段 A–D 为 `0.3`–`0.6`；阶段 E 收口（UI 完成）即 **`1.0.0`**；
之后 F `1.1` / P `1.2` / G `1.3` / H `1.4`；第三位 = 阶段内第几次发布、只增不复用；Web 线 `web-v1.5.0`。
Blender 方案若确认，阶段 E 的收口日与版本线需重排（待 Q7）。

Tag 现状（`git tag --sort=-v:refname`）：`v0.7.0-alpha2`（`eca04c4`）、`v0.7.0-alpha1`（`f5851d8`）、`v0.6.0`（`d49983b`）、
`v0.5.0`（`932c4bb`）、`v0.4.0`（`9e6a25f`）、`v0.3.2`、`v0.3.1`、`v0.3.0`、`v0.2.2`、`v0.2.1`、`v0.2.0`、`v0.1.0`。
`v0.7.0-alpha3` 待用户打；Release 正文由 CI 按去掉后缀的 `0.7.0` 匹配 `devlog` 分支 `releasenotes/`，将包含 D43 + D44 + D45 三篇。

## §3 能力核对表（按 PROJECT_INVENTORY §4 的 `F-xx`）

| ID | 状态 | 证据 | 差距 / 备注 |
|---|---|---|---|
| F-01 | DONE | `src/molfile.h`；README 格式说明；`ctest` 数据层间接覆盖 | 无键表时键为共价半径启发式推断，界面未标注（债务 D-05） |
| F-02 | DONE | Space / `:model`；`shell_actions.cpp` | GUI 效果 `UNVERIFIED`（无显示服务器，下同） |
| F-03 | DONE | `app/input.cpp`、`app/camera.h`；`test_mode` 覆盖命令输入时不旋转 | 相机无 pan；`ctrl` 等未变 |
| F-04 | DONE | `picking.h`、`:labels` | 标签绘制在旧 `control_panel.cpp`，D47 未做 |
| F-05 | DONE | README 测量节；`app/scene.cpp` | — |
| F-06 | DONE | `ui/atom_view_2d.{h,cpp}`、`V` / `:view` | 2D 为旧玻尔示意（阶段 F 才改课本式），需标 schematic（D-06） |
| F-07 | DONE | 118 格布局 `periodic_table_layout.h`；`--dump-table` 回归；详情面板 | GUI 未验证；详情氧化态按钮不保证都有半径 |
| F-08 | DONE | `chemistry/`；`chemistry_data` 28170 checks；`--dump` / `--dump-shells` / `--dump-cache-stats` | 仅 `charge=0` 缓存；`|charge|>8` invalid |
| F-09 | DONE | `ui/energy_diagram.{h,cpp}`；`--dump-levels` 回归 | 仅能级图视觉未验证 |
| F-10 | DONE | 9 种形状 `orbital/shape.cpp`；`--dump-orbital` 回归 | f 形状未实现（D-09）；相位未染色（D-11） |
| F-11 | DONE | `orbital/cloud.cpp`；`--dump-cloud` 回归 | 仅氢样径向函数（Z=1）；点云不排序（D-12） |
| F-12 | DONE | `scene/atom_scene.cpp`、`--dump-atom3d` 回归 | 电子静止；与晶体互斥已实现 |
| F-13 | DONE | `data/crystal*.cpp`、`--dump-crystal` 回归；D25 真机截图历史 | 仅 NaCl 一个晶体 |
| F-14 | DONE | `chemistry/transition.*`、`app/excitation.*`；`--dump-transition` 回归 | `excitation.cpp` 无单测（D-14）；波长示意值 |
| F-15 | DONE（GUI 未验证） | `ui/startup.{h,cpp}`；D43–D45 devlog 原理 §10 | 菜单 Settings/Help 为 day 48 占位 |
| F-16 | DONE（GUI 未验证） | `app/mode.{h,cpp}`、`ui/shell.{h,cpp}`、`tests/test_mode.cpp` 18 checks | `shell.cpp` 超行数预算（D-01）；旧面板接回部分 |
| F-17 | DONE（部分占位） | `command/tests` 675 checks；`ui/command_line.*`、`shell_actions.*` | 6 条占位命令（§7）；无参数补全；无左右光标；仅 ASCII 32..126 |
| F-18 | DONE（GUI 未验证） | `ui/molecules_panel.{h,cpp}` | `New molecule` 占位 |
| F-19 | DONE | `src/app/cli.cpp`；30 条回归基线 | — |

## §4 D43–D45 完成明细（阶段 E 第 1–3 天）

| 日 | 内容 | 新增 / 改动（行数） | 验证与限制 |
|---|---|---|---|
| D43 | 统一主题与 Shell 骨架（底部 32 px 状态栏 + 30 px 命令行，背景 `#0D1118`） | `ui/theme.{h,cpp}` 74/103；`ui/shell.{h,cpp}` 22/208；`main.cpp` 246→230 | 0 warning、ctest 3/3、30 条回归；旧面板 D47 才接回 |
| D44 | 启动页 + Molecules 面板 + Startup 模式 + 最小 Command 态 | `ui/startup.{h,cpp}` 32/290；`ui/molecules_panel.{h,cpp}` 24/131；`shell.cpp` 319；`main.cpp` 239 | `v0.7.0-alpha2` 预览（`eca04c4`） |
| D45 | 模式状态机、命令解析与 27 条命令表、Command 输入框、动作落地、旧面板接回 | `app/mode.*` 60/49；`app/command.*` 122/352；`app/command_table.cpp` 445；`ui/command_line.*` 51/326；`ui/shell_actions.*` 39/417；`shell.*` 24/508；`app_state.h` 269；`tests/test_mode.cpp` 104、`test_command.cpp` 451 | 0 warning、ctest 5/5、30/30 回归、`--version` `v0.7.0-alpha3`；GUI 未验证；行数超预算 |

行为变化（D43–D45）：Normal 下 **Esc 不再退出程序**（改为逐层关闭 / 清选择 / 打开切换器占位，退出用 `:q` / `:qa`）；
启动页 Settings / Help 文案改为 `E: ... is available from day 48`；旧面板经 `panelOrder` 栈临时管理（D47 未做，Blender 方案会替换）。

## §5 旧阶段 E 剩余计划（均 `SUPERSEDED`，仅备查）

| 原日 | 原计划内容 | 状态 | 与 Blender 方案的关系 |
|---|---|---|---|
| D46 | 参数补全、Output 浮层、`:dump*` | SUPERSEDED | 参数补全与 `:dump*` 保留思路；Output 浮层改为 Output 编辑器；细节待重排 |
| D47 | 面板注册表、Esc 选择器、现有面板套壳 | SUPERSEDED | 面板套壳/选择器不再做；改为编辑器注册表 + AreaLayout host；命令动作从「开关面板」改为聚焦/切工作区 |
| D48 | Vim 键位 `hjkl`、Help、`:set`、响应式 | SUPERSEDED | `hjkl` 退场（Q5 确认旧非冲突快捷键尽量保留）；Help / Preferences 与响应式并入 W2/W3 |
| D49 | 阶段 E 收口（`v1.0.0`） | SUPERSEDED | Blender 工作台完成后收口，仍目标 `1.0.0`；日期与预览线待 Q7 |

## §6 Blender 式 UI 方案状态（压缩版，当前待确认方向）

来源：归档 `devlog/archive/atomotheca-ui-plans/blender-ui/plan-blender-ui.md`（2026-12-31 初版，2027-01-01 按 6 条评审修订）；
对应提交 `1b2bae2`（初版）、`f604e79`（修订）。**该方案尚未正式重排进计划，原 Vim 计划不再继续。**

已确认（2027-01-01 用户评审）：
- 布局采用 **方案 A：自研 `app/layout.*` AreaLayout 树，保持非 docking ImGui 1.90.9**，不动 `build.yml` 与 `external/imgui`。
- 保留 D43–D45 的命令表 / 解析 / 补全 / 动作层（作为 F3 搜索与默认隐藏 `:` 命令条的后端）；旧功能迁到 Editor / Workspace。
- 先出方案不立即改代码；先做 **W0 原型验证**再决定排期。

未开始（`NOT_STARTED`）：W0 原型、W1 工作台骨架 + 旧功能保底接入、W2 功能完全迁移 + 视口交互、W3 视觉打磨。
待决策（`PENDING_DECISION`）：Q2–Q8（见 [HANDOVER_REPORT.md](HANDOVER_REPORT.md) §3）。
工期口径：基准约 15–22 个开发日（W0 0.5–1 天硬上限 1.5 → W1 5–7 → W2 5–7 → W3 3–5），**不是承诺**，W0 通过后重估。
范围与硬顺序：功能迁移优先于视觉打磨（功能保全 → 基础布局 → 视口交互 → 视觉打磨 → 可选手势），详见
[ARCHITECTURE_REVIEW.md](ARCHITECTURE_REVIEW.md) §5。

## §7 占位行为与精确文案

| 位置 | 精确输出 |
|---|---|
| `:help` / `:panel help` / 启动页 Help | `E: help panel is available from day 48` |
| `:settings` / `:panel settings` / 启动页 Settings | `E: settings panel is available from day 48` |
| `:panels` / `:panel` 未知值 | `E: Panels & Views switcher is available from day 47` / `E: unknown panel: <x> (try control, periodic, levels, orbital, cloud, molecules)` |
| `:set` | `E: :set is available from day 48` |
| `:edit` / `:write` | `E: editor is available in stage G` / `E: write is available in stage G` |
| 轨道选到 f 亚层 | `f shape not implemented yet`（不绘制） |
| `:panel editor` | `E: editor is available in stage G` |
| Molecules 面板 `New molecule` | 占位，未接线 |
| Web 构建 `:open`（无参） | `E: file dialog is not available in the Web build` |
| 其他命令错误 | `E: unknown command: <x>`、`E: ambiguous command: <x> (a, b)`、`E: argument required: <usage>`、`E: too many arguments (expected N)`、`E: unknown element: <arg> (try :table)`、`E: unknown crystal: <arg> (try nacl)`、`E: unknown orbital: <arg> ...`、`E: invalid charge: <arg>` 等 |

## §8 验证状态矩阵

| 范围 | 状态 | 已做到 | 未做 / 怎么补 |
|---|---|---|---|
| 数据层与纯逻辑（元素/晶体/化学引擎/命令/模式/布局数学） | 已验证 | CTest 5/5、30 条 `--dump*` 回归、静态检查 | — |
| Linux 原生构建 | 已验证 | clean 重建 0 warning | — |
| GUI 视觉与鼠标/键盘交互（所有面板、Shell、拾取、测量、跃迁、晶体） | `UNVERIFIED` | 仅代码与单测；历史 D22–D27 曾真机截图 | 本环境无显示服务器；由用户按 devlog 分支 `principles/day45-模式状态机与命令表.md` §10 与 README 自查 |
| Windows MSVC 构建产物运行 | `UNVERIFIED` | CI 编译通过（历史） | 需要一台 Windows 实机 |
| Web / WASM | `FROZEN` / `UNVERIFIED` | D27 曾用无头 Chromium 实测基础交互 | 改动冻结未提交；完整版留阶段 I；工具链见归档 `backlog.md` |
| macOS | `UNVERIFIED` | 代码含路径适配 | 未在 macOS 构建或运行 |
| 性能 | 部分验证 | `--dump-cache-stats` 查找耗时、点云 2 万点统计 | 无系统帧率/大分子基准 |

## §9 维护规则

1. 完成一项工作后：更新 §3 对应行 + §4（若为按天推进）+ 证据（文件/命令/测试名）；状态变化同步 §1 快照。
2. 计划变化（如 Q2–Q8 有答案）：先改 §2/§6 与 [HANDOVER_REPORT.md](HANDOVER_REPORT.md)，再改 [ARCHITECTURE_REVIEW.md](ARCHITECTURE_REVIEW.md)；不改归档原文。
3. 数字以实际运行为准：不要凭记忆写 checks 数、行数、tag；给出取值命令。
4. 未验证就写 `UNVERIFIED` 并写明验证边界，不写「应该没问题」。

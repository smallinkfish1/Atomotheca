---
doc: project-inventory
last_updated: 2027-01-01
baseline_commit: f7e3e70
version: 0.6.0
---

# PROJECT_INVENTORY — 仓库里有什么

> 本文件只回答「存在什么」：代码、数据、功能、命令、测试、文档的位置与入口。
> 「做到哪一步」看 [IMPLEMENTATION_STATUS.md](IMPLEMENTATION_STATUS.md)；「架构好坏与目标」看
> [ARCHITECTURE_REVIEW.md](ARCHITECTURE_REVIEW.md)；「怎么编怎么测」看 [BUILD_TEST_BASELINE.md](BUILD_TEST_BASELINE.md)。
> 所有路径相对仓库根目录；行数为 2027-01-01 回退后实测（`wc -l`）。当前 `main` 代码基线 = v0.6.0 + 保留命令纯逻辑（仅测试编译）。

## §1 项目定位

Atomotheca（原子典）是一个学习导向的桌面化学可视化工具（C++17 + OpenGL 3.3 + Dear ImGui），
不是工业级产品：不做量子化学计算、不做分子动力学、不追求百万原子渲染。
现有能力（v0.6.0 基线）：分子文件查看（`.mol` V2000 / `.pdb`）、球棍与空间填充模型、键长键角测量、
118 元素周期表与电子排布引擎、能级图、s/p/d 轨道形状、氢样电子云、2D 玻尔视图、
3D 原子核与电子壳层、NaCl 离子晶体、电子跃迁示意。阶段 E 的 UI 重做（原 Vim Shell 已回退到分支，
现走 Blender 式工作台方案）尚未开始。
面向使用者的说明在 [README.md](README.md)；数据来源与取舍在 [docs/data-sources.md](docs/data-sources.md)。

明确非目标（沿用长期约定）：不替换技术栈（见 [AGENTS.md](AGENTS.md) 技术栈表）、
不在 C++ 中硬编码大段化学数据、不做通用 GUI 框架、不引入需要常驻网络或包管理器的运行时依赖。

## §2 源码目录地图

`src/` 约 13 000 行（含注释）。依赖方向：`main → {render, ui} → app → orbital`；`chemistry/`、`data/` 为纯数据/规则层。

| 目录 / 文件 | 行数 | 职责 | 关键文件 |
|---|---|---|---|
| `src/main.cpp` | 246 | 入口、窗口创建、每帧调 `render::drawScene()` 与旧面板绘制 | — |
| `src/app/` | 3 665 | 会话状态、CLI、输入、相机、场景辅助、跃迁状态机；另含**仅测试编译**的保留命令纯逻辑 | `app_state.h`(243)、`cli.{h,cpp}`(约 1103 cpp)、`input.cpp`(323)、`window.{h,cpp}`(158 cpp)、`camera.h`、`scene.{h,cpp}`、`excitation.{h,cpp}`、`atom_state.h`、`ionic_state.h`、`view_mode.h`；保留命令纯逻辑：`command.{h,cpp}`(122/352)、`command_table.cpp`(445)、`mode.{h,cpp}`(60/49)（不在主程序编译） |
| `src/chemistry/` | 1 991 | 元素数据库（schema v2）、Aufbau 顺序、电子排布引擎（含离子与缓存）、跃迁表；不碰 GL / ImGui / GLM | `element_database.{h,cpp}`(713 cpp)、`electron_config.{h,cpp}`(384 cpp)、`aufbau_order.{h,cpp}`(148 cpp)、`transition.{h,cpp}`(356 cpp)、`orbital_state.h` |
| `src/data/` | 902 | 晶体加载与数据、核子布局 | `crystal_loader.{h,cpp}`、`crystal.{h,cpp}`、`nucleus_layout.{h,cpp}` |
| `src/scene/` | 741 | 3D 场景数据构建（原子核/壳层、晶体离子、离子物种），不含 GL 调用 | `atom_scene.{h,cpp}`、`ionic_scene.{h,cpp}`、`ion_species.{h,cpp}`、`sphere_instance.h` |
| `src/orbital/` | 1 703 | 轨道球谐网格与电子云采样（纯计算，不碰 GL） | `shape.{h,cpp}`(719 cpp)、`cloud.{h,cpp}`(777 cpp) |
| `src/render/` | 1 326 | OpenGL 渲染、状态机、着色器 | `renderer.{h,cpp}`(1222 cpp) |
| `src/ui/` | 2 970 | 旧式 ImGui 面板（独立窗口、默认可见性各异） | `control_panel.{h,cpp}`(549 cpp)、`periodic_table.{h,cpp}`(548 cpp)、`energy_diagram.{h,cpp}`(718 cpp)、`orbital_panel.{h,cpp}`(284 cpp)、`cloud_panel.{h,cpp}`(88 cpp)、`atom_view_2d.{h,cpp}`(346 cpp)、`periodic_table_layout.h`(148) |
| `src/*.h`（根） | 1 441 | 跨层共享头 | `shader.h`(178，可直接 include glad)、`molfile.h`(473)、`molecule.h`(100)、`picking.h`(133)、`path_utils.h`(105)、`file_dialog.h`(267)、`sphere.h`(105)、`cylinder.h`(80) |
| `src/shaders/` | 16 文件 | GLSL 3.3 着色器（atom / cloud / cube / cylinder / orbital / rect / sphere / triangle 各 vert+frag） | — |

> 已从 main 移出、仅保留在 `dev-ui-vim` 分支的 Vim UI 文件：`ui/command_line.*`、`ui/molecules_panel.*`、`ui/shell.*`、
> `ui/shell_actions.*`、`ui/startup.*`、`ui/theme.*`。行数超预算的已知债务见 [ARCHITECTURE_REVIEW.md](ARCHITECTURE_REVIEW.md) §4。

## §3 数据与资源

| 路径 | 内容 | 约定 |
|---|---|---|
| `assets/{benzene,ethanol,methane,methanol,water}.{mol,pdb}` | 5 个示例分子，各含 `.mol` 与 `.pdb` 两种格式 | 默认启动加载 `assets/methane.mol`（`src/app/cli.h`） |
| `assets/data/elements.json` | schema v2，118 个元素（H–Og）+ 20 条基态排布例外 | **由 `.dev/build_elements.py` 生成，不手改**；字段定义与校验见 `src/chemistry/element_database.cpp`；缺值写 `null`，不用 0 代替 |
| `assets/data/transitions.json` | 7 条跃迁参考波长（示意值） | 类氢走 Rydberg 公式，其余查此表；`chemistry/transition.cpp` 读取 |
| `assets/data/crystals/index.json` | 晶体索引 | 供晶体选择与加载枚举 |
| `assets/data/crystals/nacl.json` | NaCl 岩盐晶体（a=564 pm，Na⁺ 102 pm，Cl⁻ 181 pm，CN=6） | `data/crystal_loader.cpp` 读取并校验 |
| `assets/fonts/` | 当前无自定义字体；ImGui 默认字体仅 ASCII（U6） | Blender UI 的 TTF 待 Q4 |

- 资源查找顺序：当前工作目录 → exe 目录 → exe 上级目录（`path_utils.h`）；`assets/` 与 `src/shaders/` 按此回退。
- **JSON 解析许可清单（仅 3 个文件）**：`src/chemistry/element_database.cpp`（elements.json）、
  `src/chemistry/transition.cpp`（transitions.json）、`src/data/crystal_loader.cpp`（晶体）；其他 `src/` 文件禁止 include `nlohmann/json.hpp`。
- `.dev/`：`build_elements.py`（元素数据生成）、`make_assets.py`、`build_web.sh`；不参与运行时。
- 工作树冻结未提交：`web/shell.html`、`.github/workflows/web.yml` 及 `src/app/input.cpp` 的既有本地改动（见 [BUILD_TEST_BASELINE.md](BUILD_TEST_BASELINE.md) §7）。

## §4 功能清单

「状态」列的权威定义在 [IMPLEMENTATION_STATUS.md](IMPLEMENTATION_STATUS.md) §3；此处只给 ID 与入口。
键位来自 `./build/molecule_viewer --help`（v0.6.0）；`F-15`/`F-16`/`F-18` 已不在 main（仅 `dev-ui-vim` 分支），保留 ID 以便对照历史文档。

| ID | 功能 | 用户入口 | 主要代码路径 |
|---|---|---|---|
| F-01 | 分子文件加载（`.mol` V2000 / `.pdb`，无键表时按共价半径推断键） | 命令行参数、拖拽、控制面板 Open、Ctrl+O | `src/molfile.h`、`src/molecule.h`、`src/app/input.cpp` |
| F-02 | 球棍 / 空间填充模型切换 | Space、控制面板 | `src/render/renderer.cpp`、`src/ui/control_panel.cpp` |
| F-03 | 轨道相机（拖拽旋转、滚轮缩放、自动旋转） | 鼠标、控制面板 | `src/app/input.cpp`、`src/app/camera.h` |
| F-04 | 原子选中高亮、标签显示/选中标签、点击空白取消选中 | 左键点击、Shift+点击、面板复选框 | `src/picking.h`、`src/ui/control_panel.cpp` |
| F-05 | 键长 / 键角测量 | 点击两个原子（Shift 加选） | `src/app/scene.cpp`、`src/ui/control_panel.cpp` |
| F-06 | 3D / 2D 视图切换（2D 玻尔同心圆 + 电子点视图） | V、控制面板 | `src/ui/atom_view_2d.{h,cpp}`、`src/app/atom_state.h` |
| F-07 | 118 元素周期表（主表 18×7 + 镧系/锕系两行，默认显示）与元素详情（静态属性、氧化态按钮、离子半径） | P / 面板、Tab 面板 | `src/ui/periodic_table.{h,cpp}`、`src/ui/periodic_table_layout.h`、`src/chemistry/*` |
| F-08 | 电子排布引擎（schema v2 数据、118 元素、20 例外、离子 `charge`、`|charge|≤8`、119 格中性缓存） | `+`/`-` 电荷、CLI `--dump` | `src/chemistry/{element_database,aufbau_order,electron_config}.{h,cpp}` |
| F-09 | 能级图（能量顺序、逐轨道箭头、f 区 7 框、滚动并定位 HOMO，默认隐藏） | L、面板 | `src/ui/energy_diagram.{h,cpp}` |
| F-10 | 3D 轨道形状（s / px / py / pz / dxy / dyz / dxz / dx2-y2 / dz2） | O、控制面板 | `src/orbital/shape.{h,cpp}`、`src/ui/orbital_panel.{h,cpp}`、`src/render/renderer.cpp` |
| F-11 | 电子云点云（氢样径向函数 R_nl、相位两色、点云阶段） | C、控制面板 | `src/orbital/cloud.{h,cpp}`、`src/ui/cloud_panel.{h,cpp}`、`src/render/renderer.cpp` |
| F-12 | 3D 原子模型（原子核 + 电子壳层，实例化球、两趟透明） | A、N（核子）、E（壳层），与晶体互斥 | `src/data/nucleus_layout.{h,cpp}`、`src/scene/atom_scene.{h,cpp}`、`src/render/renderer.cpp` |
| F-13 | 离子晶体（NaCl 岩盐，repeat 1..3，与原子模型互斥） | I、控制面板 | `src/data/crystal*.{h,cpp}`、`src/scene/ionic_scene.{h,cpp}`、`assets/data/crystals/nacl.json` |
| F-14 | 电子跃迁示意（HOMO → 空亚层；能级图吸收/发射箭头、2D 跳层、3D 壳层闪光） | 能级图点击目标框、`+`/`-` 调电荷 | `src/chemistry/transition.{h,cpp}`、`src/app/excitation.{h,cpp}`、`src/ui/energy_diagram.cpp` |
| F-15 | 原启动页（Startup 模式、5 项菜单） | **仅 `dev-ui-vim`**；不在 main | `dev-ui-vim: src/ui/startup.{h,cpp}` |
| F-16 | 原 Vim 式 Shell（状态栏/命令行/模式/Esc 优先级） | **仅 `dev-ui-vim`**；不在 main | `dev-ui-vim: src/app/mode.*`、`src/ui/shell.*` |
| F-17 | 命令纯逻辑（27 条命令定义、解析/补全/帮助文本、模式状态机） | **仅测试编译**；主程序无命令输入框/动作层 | `src/app/command.{h,cpp}`、`command_table.cpp`、`mode.{h,cpp}`、`tests/test_command.cpp`、`tests/test_mode.cpp` |
| F-18 | 原 Molecules 示例面板 | **仅 `dev-ui-vim`**；不在 main | `dev-ui-vim: src/ui/molecules_panel.{h,cpp}` |
| F-19 | CLI 自检命令（`--dump*` 共 10 类，见 §5.2） | 见 §5.2 与 `--help` | `src/app/cli.{h,cpp}` |

## §5 命令行与命令表

### §5.1 保留的 `:` 命令纯逻辑（27 条，`src/app/command_table.cpp`，仅测试编译，未接入 main UI）

| 命令 | 缩写 | 参数 | 说明（纯逻辑层定义，当前 main 无法从界面调用） |
|---|---|---|---|
| `open` / `reload` / `startup` / `q` / `qa` | `o` / — / `home` / — / `qall` | `<file>` / — / — / — / — | 文件与退出类命令定义 |
| `version` / `help` | `ver` / `h` | — / `[topic]` | `help` 原文为 day 48 占位提示 |
| `panel` / `panels` / `close` / `only` | `p` / — / `clo` / — | `<name>` / — / — / — | 面板类定义；`panel` 合法值 `control/periodic/levels/orbital/cloud/molecules` |
| `view` / `model` / `labels` / `rotate` | — | `<3d\|2d>` / `<ball\|space>` / `<all\|selected\|off>` / `[on\|off]` | 视图与显示选项 |
| `charge` / `element` / `table` / `levels` | `ch` / `el` / `t` / `lv` | `<+n\|-n\|0>` / `<sym\|Z>` / — / `[sym]` | 元素与能级类 |
| `orbital` / `cloud` / `crystal` / `molecules` | `orb` / `cl` / `cr` / `mol` | `<shape>` / `[n orbital]` / `[name]` / — | 3D 对象类；9 种形状与 `3dz2` 等轨道语法 |
| `settings` / `set` | — | — / `[key=value]` | 原文为 day 48 占位 |
| `edit` / `write` | `e` / `w` | `[file]` / `[file]` | 原文为阶段 G 占位 |

- 保留的测试：`tests/test_command.cpp`（675 checks：解析、显式缩写/唯一前缀、歧义与错误消息、27 条命令参数校验与动作、补全、helpText）；
  `tests/test_mode.cpp`（18 checks：`Mode` 枚举、`decideEsc` 7 级优先级、`modeName`）。
- 原 UI 侧输入框/动作层/主题在 `dev-ui-vim` 分支；Blender UI 的 F3/命令条是否复用这些纯逻辑见 HANDOVER Q3 与 W1/W2。

### §5.2 CLI（`src/app/cli.cpp`，`--help` 为准）

`molecule_viewer [molecule file] [--dump <symbol>] [--dump-table] [--dump-levels <symbol>] [--dump-shells <symbol> [charge]] [--dump-atom3d <symbol> [charge]] [--dump-crystal <name> [repeat]] [--dump-transition <symbol> [charge] [from to]] [--dump-orbital [shape]] [--dump-cloud [n+shape]] [--dump-cache-stats]`
以及 `-h/--help`、`-v/--version`；不带文件默认加载 `assets/methane.mol`。
30 条回归基线命令与期望断言见 [BUILD_TEST_BASELINE.md](BUILD_TEST_BASELINE.md) §4。

## §6 测试与工具

| 路径 | 内容 |
|---|---|
| `tests/check.h` | 轻量断言宏（`CHECK` / `CHECK_EQ` 等），测试程序自行统计 checks |
| `tests/test_element.cpp` | 元素数据（`element_data` 组，6457 checks） |
| `tests/test_crystal.cpp` | 晶体数据（`crystal_data` 组，48 checks） |
| `tests/test_chemistry.cpp` | 化学引擎（`chemistry_data` 组，28170 checks） |
| `tests/test_command.cpp` | 保留命令纯逻辑：解析 / 补全 / 27 条表 / 帮助（`command` 组，675 checks；不进入主程序） |
| `tests/test_mode.cpp` | 保留模式状态机（`mode` 组，18 checks；不进入主程序） |
| `tests/CMakeLists.txt` | 5 个测试目标、`mv_data` 库、CTest 注册 |
| `.github/workflows/build.yml` | push main 编译验证；`v*` tag 发 Linux + Windows MSVC Release（归用户维护，不擅改） |
| `.github/workflows/web.yml` | Web 独立 workflow（冻结，当前未提交） |
| `external/` | `glad/`、`json/`（nlohmann 3.11.3 单头）、`glm/` 随仓库；`imgui/`（v1.90.9）需自行 clone 且被 gitignore；`glfw/` 仅交叉编译时需要 |
| `cmake/toolchain-mingw64.cmake` | 本地 MinGW 交叉编译工具链 |

## §7 文档地图

**权威开发文档（根目录，2027-01-01 起）**

| 文件 | 回答的问题 | 更新时机 |
|---|---|---|
| [AGENTS.md](AGENTS.md) | 干活必须遵守的命令、约束、流程 | 流程 / 技术栈 / 硬约束变化时 |
| [PROJECT_INVENTORY.md](PROJECT_INVENTORY.md) | 仓库里有什么（本文件） | 新增/删除模块、数据、命令、测试、文档时 |
| [IMPLEMENTATION_STATUS.md](IMPLEMENTATION_STATUS.md) | 计划 vs 实际、阶段与版本状态 | 每完成一项工作 / 计划变更时 |
| [ARCHITECTURE_REVIEW.md](ARCHITECTURE_REVIEW.md) | 架构边界、契约、债务、风险、目标架构 | 架构决定 / 债务 / 目标变化时 |
| [BUILD_TEST_BASELINE.md](BUILD_TEST_BASELINE.md) | 构建、测试、回归基线、验证边界 | 构建/测试/基线或验证结果变化时 |
| [HANDOVER_REPORT.md](HANDOVER_REPORT.md) | 当前位置、待决策、下一步、雷区、GitHub tracker | 每次交接 / 阶段结束 / 待决变化时 |
| [README.md](README.md) | 面向使用者的功能、操作、编译说明 | 功能/操作/CLI 变化时 |
| [docs/data-sources.md](docs/data-sources.md) | 元素数据来源与不确定性 | 数据来源变化时 |
| [docs/development/](docs/development/EXECUTION_PLAN.md) | 执行计划、14 个任务包、依赖图、待决策、任务报告（`reports/`） | 任务/计划/报告更新时 |

**分支与历史资料**
- `main` = v0.6.0 基线 + 命令纯逻辑（仅测试）；`dev-ui-vim` = 回退前 Vim Shell（`07ea1b5`）；`dev-ui-blender` = Blender UI 开发分支（与 main 同基线）；`devlog` = 逐日原理 / 截图 / 发布说明（CI 的 Release 正文来源）。
- `devlog/archive/`：旧 `generalplan.md` / `dailyplan.md` / `milestone.md` / `backlog.md` 与 `atomotheca-ui-plans/`（含 Blender UI 方案原文、Vim / GT 计划与视觉稿），只读参考。
- GitHub 任务跟踪：**暂缓**（2027-01-01 用户决定；已建 8 个自定义 labels 与 milestone #1，Issues 0 条；原因与恢复步骤见 HANDOVER §9）。

## §8 明确不存在 / 占位

| 项 | 现状 |
|---|---|
| Vim 式 Shell / 启动页 / 命令行界面 | **不在 main**；完整代码在 `dev-ui-vim` 分支；main 只保留命令纯逻辑与模式状态机（仅测试编译） |
| 可拆分编辑器 / Blender 式工作台 / 多 3D 视口 | 未实现；方案见 [ARCHITECTURE_REVIEW.md](ARCHITECTURE_REVIEW.md) §5，先 W0 原型 |
| f 轨道形状（l=3，7 种） | 未实现；亚层列表可选到 f，提示 `f shape not implemented yet` 且不绘制；CLI 无对应形状 |
| 分子编辑器（阶段 G） | 未实现；仅命令纯逻辑中有 `:edit` / `:write` 占位定义 |
| 晶体创建 / 晶胞编辑（阶段 H） | 未实现；只有内置 NaCl 与 repeat |
| GT 周期表（阶段 P） | 未实现；周期表仅 Textbook 配色 |
| 阶段 F 原子浏览增强（电子运动、能层缩放、2D 课本式示意图） | 未实现；3D 电子静止、2D 为旧同心圆 + 电子点 |
| Web 完整版（阶段 I） | 冻结；`web/`、`web.yml` 未提交，不支持文件对话框/触控/小屏 |
| 中文字体 / 中文 UI | ImGui 默认字体仅 ASCII；UI 与 CLI 文案英文 ASCII，`name_cn` 只留在数据中 |

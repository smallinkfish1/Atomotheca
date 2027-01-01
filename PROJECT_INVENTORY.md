---
doc: project-inventory
last_updated: 2027-01-01
baseline_commit: 17c7e53
version: 0.7.0-alpha3 (tag pending)
---

# PROJECT_INVENTORY — 仓库里有什么

> 本文件只回答「存在什么」：代码、数据、功能、命令、测试、文档的位置与入口。
> 「做到哪一步」看 [IMPLEMENTATION_STATUS.md](IMPLEMENTATION_STATUS.md)；「架构好坏与目标」看
> [ARCHITECTURE_REVIEW.md](ARCHITECTURE_REVIEW.md)；「怎么编怎么测」看 [BUILD_TEST_BASELINE.md](BUILD_TEST_BASELINE.md)。
> 所有路径相对仓库根目录；行数为 2027-01-01 实测（`wc -l`）。

## §1 项目定位

Atomotheca（原子典）是一个学习导向的桌面化学可视化工具（C++17 + OpenGL 3.3 + Dear ImGui），
不是工业级产品：不做量子化学计算、不做分子动力学、不追求百万原子渲染。
现有能力覆盖：分子文件查看（`.mol` V2000 / `.pdb`）、球棍与空间填充模型、键长键角测量、
118 元素周期表与电子排布引擎、能级图、s/p/d 轨道形状、氢样电子云、2D 玻尔视图、
3D 原子核与电子壳层、NaCl 离子晶体、电子跃迁示意、以及阶段 E 的 Vim 式 Shell（命令行 + 模式状态机）。
面向使用者的说明在 [README.md](README.md)；数据来源与取舍在 [docs/data-sources.md](docs/data-sources.md)。

明确非目标（沿用长期约定）：不替换技术栈（见 [AGENTS.md](AGENTS.md) 技术栈表）、
不在 C++ 中硬编码大段化学数据、不做通用 GUI 框架、不引入需要常驻网络或包管理器的运行时依赖。

## §2 源码目录地图

`src/` 约 15 600 行（含注释）。依赖方向：`main → {render, ui} → app → orbital`；`chemistry/`、`data/` 为纯数据/规则层。

| 目录 / 文件 | 行数 | 职责 | 关键文件 |
|---|---|---|---|
| `src/main.cpp` | 239 | 入口、窗口创建、每帧调 `render::drawScene()` 与 `ui::drawShell()` | — |
| `src/app/` | 3 692 | 会话状态、CLI、输入、相机、Shell 动作、命令与模式纯逻辑 | `app_state.h`(269)、`cli.{h,cpp}`(1103 cpp)、`input.cpp`(323)、`window.{h,cpp}`(158 cpp)、`command.{h,cpp}`(122/352)、`command_table.cpp`(445)、`mode.{h,cpp}`(60/49)、`camera.h`、`scene.{h,cpp}`、`excitation.{h,cpp}`、`atom_state.h`、`ionic_state.h`、`view_mode.h` |
| `src/chemistry/` | 1 991 | 元素数据库（schema v2）、Aufbau 顺序、电子排布引擎（含离子与缓存）、跃迁表；不碰 GL / ImGui / GLM | `element_database.{h,cpp}`(713 cpp)、`electron_config.{h,cpp}`(384 cpp)、`aufbau_order.{h,cpp}`(148 cpp)、`transition.{h,cpp}`(356 cpp)、`orbital_state.h` |
| `src/data/` | 902 | 晶体加载与数据、核子布局 | `crystal_loader.{h,cpp}`、`crystal.{h,cpp}`、`nucleus_layout.{h,cpp}` |
| `src/scene/` | 741 | 3D 场景数据构建（原子核/壳层、晶体离子、离子物种），不含 GL 调用 | `atom_scene.{h,cpp}`、`ionic_scene.{h,cpp}`、`ion_species.{h,cpp}`、`sphere_instance.h` |
| `src/orbital/` | 1 703 | 轨道球谐网格与电子云采样（纯计算，不碰 GL） | `shape.{h,cpp}`(719 cpp)、`cloud.{h,cpp}`(777 cpp) |
| `src/render/` | 1 326 | OpenGL 渲染、状态机、着色器 | `renderer.{h,cpp}`(1222 cpp) |
| `src/ui/` | 4 989 | ImGui 面板与 Shell、主题、命令输入、动作落地 | `shell.{h,cpp}`(24/508)、`shell_actions.{h,cpp}`(39/417)、`command_line.{h,cpp}`(51/326)、`theme.{h,cpp}`(74/103)、`startup.{h,cpp}`(32/290)、`control_panel.{h,cpp}`(549 cpp)、`periodic_table.{h,cpp}`(548 cpp)、`energy_diagram.{h,cpp}`(718 cpp)、`orbital_panel.{h,cpp}`(284 cpp)、`cloud_panel.{h,cpp}`、`atom_view_2d.{h,cpp}`(346 cpp)、`molecules_panel.{h,cpp}`(131 cpp)、`periodic_table_layout.h`(148) |
| `src/*.h`（根） | 1 441 | 跨层共享头 | `shader.h`(178，可直接 include glad)、`molfile.h`(473)、`molecule.h`(100)、`picking.h`(133)、`path_utils.h`(105)、`file_dialog.h`(267)、`sphere.h`(105)、`cylinder.h`(80) |
| `src/shaders/` | 16 文件 | GLSL 3.3 着色器（atom / cloud / cube / cylinder / orbital / rect / sphere / triangle 各 vert+frag） | — |

> 行数超预算的已知债务见 [ARCHITECTURE_REVIEW.md](ARCHITECTURE_REVIEW.md) §4。

## §3 数据与资源

| 路径 | 内容 | 约定 |
|---|---|---|
| `assets/{benzene,ethanol,methane,methanol,water}.{mol,pdb}` | 5 个示例分子，各含 `.mol` 与 `.pdb` 两种格式 | 启动页 Molecules 面板与 `:open` 示例来源 |
| `assets/data/elements.json` | schema v2，118 个元素（H–Og）+ 20 条基态排布例外 | **由 `.dev/build_elements.py` 生成，不手改**；字段定义与校验见 `src/chemistry/element_database.cpp`；缺值写 `null`，不用 0 代替 |
| `assets/data/transitions.json` | 7 条跃迁参考波长（示意值） | 类氢走 Rydberg 公式，其余查此表；`chemistry/transition.cpp` 读取 |
| `assets/data/crystals/index.json` | 晶体索引 | 供 `:crystal` 与下拉框枚举 |
| `assets/data/crystals/nacl.json` | NaCl 岩盐晶体（a=564 pm，Na⁺ 102 pm，Cl⁻ 181 pm，CN=6） | `data/crystal_loader.cpp` 读取并校验 |
| `assets/fonts/` | 当前无自定义字体；ImGui 默认字体仅 ASCII（U6） | 只在 W3 或经用户批准后引入 TTF |

- 资源查找顺序：当前工作目录 → exe 目录 → exe 上级目录（`path_utils.h`）；`assets/` 与 `src/shaders/` 按此回退。
- **JSON 解析许可清单（仅 3 个文件）**：`src/chemistry/element_database.cpp`（elements.json）、
  `src/chemistry/transition.cpp`（transitions.json）、`src/data/crystal_loader.cpp`（晶体）；其他 `src/` 文件禁止 include `nlohmann/json.hpp`。
- `.dev/`：`build_elements.py`（元素数据生成）、`make_assets.py`、`build_web.sh`；不参与运行时。
- 工作树冻结未提交：`web/shell.html`、`.github/workflows/web.yml` 及 `src/app/input.cpp` 的既有本地改动（见 [BUILD_TEST_BASELINE.md](BUILD_TEST_BASELINE.md) §7）。

## §4 功能清单

「状态」列的权威定义在 [IMPLEMENTATION_STATUS.md](IMPLEMENTATION_STATUS.md) §3；此处只给 ID 与入口。
键位来自 `./build/molecule_viewer --help` 与 README；命令来自 `src/app/command_table.cpp`。

| ID | 功能 | 用户入口 | 主要代码路径 |
|---|---|---|---|
| F-01 | 分子文件加载（`.mol` V2000 / `.pdb`，无键表时按共价半径推断键） | 命令行参数、`:open <file>`、Ctrl+O、拖拽 | `src/molfile.h`、`src/molecule.h`、`src/ui/shell_actions.cpp` |
| F-02 | 球棍 / 空间填充模型切换 | Space、`:model ball\|space` | `src/render/renderer.cpp`、`src/ui/shell_actions.cpp` |
| F-03 | 轨道相机（拖拽旋转、滚轮缩放；自动旋转命令） | 鼠标、`:rotate [on\|off]` | `src/app/input.cpp`、`src/app/camera.h`、`src/ui/shell_actions.cpp` |
| F-04 | 原子标签策略与选中高亮 | 点击拾取、Shift+点击、`:labels all\|selected\|off` | `src/picking.h`、`src/ui/shell_actions.cpp` |
| F-05 | 键长 / 键角测量 | 点击两个原子（Shift 加选） | `src/app/input.cpp`、`src/app/scene.cpp` |
| F-06 | 3D / 2D 视图切换（2D 玻尔同心圆视图） | V、`:view 3d\|2d` | `src/ui/atom_view_2d.{h,cpp}`、`src/app/atom_state.h` |
| F-07 | 118 元素周期表（主表 18×7 + 镧系/锕系两行）与元素详情（静态属性、氧化态按钮、离子半径） | P / Tab 面板、`:table`、`:element <sym\|Z>`、`:panel periodic` | `src/ui/periodic_table.{h,cpp}`、`src/ui/periodic_table_layout.h`、`src/chemistry/*` |
| F-08 | 电子排布引擎（scheme v2 数据、118 元素、20 例外、离子 `charge`、`|charge|≤8`、119 格中性缓存） | `:charge ±n\|0`、+/- 键、CLI `--dump` | `src/chemistry/{element_database,aufbau_order,electron_config}.{h,cpp}` |
| F-09 | 能级图（能量顺序、逐轨道箭头、f 区 7 框、滚动并定位 HOMO） | L、`:levels [sym]`、`:panel levels` | `src/ui/energy_diagram.{h,cpp}` |
| F-10 | 3D 轨道形状（s / px / py / pz / dxy / dyz / dxz / dx2-y2 / dz2） | O、`:orbital <shape>` | `src/orbital/shape.{h,cpp}`、`src/ui/orbital_panel.{h,cpp}`、`src/render/renderer.cpp` |
| F-11 | 电子云点云（氢样径向函数 R_nl、相位两色、点云阶段） | C、`:cloud [n orbital]` | `src/orbital/cloud.{h,cpp}`、`src/ui/cloud_panel.{h,cpp}`、`src/render/renderer.cpp` |
| F-12 | 3D 原子模型（原子核 + 电子壳层，实例化球、两趟透明） | A、N（核子）、E（壳层），与晶体互斥 | `src/data/nucleus_layout.{h,cpp}`、`src/scene/atom_scene.{h,cpp}`、`src/render/renderer.cpp` |
| F-13 | 离子晶体（NaCl 岩盐，repeat 1..3，与原子模型互斥） | I、`:crystal [name]` | `src/data/crystal*.{h,cpp}`、`src/scene/ionic_scene.{h,cpp}`、`assets/data/crystals/nacl.json` |
| F-14 | 电子跃迁示意（HOMO → 空亚层；能级图吸收/发射箭头、2D 跳层、3D 壳层闪光） | 能级图点击目标框、`=`/`-` 调电荷 | `src/chemistry/transition.{h,cpp}`、`src/app/excitation.{h,cpp}`、`src/ui/energy_diagram.cpp` |
| F-15 | 启动页（无文件参数进入，5 项菜单、`j/k`/Enter/1–5/鼠标） | 无参数启动、`:startup` | `src/ui/startup.{h,cpp}`、`src/app/app_state.h` |
| F-16 | Vim 式 Shell：底部状态栏 + 命令行、模式状态机（Startup/Normal/Command/Edit）、Esc 优先级 | `;` 进 Command、Esc 逐层、`:q` 退出 | `src/app/mode.{h,cpp}`、`src/ui/shell.{h,cpp}`、`src/ui/command_line.{h,cpp}` |
| F-17 | 命令行 27 条命令、缩写与唯一前缀、Tab 补全、历史（100 条）、Ctrl+U/W | `:`（`;`）Command 模式 | `src/app/command.{h,cpp}`、`src/app/command_table.cpp`、`src/ui/command_line.{h,cpp}`、`src/ui/shell_actions.{h,cpp}` |
| F-18 | 示例分子面板（Molecules：扫 `assets/` 示例、Open、New 占位） | `:molecules`、`:panel molecules`、启动页菜单 | `src/ui/molecules_panel.{h,cpp}` |
| F-19 | CLI 自检命令（`--dump*` 共 10 类，见 §5） | 见 §5 与 `--help` | `src/app/cli.{h,cpp}` |

## §5 命令行与命令表

### §5.1 `:` 命令（27 条，单一来源 `src/app/command_table.cpp`）

| 命令 | 缩写 | 参数 | 说明 / 当前行为 |
|---|---|---|---|
| `open` | `o` | `<file>` | 打开 `.mol`/`.pdb`；无参弹文件对话框（Web 构建报 `E: file dialog is not available in the Web build`） |
| `reload` | — | — | 重载当前文件；`:e <file>!` 也映射到 reload |
| `startup` | `home` | — | 回启动页 |
| `q` / `qa` | — / `qall` | — | 退出（Esc 不再退出） |
| `version` | `ver` | — | 显示版本 |
| `help` | `h` | `[topic]` | 占位：`E: help panel is available from day 48` |
| `panel` | `p` | `<name>` | 打开面板；合法 `control/periodic/levels/orbital/cloud/molecules`；`settings`/`help` 占位 day 48，`editor` 占位阶段 G |
| `panels` | — | — | 占位：`E: Panels & Views switcher is available from day 47` |
| `close` | `clo` | — | 关闭最上层面板 |
| `only` | — | — | 只保留最上层面板 |
| `view` | — | `<3d\|2d>` | 切换 3D / 2D 视图 |
| `model` | — | `<ball\|space>` | 球棍 / 空间填充 |
| `labels` | — | `<all\|selected\|off>` | 原子标签策略 |
| `rotate` | — | `[on\|off]` | 切换 / 设置自动旋转 |
| `charge` | `ch` | `<+n\|-n\|0>` | 改当前原子电荷（正值=失电子）；`|value|≤1000` |
| `element` | `el` | `<sym\|Z>` | 选中元素 |
| `table` | `t` | — | 打开周期表面板 |
| `levels` | `lv` | `[sym]` | 打开能级图，可带元素 |
| `orbital` | `orb` | `<shape>` | 9 种形状：`s, px, py, pz, dxy, dyz, dxz, dx2-y2, dz2` |
| `cloud` | `cl` | `[n orbital]` | 电子云，如 `3dz2`、`2p` |
| `crystal` | `cr` | `[name]` | 打开离子晶体，缺省用当前或 `nacl` |
| `molecules` | `mol` | — | 打开 Molecules 面板 |
| `settings` | — | — | 占位：`E: settings panel is available from day 48` |
| `set` | — | `[key=value]` | 占位：`E: :set is available from day 48` |
| `edit` | `e` | `[file]` | 占位：`E: editor is available in stage G` |
| `write` | `w` | `[file]` | 占位：`E: write is available in stage G` |

- 解析规则（`app/command.cpp`）：前导 `:` 可省；末尾 `!` 接受（`:e <file>!` 走 reload）；双引号可含空格；
  完整名 → 显式缩写 → 唯一前缀；歧义报 `E: ambiguous command: <x> (a, b)`，未知报 `E: unknown command: <x>`；
  缺参 `E: argument required: <usage>`，多参 `E: too many arguments (expected N)`；未闭合引号 `E: unterminated quote`。
- 补全只补命令名（按 name/abbrev 前缀去重），不补参数（参数补全是原 D46 计划，现被 Blender 方案取代待定）。

### §5.2 CLI（`src/app/cli.cpp`，`--help` 为准）

`molecule_viewer [molecule file] [--dump <symbol>] [--dump-table] [--dump-levels <symbol>] [--dump-shells <symbol> [charge]] [--dump-atom3d <symbol> [charge]] [--dump-crystal <name> [repeat]] [--dump-transition <symbol> [charge] [from to]] [--dump-orbital [shape]] [--dump-cloud [n+shape]] [--dump-cache-stats]`
以及 `-h/--help`、`-v/--version`。30 条回归基线命令与期望断言见 [BUILD_TEST_BASELINE.md](BUILD_TEST_BASELINE.md) §4。

## §6 测试与工具

| 路径 | 内容 |
|---|---|
| `tests/check.h` | 轻量断言宏（`CHECK` / `CHECK_EQ` 等），测试程序自行统计 checks |
| `tests/test_element.cpp` | 元素数据（`element_data` 组，6457 checks） |
| `tests/test_crystal.cpp` | 晶体数据（`crystal_data` 组，48 checks） |
| `tests/test_chemistry.cpp` | 化学引擎（`chemistry_data` 组，28170 checks） |
| `tests/test_command.cpp` | 命令解析 / 补全 / 27 条表 / 帮助（`command` 组，675 checks） |
| `tests/test_mode.cpp` | 模式与 Esc 优先级（`mode` 组，18 checks） |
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
| [HANDOVER_REPORT.md](HANDOVER_REPORT.md) | 当前位置、待决策、下一步、雷区 | 每次交接 / 阶段结束 / 待决变化时 |
| [README.md](README.md) | 面向使用者的功能、操作、编译说明 | 功能/操作/CLI 变化时 |
| [docs/data-sources.md](docs/data-sources.md) | 元素数据来源与不确定性 | 数据来源变化时 |

**历史资料（只读参考，非规范）**
- `devlog/archive/`：旧 `generalplan.md` / `dailyplan.md` / `milestone.md` / `backlog.md` 与 `atomotheca-ui-plans/`（含 Blender UI 方案原文、Vim / GT 计划与视觉稿）。归档说明见 `devlog/archive/README.md`。
- GitHub `devlog` 分支（本地 worktree `../molecule-viewer-devlog`）：`principles/dayNN-*.md`、`releasenotes/dayNN-*.md`、`screenshots/` 与索引 README；CI 的 Release 正文来自 `releasenotes/`。流程保留，见 AGENTS.md。

## §8 明确不存在 / 占位

| 项 | 现状 |
|---|---|
| f 轨道形状（l=3，7 种） | 未实现；亚层列表可选到 f，提示 `f shape not implemented yet` 且不绘制；CLI 无对应形状 |
| 多 3D 视口 / 可拆分编辑器 | 未实现；Blender 方案拟先做 W0 原型（见 [ARCHITECTURE_REVIEW.md](ARCHITECTURE_REVIEW.md) §5） |
| 分子编辑器（阶段 G） | 未实现；`:edit` / `:write` 占位 |
| 晶体创建 / 晶胞编辑（阶段 H） | 未实现；只有内置 NaCl 与 repeat |
| GT 周期表（阶段 P） | 未实现；周期表仅 Textbook 配色 |
| 阶段 F 原子浏览增强（电子运动、能层缩放、2D 课本式示意图） | 未实现；目前 3D 电子静止、2D 为旧同心圆 + 电子点 |
| Web 完整版（阶段 I） | 冻结；`web/`、`web.yml` 未提交，不支持文件对话框/触控/小屏 |
| `:help` / `:panels` / `:settings` / `:set` / `:dump*` 界面输出 | 占位（Output 浮层未接） |
| 启动页 Settings / Help 菜单、Molecules 的 `New molecule` | 占位报错或未接线 |
| 中文字体 / 中文 UI | ImGui 默认字体仅 ASCII；所有 UI 与 CLI 文案英文 ASCII，`name_cn` 只留在数据中 |

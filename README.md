# Atomotheca

**探索原子世界。**

简体中文 | [English](README.en.md)

Atomotheca 是一个使用 C++17 与 OpenGL 构建的模块化化学可视化工作台。它将分子模型、118 种元素的元素周期表、电子排布、能级图、原子轨道、电子云与离子晶体整合在同一个桌面窗口中，并采用可拆分的 Blender 式编辑器布局。

[![GitHub](https://img.shields.io/badge/github-repo-blue?logo=github)](https://github.com/smallinkfish1/Atomotheca)
[![License](https://img.shields.io/github/license/smallinkfish1/Atomotheca?color=blue)](LICENSE)
[![Language](https://img.shields.io/badge/C%2B%2B-17-blue?logo=cplusplus&logoColor=white)](src)
[![OpenGL](https://img.shields.io/badge/OpenGL-3.3%20Core-blue)](#技术栈)
[![Build](https://img.shields.io/github/actions/workflow/status/smallinkfish1/Atomotheca/build.yml?branch=main&logo=githubactions&logoColor=white)](https://github.com/smallinkfish1/Atomotheca/actions/workflows/build.yml)
[![Release](https://img.shields.io/github/v/release/smallinkfish1/Atomotheca?include_prereleases&sort=semver&color=blue)](https://github.com/smallinkfish1/Atomotheca/releases)
[![Platform](https://img.shields.io/badge/platform-Linux%20%7C%20Windows-lightgrey)](#快速开始)

[概览](#概览) · [工作台](#工作台) · [功能](#功能) · [技术栈](#技术栈) · [快速开始](#快速开始) · [项目状态](#项目状态) · [路线图](#路线图) · [开发](#开发) · [许可证](#许可证)

## 概览

Atomotheca 不仅是一个分子查看器。它被组织为一个工作台：窗口划分为 `Atom`、`Periodic`、`Energy` 三个工作区（Workspace）；每个工作区包含若干区域（Area），每个区域承载一个编辑器，例如 3D 视口、元素周期表、能级图或属性面板（Properties）。区域可以拆分、合并、调整大小或切换为其他编辑器类型，同时整个会话共享同一份化学数据。

化学层采用数据驱动、规则计算的方式。元素记录保存在 `assets/data/elements.json`（118 种元素，H 至 Og），电子排布、壳层与常见离子根据 Aufbau 顺序加上有文档记录的例外补丁计算得出，而不是为每种元素硬编码。同一数据层同时供 GUI 与无头的 `--dump*` 命令使用，因此无需 GPU 也能验证化学行为。

- **会话内单一数据源**：当前选中的元素、离子电荷、显示模式与光照由所有编辑器共享；在周期表中切换元素，会同时更新 3D 原子模型、能级图与 2D 示意图。
- **可组合布局**：工作区与区域的行为类似编辑器工作台，而不是一组固定的浮动窗口。
- **确定性验证**：化学测试与 ASCII 转储可以无头运行；GUI 在其上提供可视化探索。
- **极简依赖**：C++17、OpenGL 3.3 Core、GLFW、Dear ImGui 以及少量随仓库提供的单文件库。

工作台模型受 Blender 的区域布局启发，同时具有 niri 等平铺合成器的低装饰、单窗口观感。可选的 Vim 风格 `:` 命令条与 F3 搜索计划在工作台后续版本中实现。

## 工作台

`v0.8.0-alpha1` 预览版用单个工作台窗口取代了 v0.6.0 界面中各自独立的浮动面板；工作台由宿主（host）管理，宿主持有工作区模型、区域树（area tree）与编辑器分发逻辑。

> **截图待补。** 仓库中尚未提交工作台的真实截图，本 README 也没有放占位图片。计划使用的文件列在 [`docs/assets/screenshots/README.md`](docs/assets/screenshots/README.md)：`workbench-overview.png`、`molecular-view.png` 和 `atomic-visualization.png`。

### 工作区与预置布局

顶栏显示 `Atomotheca` 标题与工作区标签 `Atom`、`Periodic`、`Energy`（`Edit` 为后续阶段预留，显示为禁用）。切换标签会恢复该工作区之前的布局与编辑器状态。

| 工作区 | 默认编辑器 |
|---|---|
| **Atom** | 3D Viewport + Properties |
| **Periodic** | Periodic Table + Properties |
| **Energy** | Energy Diagram + Properties |

Properties 默认以允许的最小份额（工作区的 15%）打开，可以拖动分隔条调整。每个区域是递归拆分树的一片叶子；单个工作区最多容纳 8 个区域。

### 区域操作

每个区域的 `Menu` 提供：

- **Split Horizontal** / **Split Vertical**：将区域左右并排拆分（水平方向，沿 X 轴）或上下堆叠拆分（垂直方向，沿 Y 轴）。从 3D 视口或空区域拆分时，新区域固定为 Properties，以保持单视口策略。
- **Join Areas**：将两个兄弟叶子区域合并为一个。被选中的区域保留其编辑器与状态，兄弟区域被关闭。若兄弟节点是子树，则不能合并。
- **Change Editor**：将区域切换为其他编辑器类型。切换到相同类型是空操作；切换到其他类型会重置该区域的私有状态。
- **Close Area**：移除该区域；工作区中最后一个区域不可关闭。

区域之间的分隔条可以拖动以重新分配大小。活动区域会高亮显示。

### 编辑器

| 编辑器 | 在 `v0.8.0-alpha1` 中的状态 |
|---|---|
| 3D Viewport | 可用：在其区域内渲染 3D 场景 |
| Properties | 可用：全部属性分区，可滚动 |
| Periodic Table | 可用 |
| Energy Diagram | 可用 |
| 2D Schematic | 可用 |
| Library | 可用：内置示例分子与当前文件信息 |
| Outliner | 占位 |
| Output | 占位 |
| Preferences | 占位 |
| Edit | 预留（禁用；计划在后续阶段提供） |

### 状态与输入

- **每区域状态**归该区域的编辑器实例所有。**会话状态**（选中的元素与电荷、显示模式、光照、轨道与电子云设置）是共享的：把周期表替换为 3D 视口后再换回来，之前选中的元素仍在。
- **Splash**：不带分子文件启动 Atomotheca 时，会出现一张可关闭的 Splash 卡片，提供示例分子、`Open...`、`About` 和 `Close`。在命令行直接传入文件路径会跳过 Splash。
- **视口内鼠标操作**：按住鼠标中键环绕旋转，滚轮缩放，左键点击原子选中，`Shift`+ 点击加入选择，点击空白处清空选择。仅当指针位于 3D 视口内时才响应这些输入。
- **调节**：各种开关与滑块位于 Properties 中（显示模式、原子模型、离子晶体、轨道、电子云、动画、光照、背景等）。

## 功能

### 分子可视化

- 读取 `.mol`（V2000）与 `.pdb` 文件；文件缺少键表时，按共价半径推断化学键。
- 球棍模型与空间填充模型，采用 CPK 元素配色与双光源 Blinn-Phong 着色。
- 自动将加载的分子居中并调整相机适配。
- 轨道相机，支持自动旋转。
- 点击选中原子并显示标签；可查看当前选择对应的键长与键角。
- 内置示例分子：甲烷、甲醇、乙醇、苯和水（`.mol` 与 `.pdb`）。

### 原子结构

- 来自 `assets/data/elements.json` 的全部 118 种元素（H 至 Og，第 1–7 周期）数据。
- 3D 原子模型：质子与中子组成的原子核，外覆半透明电子壳层。
- 2D 示意图：玻尔式同心壳层与电子点图。它是教学示意图，不是物理运动轨迹模型。
- 离子电荷选择在各编辑器间共享，常见离子由化学规则推导。

### 元素周期表

- 完整 18 族布局，7 个周期加上镧系与锕系两行，按元素类别着色。
- 元素详情：名称、电负性、共价半径与范德华半径、氧化态。
- 氧化态按钮切换当前离子，原子模型、能级图与 2D 示意图随之更新。

### 电子排布、能级与跃迁

- 电子排布由化学规则引擎计算（Aufbau 顺序、例外补丁、泡利不相容原理与洪特规则），而不是把排布式作为字符串硬编码。
- 2D 能级图：每个亚层画作一行轨道方框与自旋箭头，`4s` 位于 `3d` 下方；支持滚动，覆盖全部 118 种元素及其离子。
- 点击最高占据亚层上方的空亚层，会激发单个电子，并演示吸收与回落过程（约 500 ms）。
- 类氢离子使用 Rydberg 公式；其他元素使用 `assets/data/transitions.json` 中的示意谱线，光子颜色由波长推导。

### 轨道与电子云

- 提供 `s`、`p` 以及五个 `d` 轨道的 3D 形状，由球谐函数的角向部分生成，并带有 Fresnel 边缘高光。亚层列表跟随当前原子。
- 电子云点云按概率密度 `|R_nl(r) * Y(theta, phi)|^2` 采样，覆盖 `n = 1-6` 与 `s`/`p`/`d` 角向函数，包含可见的径向节面与波函数符号着色。
- Properties 中显示电子云统计信息（平均半径与 `r98` 半径）。

### 离子晶体

- 氯化钠岩盐结构，支持 1x1x1 到 3x3x3 的重复扩展。
- 离子尺寸采用 Shannon 六配位离子半径，保持 Na+ 与 Cl- 的真实相对比例。
- 目前仅内置 NaCl 一种晶体。

### 无头命令行

`molecule_viewer` 还提供一组确定性的命令，无需窗口或 GPU，可作为回归检查：

- `--dump <symbol>`、`--dump-table`、`--dump-levels <symbol>`、`--dump-shells <symbol> [charge]`、`--dump-atom3d <symbol> [charge]`
- `--dump-crystal <name> [repeat]`、`--dump-transition <symbol> [charge] [from to]`、`--dump-orbital [shape]`、`--dump-cloud [n+shape]`、`--dump-cache-stats`

运行 `molecule_viewer --help` 查看完整选项说明。

## 技术栈

| 层级 | 技术 |
|---|---|
| 编程语言 | C++17 |
| 图形 | OpenGL 3.3 Core（GLSL 330） |
| 窗口 / 输入 | GLFW 3.3+ |
| 界面 | Dear ImGui v1.90.9（自研区域布局，不使用 docking 分支） |
| GL 加载 | GLAD（随仓库提供） |
| 数学库 | GLM（随仓库提供；也支持系统包） |
| JSON | nlohmann/json 3.11.3（随仓库提供的单头文件） |
| 构建系统 | CMake 3.16+ |
| 测试 | CTest |

数据表（元素、跃迁、晶体）均为 `assets/data/` 下的 JSON 文件。

## 快速开始

### 环境要求

- CMake 3.16 或更新版本，以及支持 C++17 的编译器（GCC 9+、Clang 10+ 或 MSVC 2019+）。
- 支持 OpenGL 3.3 Core 的 GPU 驱动。
- GLFW 3.3 或更新版本以及 GLM（Linux 上可用系统包，Windows 上使用 vcpkg，或按下文使用源码回退）。
- Dear ImGui v1.90.9：不随仓库提交；配置前需将其拉取到 `external/imgui`。

### 选择分支

`main` 目前保留 v0.6.0 稳定基线。本 README 描述的工作台位于 `dev-ui-blender` 分支，并以 `v0.8.0-alpha1` 预览版发布。要体验它，请构建 `dev-ui-blender`（或从 [Releases](https://github.com/smallinkfish1/Atomotheca/releases) 下载预编译包）：

```bash
git clone -b dev-ui-blender https://github.com/smallinkfish1/Atomotheca.git
cd Atomotheca
```

### Linux（Debian / Ubuntu）

```bash
sudo apt update
sudo apt install build-essential cmake git libglfw3-dev libgl1-mesa-dev libglm-dev

git clone --depth 1 --branch v1.90.9 https://github.com/ocornut/imgui.git external/imgui

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
```

说明：

- GLAD、GLM 与 nlohmann/json 已随仓库放在 `external/` 中；GLFW 优先使用系统的 `glfw3` 包，未找到时若你把 GLFW 源码克隆到了 `external/glfw`，CMake 会退回使用该源码构建。
- `external/imgui` 是必需的；原生 Linux 构建中 `external/glfw` 是可选的。

### Windows（MSVC + vcpkg）

CI 使用 MSVC 与 vcpkg 静态三元组构建 Windows 版本：

```powershell
git clone --depth 1 --branch v1.90.9 https://github.com/ocornut/imgui.git external/imgui
vcpkg install --classic glfw3:x64-windows-static glm:x64-windows-static

cmake -S . -B build -A x64 `
  -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake `
  -DVCPKG_TARGET_TRIPLET=x64-windows-static `
  -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded `
  -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

可执行文件为 `build/Release/molecule_viewer.exe`。打 tag 的发布版本会附带 Windows x64 预编译压缩包。

### 运行

```bash
./build/molecule_viewer                      # default sample (methane) + splash
./build/molecule_viewer assets/benzene.mol   # open a file directly, no splash
```

`assets/` 与 `src/shaders/` 会依次在当前工作目录、可执行文件所在目录及其上级目录中查找，因此无论在仓库根目录还是 `build/` 目录内运行都可以。若要把可执行文件复制到别处，请同时复制 `assets/` 与 `src/shaders/`（或执行 `cmake --install build --prefix <dir>`）。

### 测试

```bash
ctest --test-dir build --output-on-failure
```

在 `dev-ui-blender`（v0.8.0-alpha1）上，CTest 运行 9 组测试：`element_data`、`crystal_data`、`chemistry_data`、`command`、`mode`、`layout`、`workspace`、`editor_registry` 和 `viewport`。在 `main`（v0.6.0）上，运行的是 5 组数据/逻辑测试。这些测试不创建窗口，也不需要 GPU。

## 项目状态

**当前预览版：`v0.8.0-alpha1`** —— 阶段 E（工作台）的 W0 与 W1 里程碑已在 `dev-ui-blender` 上完成。`main` 仍保留 `v0.6.0` 稳定基线；工作台计划在 `1.0.0` 收口。权威状态表与证据见 [`IMPLEMENTATION_STATUS.md`](IMPLEMENTATION_STATUS.md)。

### 当前可用

- v0.6.0 的全部化学可视化功能（分子、118 种元素的周期表、电子排布、能级与跃迁、轨道、电子云、3D 原子模型、2D 示意图、NaCl 晶体）。
- 工作台宿主（host）：`Atom` / `Periodic` / `Energy` 工作区与预置布局；拆分、合并、关闭区域与切换编辑器；切换工作区标签时保留各工作区状态；可关闭的启动 Splash。
- 已迁移到新布局的编辑器：3D Viewport、Properties、Periodic Table、Energy Diagram、2D Schematic 与 Library；3D 渲染与原子标签裁剪到视口区域内；鼠标环绕、缩放、拾取仅在视口内路由。

### 已知限制

- `Outliner`、`Output` 与 `Preferences` 仅作为占位项出现在编辑器菜单中，功能将在 W2 补齐。
- v0.6.0 界面的全局键盘快捷键尚未映射到工作台（计划在 W2 完成）；请使用 Properties 面板与工作区控件。`Ctrl+O` 仍会打开旧的文件对话框。
- 布局与工作区状态仅在当前会话内保留，不会在两次运行之间持久化。
- 离子晶体目前只有 NaCl；3D 形状覆盖 `s`、`p`、`d` 轨道（尚无 `f` 形状）；非氢元素的跃迁波长为示意值。
- 旧的浮动面板界面暂时保留在隐藏参数 `--legacy-ui` 之后，直到 W2 移除旧路径。
- WebAssembly 目标不包含在工作台预览中。

## 路线图

- **工作台完工（W2–W3 → 1.0.0）**：*进行中*。视口外框与交互、命令栏/搜索与 Output 编辑器、Properties 分页与 Outliner、Library/Preferences、旧快捷键别名、移除旧界面路径、完整主题/图标/字体与响应式打磨。
- **阶段 F（1.1.0）**：*计划中*。原子浏览增强，如 3D 电子运动、能层间距/聚焦与课本风格 2D 示意图。
- **阶段 P（1.2.0）**：*计划中*。GregTech 风格周期表配色与材料可视化（GregTech-inspired material visualization）。
- **阶段 G（1.3.0）**：*计划中*。分子编辑器（预留的 `Edit` 工作区）。
- **阶段 H（1.4.0）**：*计划中*。晶体/晶胞与离子化合物创建。
- **Web 版本（`web-v1.5.0`）**：*计划中*。应用的 WebAssembly 版本。
- **2.0.0**：*计划中*。最终收口。

当前预览版之后的一切内容均为计划，可能调整；目前真正实现的只有[项目状态](#项目状态)下列出的功能。

## 开发

贡献规则与文档地图见 [`AGENTS.md`](AGENTS.md)。项目文档：

| 文档 | 内容 |
|---|---|
| [`AGENTS.md`](AGENTS.md) | 开工规则、硬约束与文档地图 |
| [`ARCHITECTURE_REVIEW.md`](ARCHITECTURE_REVIEW.md) | 架构、分层与设计决策 |
| [`PROJECT_INVENTORY.md`](PROJECT_INVENTORY.md) | 能力清单与仓库地图 |
| [`IMPLEMENTATION_STATUS.md`](IMPLEMENTATION_STATUS.md) | 已实现与计划状态及证据 |
| [`BUILD_TEST_BASELINE.md`](BUILD_TEST_BASELINE.md) | 构建与测试基线 |
| [`HANDOVER_REPORT.md`](HANDOVER_REPORT.md) | 当前交接说明与下一步 |
| [`docs/data-sources.md`](docs/data-sources.md) | 元素数据来源与不确定性说明 |
| [`docs/development/EXECUTION_PLAN.md`](docs/development/EXECUTION_PLAN.md) | 开发执行计划 |

实现原理与发布说明保存在 [devlog 分支](https://github.com/smallinkfish1/Atomotheca/tree/devlog)。

## 许可证

[MIT](LICENSE) © 2026-2027 small_inkfish

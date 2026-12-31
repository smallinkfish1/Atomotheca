# Atomotheca Blender 式 UI 对照方案（草案）

> 日期：2026-12-31
> 状态：**方案对照与影响分析，待确认**；本文件不改既有 `dailyplan.md` / `milestone.md` 排期，不改代码。
> 基线：`main` `b426e20`（D45 完成，阶段 E 第 3 天；`0.7.0-alpha3` 待用户打 tag），CTest 5/5。
> 已确认的四个前提（2026-12-31 用户选择）：
> 1. 「像 Blender」四个层面**全部要**：布局与视觉、交互方式、可拆分区域系统、工作区。
> 2. D43–D45 的 Vim 式 Shell **保留为底层能力**：命令表 / 解析 / 动作系统作为 F3 搜索、菜单与可选命令行的后端；外壳重做。
> 3. **先出对照方案**，用户确认后再重排逐日计划与代码。
> 4. 布局实现用 **docking 分支还是保持非 docking**：看本方案的对照后再定（本文给出推荐）。

---

## 0. 一页速览

### 0.1 结论先行

| 项 | 提案 | 说明 |
|---|---|---|
| 最终形态 | **Blender 式单窗口 3D 工作台** | 顶部菜单/工作区栏 + 可任意拆分/合并的区域树 + 中央 3D 视口（含头部菜单、左侧工具条、右侧 N 侧栏、导航 gizmo）+ 右侧 Outliner / Properties + 底部状态栏 + F3 搜索 + 鼠标驱动导航 |
| 布局实现（推荐） | **方案 A：自研 `AreaLayout` 树，保持非 docking ImGui 1.90.9** | 更贴近 Blender 的「区域 = 一个编辑器类型，角落拆分/合并」语义；零依赖/CI 变更；纯逻辑可单测 |
| 备选 | **方案 B：Dear ImGui docking 分支** | 省去部分停靠代码，但更偏 IDE 式 tab 停靠；且会触碰 `build.yml` 中固定的 `IMGUI_VERSION: v1.90.9`（当前冻结项），需要额外授权 |
| 复用 D43–D45 | 命令表 / 解析 / 补全 / 动作层 / 主题工具 / 内容面板保留 | `app/command.*`、`command_table.cpp`、`ui/shell_actions.*`、`ui/theme.*`、周期表 / 能级图 / 2D 视图等 |
| 退场 / 降级 | Vim 启动页、底部常驻命令行、`hjkl` 与 Normal 模式块、旧 `panelOrder` | 启动页改成可选 Blender 式 Splash；`: ` 命令行降级为默认隐藏的快捷命令条 |
| 粗估工作量 | **15–20 个开发日**（三波交付，见 §9） | 原 D46–D49 剩 4 天；阶段 E 需延长，后续 F/P/G/H 顺延 |
| 版本 | 仍以「UI 完成即 `1.0.0`」为原则 | 预览线可继续 `0.7.0-alphaN` 或另起 `0.8.0-alphaN`，见 §8.2 |

### 0.2 改完以后的画面（文字示意）

```text
┌────────────────────────────────────────────────────────────────────────────┐
│ Atomotheca  File  Edit  View  Select  Window  Help    [Atom][Periodic]...  │ 28 px 顶栏
├──────┬───────────────────────────────────────────────┬─────────────────────┤
│ 工具 │ [Atom v] [View v] [Overlays v] [Shading v] ...│ Outliner            │
│ 条 T │                                               │  ▾ Scene            │
│ ⬆ ✋ │                                               │    Molecule ...     │
│ 🔍   │                  3D 视口                      │    Orbital ...      │
│      │                                         ◉     │  Properties         │
│      │                                   (导航 gizmo) │ [View][Atom][Orb].. │
│      │                                               │  ▾ Display          │
│      │                                               │  ▾ Lighting         │
├──────┴───────────────────────────────────────────────┴─────────────────────┤
│ LMB Select | MMB Orbit | Shift+MMB Pan | Wheel Zoom | RMB Context | F3 ... │ 24 px 状态栏
└────────────────────────────────────────────────────────────────────────────┘
```

面板不再是互相遮挡的独立浮窗：每一块都是布局树里的「区域（Area）」，可拖分隔条改大小、可拆分/合并、可在头部切换编辑器类型；工作区（workspace）保存一整棵区域树。

### 0.3 与原 Vim 计划的关系

- 阶段 E 目标从「Vim 式 Shell」改为「**Blender 式工作台**」；收口版本仍计划 `1.0.0`（若用户不改）。
- 原 D46（参数补全 / Output / `:dump*`）**不丢**：参数补全并入 F3 搜索与命令条；Output 浮层改成 **Output 编辑器**；保留至新计划。
- 原 D47（面板注册表 / Esc 选择器 / 面板套壳）由区域树 + 编辑器体系取代。
- 原 D48（Vim 键位 / Help / `:set` / 响应式）拆解：`hjkl` 与 Normal 模式块退场，Help / `:set` / 响应式保留并改成 Blender 式入口（Help 菜单 / Preferences / 窗口 clamp）。
- 阶段 F（原子浏览增强）、P（GT 周期表）、G（分子编辑器）、H（晶体创建）内容不变，整体顺延；其中 F 的 2D 课本式示意图天然落在 `2D Schematic` 编辑器里，P 的周期表落在 `Periodic Table` 编辑器里，G 的编辑能力落在 `Edit` 模式与 `Editor` 属性和工具条里。

---

## 1. 目标与非目标

### 1.1 目标（四个层面）

**A. 布局与视觉**

- 单一 OS 窗口内的 Blender 式桌面：顶栏、区域树、状态栏；石墨灰暗色主题；紧凑行高与清晰的层级。
- 区域（Area）= 一块矩形工作区，带**编辑器类型**（3D Viewport / Outliner / Properties / Periodic Table / Energy Levels / 2D Schematic / Library / Output / Edit）。
- 三个层级的可控尺寸：顶栏 / 状态栏固定；区域之间由可拖分隔条（splitter）调整；区域内部面板可折叠。
- 视觉自绘：直线细边框、方角/微圆角、紧凑控件；自绘一套 16×16 矢量图标（不搬 Blender GPL 素材，全部 `ImDrawList` 自绘，MIT 干净）。

**B. 交互方式**

- 3D 视口鼠标导航：**中键拖动环绕、Shift+中键平移、滚轮缩放、左键点选、右键上下文菜单**；视口导航 gizmo（右上角 XYZ 轴，点轴切换前/右/顶视图）；`F3` 操作搜索。
- 视口头：模式/视图菜单、着色/显示下拉、叠加层（标签）开关、原子模型/离子晶体快捷开关。
- 左侧工具条（`T` 折叠）：选择、环绕、平移、缩放、测量（复用现有键长/键角读数）——只放真实能用的工具，不做空按钮。
- 右侧 N 侧栏（`N` 折叠）：当前原子/元素/选中项的快速信息与视图设置；完整属性在 Properties 编辑器。
- 面板交互：折叠标题（三角箭头）、滑块、复选、下拉、颜色块、右键菜单、悬停提示；数值控件尽量支持点击输入与拖动（v1 至少滑块可拖、点击输入）。
- 右键菜单（视口 / Outliner / 周期表格子 / 区域头部）：执行与命令表相同的动作。

**C. 可拆分区域系统**

- 任意区域可**水平/垂直拆分**、**与相邻区域合并**、**关闭**（保留至少一个区域）、**切换编辑器类型**。
- 拖动分隔条调整比例；有最小尺寸与窗口缩小后的 clamp（响应式）。
- 区域树是纯数据结构，可无窗口单测（拆分、合并、比例、clamp、按矩形命中区域）。

**D. 工作区（Workspaces）**

- 顶栏标签切换工作区；每个工作区一套预置区域树，会话内可改；v1 至少 4 个：`Atom`（默认）、`Periodic`、`Energy`、`Crystal`；`Edit` 在阶段 G 加入。
- 切换工作区保留全局状态（当前元素 / 电荷 / 分子 / 视图等），只换布局与编辑器组合。
- 不做自定义工作区持久化到磁盘（v1 会话内记忆；若需要后续再加 `layout.ini`）。

### 1.2 非目标（明确不做，防止范围膨胀）

- 多 OS 窗口 / 把区域拖出成独立窗口 / 多显示器。
- 节点编辑器、Shader 编辑器、时间轴/动画摄影表、Python 控制台、插件/Addon、完整 Keymap 编辑器。
- 复刻 Blender 全部快捷键与全部视觉细节；不复刻 Blender 的 GPL 图标/主题素材/字体。
- 中文界面：沿用项目硬约束「UI 文案一律英文 ASCII」；字体可换但字形集仍只保证 ASCII。
- 正投影相机 / 透视-正交切换、真实材质着色（仍 Blinn-Phong 球棍/空间填充）。
- 一次同时开多个独立的 3D 视口相机（v1 只支持一个 3D Viewport 区域；重复打开显示同一相机或提示，见 §5.6）。

---

## 2. Blender 界面模型 → Atomotheca 映射

| Blender 元素 | Atomotheca 对应物 | 现有可复用模块 |
|---|---|---|
| Top Bar（菜单 + 工作区标签） | `Atomotheca` 菜单：File / Edit（G 起）/ View / Window? / Help；中右：工作区标签；右端：当前文件/版本 | 菜单动作全部走 `app::CommandRegistry`；版本行逻辑参考 `printContextInfo` |
| Area（区域）与编辑器类型 | `AreaLayout` 树，叶子 = 编辑器类型 | 新 `app/layout*` + `ui/workspace*` |
| 3D Viewport | 主视口：3D 分子/原子/轨道/电子云/晶体 + 头部菜单 + 左工具条 + N 侧栏 + 导航 gizmo + 标签叠加 | `render/renderer.*`、`scene/*`、`app/camera.h`、`picking.h`、`ui/control_panel.cpp` 的标签绘制 |
| Outliner | 场景对象树（Scene → Molecule / Atom model / Crystal / Orbital / Cloud / Labels / 2D Schematic），眼睛开关与选中 | `g_atom`、`g_ionic`、`g_orbital`、`g_cloud`、`g_ui`、`g_app` |
| Properties | 右侧上下文属性编辑器：标签页 `View / Atom / Orbital / Cloud / Crystal / Molecule` | `ui/control_panel.*`、`ui/orbital_panel.*`、`ui/cloud_panel.*`、周期表详情部分逻辑 |
| Periodic Table | 独立编辑器（网格 + 详情） | `ui/periodic_table.*`（直接嵌入区域） |
| Energy Levels | 独立编辑器（能级 + 点击激发） | `ui/energy_diagram.*`（直接嵌入区域） |
| 2D Schematic | 独立编辑器（原 2D 玻尔视图；阶段 F 起课本式示意图） | `ui/atom_view_2d.*` |
| Library / Molecules | 独立编辑器：示例分子列表 + Open + New（阶段 G 占位） | `ui/molecules_panel.*`（改造为区域内容） |
| Output / Console | 独立编辑器：命令输出 / `:dump*` 长文本 / 状态历史 | 新 `ui/output_view.*`（部分来自 D46 计划） |
| Status Bar | 底部 24 px：左键位提示 / 中状态消息（`E:` 红）/ 右几何统计与视图 | `ui/shell.cpp` 的状态消息逻辑 + `app.statusMsg` |
| F3 Search | 操作搜索：命令名 / 缩写 / 描述 / 分类；回车执行；参数补全 | `app/command.*` + `ui/command_line.*`（复用候选与输入） |
| Splash | 可选启动 Splash（Logo、版本、最近文件/示例、Open、About） | `ui/startup.*` 改造或退役（待确认，见 §11） |
| Preferences | 轻量 Preferences 弹窗或编辑器（主题、UI 比例、键位提示开关） | `:set` 预留 + 新选项 |

### 2.1 编辑器类型（v1 清单）

| ID | 显示名 | 内容 | 阶段 |
|---|---|---|---|
| `View3D` | 3D Viewport | 3D 场景 + 头部 + 工具条 + 侧栏 + gizmo + 标签 | E 重做 |
| `Outliner` | Outliner | 场景对象树 / 可见性开关 | E 重做 |
| `Properties` | Properties | 上下文属性页（View / Atom / Orbital / Cloud / Crystal / Molecule） | E 重做 |
| `Periodic` | Periodic Table | 118 格 + 详情 + 氧化态按钮 | 已有（C） |
| `Energy` | Energy Levels | 能级图 + 点击激发 | 已有（D） |
| `Schematic2D` | 2D Schematic | 当前 2D 玻尔视图；F 起课本式 | 已有（A）+ F 增强 |
| `Library` | Molecules | 示例列表 + Open + New 占位 | D44 已有 |
| `Output` | Output | 文本输出 / `:dump*` / 消息历史 | D46 改造 |
| `Preferences` | Preferences | 设置项（可弹窗，也可作编辑器） | D48 改造 |
| `Edit` | Editor | 分子编辑面板（A/B 工具、选择属性） | 阶段 G 预留 |

> 颜色/视口背景等显示项放 `Properties > View`，不在多个编辑器重复实现。

### 2.2 现有功能 → 新落点（功能保全清单）

| 现有能力 | 现状位置 | Blender 式落点 |
|---|---|---|
| 打开 `.mol/.pdb`（按钮 / Ctrl+O / 拖放 / 示例） | Control Panel + Molecules 浮层 + 启动页 + 拖放 | File 菜单 / Library 编辑器 / Splash；拖放保留（`input.cpp` 不动） |
| 分子信息（文件、原子/键数、半径、状态消息） | Control Panel `MOLECULE` | Properties > Molecule；状态消息也进底栏 + Output |
| 选中原子信息 / 键长 / 键角（2 原子 / 3 原子）、Clear selection | Control Panel `SELECTION` | Properties > Molecule（Selection 分组）+ 视口叠加标签；工具条 `Measure` 高亮 |
| 球棍 / 空间填充、半径缩放 | Control Panel `DISPLAY` | Properties > View（Display）；视口头部 Shading 快捷图标/菜单 |
| 标签（选中 / 全部） | Control Panel `DISPLAY` | Properties > View + 视口头部 Overlays 弹出菜单 + Outliner（保持 `showSelectedLabels` / `showAllLabels`） |
| 周期表 / 能级图显示开关 | Control Panel 勾选 + 快捷键 P / L | 不再有「开关」：对应编辑器存在于工作区/可拆分；`P` / `L` 改为切换 `Periodic` / `Energy` 工作区（或在当前区域切编辑器） |
| 3D 原子模型（核 / 壳层 / 电子）、核子 N、壳层 E | Control Panel `ATOM MODEL` + 键位 | Properties > Atom / Outliner（Atom model 子项）；`A` 开关保留、`N`/`E` 可保留或移入 View 菜单 |
| 离子晶体（NaCl）、repeat 1..3、离子半径比例 | Control Panel `IONIC CRYSTAL` | Properties > Crystal + Outliner；`I` 开关保留 |
| 自动旋转 / 速度 | Control Panel `ANIMATION` | Properties > View（Animation） |
| 光照 4 项 / 背景色 / 重置 | Control Panel `LIGHTING` / `BACKGROUND` | Properties > View（Lighting / Background） |
| 元素图例 | Control Panel `ELEGEND` | Properties > View（Legend，折叠）或视口 Overlays 弹出 |
| 键盘鼠标帮助 | Control Panel `KEYBOARD & MOUSE` | Help 菜单 / Help 面板 / 状态栏提示；不常驻占空间 |
| 周期表 118 格 + 详情 + 电负性/半径/氧化态/离子按钮 | Periodic Table 窗口 | `Periodic Table` 编辑器（内容不变）；选中元素同步 Properties > Atom |
| 能级图 + 点击激发 + 提示 | Energy Diagram 窗口 | `Energy Levels` 编辑器（内容不变；`BeginChild` 滚动保留） |
| 轨道形状（9 种、亚层下拉、f 提示、alpha、隐藏分子、显隐） | Orbital 折叠区（原 Control Panel） | Properties > Orbital |
| 电子云（n / 角动量 / 点数 / 点径 / 透明度 / 种子重采样 / ⟨r⟩ / r98 / 隐藏分子） | Cloud 折叠区 | Properties > Cloud |
| 2D 玻尔视图 | `g_atom.view == Atom2D` 整窗绘制 | `2D Schematic` 编辑器（`V` 在中心区域切换 3D ↔ 2D 或切换编辑器） |
| 电子跃迁 / 3D 闪光 | 能级图点击 + 3D 壳层闪光 | 保留（Energy 编辑器 + 3D 视口） |
| 示例分子列表 / Open / New 占位 | Molecules 浮层（D44） | `Library` 编辑器 + Splash 最近文件 |
| 命令行 27 条命令 / 补全 / 历史 | 底部命令行（D45） | F3 搜索为主；`:` 快捷命令条（默认隐藏）+ 菜单/右键菜单；同一 `CommandRegistry` |
| `--dump*` 30 条 CLI | 终端 | 不变（逐字回归）；应用内 `:dump*` → Output 编辑器（D46 计划迁移） |
| `:help` / `:set` / Settings | D45 占位 / D48 计划 | Help 菜单/面板；`Preferences` 弹窗或编辑器 |
| 拖拽文件进窗口 | `input.cpp` drop 回调 | 保留不动（见 §4.3） |

---

## 3. 布局系统：方案 A vs 方案 B

### 3.1 共同设计：区域树数据模型（两方案都要）

不管是自研树还是 docking 分支，都需要一份**纯逻辑**的布局模型（可无窗口单测）：

```text
EditorType { View3D, Outliner, Properties, Periodic, Energy, Schematic2D, Library, Output, Preferences, Edit, None }
AreaNode:
  leaf:  areaId, EditorType
  split: axis (Horizontal | Vertical), ratio (0.15..0.85), first, second
Workspace:
  name, root AreaNode, activeAreaId
```

操作：`splitArea(areaId, axis, newType)`、`joinArea(areaId, neighbor)`、`closeArea`、`setEditorType(areaId, type)`、`setRatio(splitId, ratio)`、`computeRects(root, size, gutter)`（纯数学，输出每个叶子的矩形与分隔条矩形）、`hitArea(point)`。
渲染层只负责把矩形变成 ImGui 子区域/停靠窗口并画内容；测试直接测树与几何（clamp、最小尺寸、拆分/合并结果）。**建议放 `src/app/layout.{h,cpp}`（不 include ImGui/GL）**，`tests/test_layout.cpp` 作为新 CTest 组 `layout`。

### 3.2 方案 A：自研 AreaLayout 树（非 docking ImGui 1.90.9）——推荐

**做法**

- 根窗口（全屏 `NoDecoration`）或若干顶层 `NoDecoration` 窗口按 `computeRects` 摆放：每个叶子一块内容区，顶端 24 px 头部（编辑器类型下拉按钮 + 编辑器自己的菜单/控件），四周 4 px 分隔条；顶栏 28 px、底状态栏 24 px 固定在根布局里。
- 拆分/合并：
  - 区域头部右键菜单：`Split Horizontal`、`Split Vertical`、`Join with Neighbor`、`Close Area`、`Change Editor Type`；
  - 区域角落热区拖动（Blender 手势）：可选做；即使不做手势，菜单也能覆盖全部能力。
- 编辑器类型切换：点击头部左侧小图标+下拉，列出可用编辑器类型（与菜单同源）。
- 工作区：顶栏标签；每个工作区存一棵默认树（预置布局）；切换只换树。
- 3D 视口用 GL `glViewport` / `glScissor` 只画视口矩形（见 §4.2），其余编辑器是 ImGui 自绘。
- 现有 ImGui 独立窗口面板全部改成「在指定矩形内绘制」的编辑器函数（去掉 `Begin(title)`，改 `BeginChild` 或纯 DrawList 按 rect 画）。

**优点**

- **语义最贴近 Blender**：Blender 的区域是「单编辑器 + 角落拆分/合并」，不是 IDE 的标签页停靠容器；方案 A 能做成每区一个编辑器、无 tab 栏。
- **零依赖变更**：继续使用 `external/imgui` `v1.90.9`；CI `build.yml` 的 `IMGUI_VERSION: v1.90.9` 不用动（当前约束要求不碰 `build.yml`）；本地/CI/Web 构建脚本不变。
- **完全可控**：主题、焦点、输入路由、最小尺寸、动画/性能可按项目需要写；纯树模型可单测。
- **无跨平台窗口管理风险**：都画在一个窗口里，Emscripten Web 兼容性风险低（虽仍冻结到阶段 I）。

**缺点 / 成本**

- 需要自己实现分隔条拖动、拆分/合并、角落命中、ID 与焦点管理（约 2–3 天基础设施）。
- 没有 ImGui docking 自带的拖动停靠、标签堆叠、浮动窗口（这些本来也不是 Blender 核心语义，列为非目标）。
- 需要把旧的「独立窗口面板」全部改成「矩形内绘制」（工作量在 §9 已计入，与方案 B 基本相同）。

### 3.3 方案 B：Dear ImGui docking 分支

**做法**

- 把 `external/imgui` 换成 ImGui docking 分支（同 1.90.9 线的 docking tag/分支；具体 tag 以 upstream 为准），用 `DockSpace` + `DockBuilder` / 拖放停靠 + `ImGuiWindowFlags_*`；每个编辑器是一个可停靠窗口，隐藏标题栏或保留 tab；工作区用 `DockBuilder` 生成布局。
- 顶栏/状态栏/视口 chrome（工具条、gizmo、N 侧栏）仍然全部自研；F3/右键菜单/主题也自研。

**优点**

- 原生支持停靠、标签页、拖动重排、分隔条、多窗口、布局保存 ini；布局基础设施少写约 1–2 天。
- 社区成熟、行为久经测试。

**缺点 / 风险**

- **需要改工程/CI**：`external/imgui` 要换分支；`.github/workflows/build.yml` 的 `IMGUI_VERSION: v1.90.9` 固定为当前非 docking tag（且当前是冻结项，需要用户明确授权才能改）；`CMakeLists.txt` / README / 本地 clone 指引都要同步改。
- **交互语义偏差**：docking 是「窗口停靠 + tab 堆叠」，天然倾向 IDE 布局；想做成 Blender 那样「每块区域固定一个编辑器、无 tab、角落拆」需要额外压制 tab/标题栏，反而增加定制成本。
- **样式统一难**：docking 的 tab bar、浮动窗口、拖放预览绘制都按 ImGui 默认风格走，要全部改成 Blender 风需要大量 `Col_`/`StyleVar` 覆盖与自绘。
- **焦点/输入路由复杂**：浮动窗口与主窗口的 `WantCapture*` 状态更多；与本项目 `input.cpp` 冻结、ImGui IO 路由方案叠加时测试面更大。
- **Web**：docking 在 Emscripten 下理论上可编，但冻结的 Web 线无法提前验证。

### 3.4 对照表

| 维度 | 方案 A：自研 AreaLayout（非 docking） | 方案 B：ImGui docking 分支 |
|---|---|---|
| Blender 还原度 | **高**（单编辑器区域、角落拆分/合并） | 中（IDE 式 tab 停靠，需压制 tab 栏） |
| 依赖 / 构建 / CI 变更 | **无**（继续 `v1.90.9`） | 需换 `external/imgui` 并改 `build.yml`（冻结项）+ 文档 |
| 需自研布局代码 | ~2–3 天（树、分隔条、拆分/合并） | ~1 天（配置 DockBuilder，仍需区域类型/工作区封装） |
| 焦点与输入可控性 | **高**（全部自管，纯逻辑可测） | 中（docking 内部状态多） |
| 样式统一（Blender 风） | **高** | 中低（tab/拖放预览需覆盖） |
| 拆分/合并手势 | 自己实现（菜单 + 可选角落拖动） | 原生拖放停靠/合并 |
| 浮动窗口/多窗口 | 不支持（非目标） | 支持（非目标但白送） |
| 风险 | 前期布局 bug（有单测 + 早原型兜底） | CI/构建依赖 + 冻结文件授权 + 样式割裂 |
| 粗估工作量 | 15–20 天（基准） | 14–19 天（省布局基建、增集成/样式） |

**推荐：方案 A**。理由：本项目的核心诉求是 Blender 的「工作台感」而不是 IDE 停靠；方案 A 既更贴近语义，又不触碰冻结的 CI 与依赖；工作量差距不足 1–2 天，且其中大部分（主题、编辑器迁移、视口 chrome）两方案相同。

---

## 4. 技术架构与关键改造

### 4.1 分层与文件

保持四层单向：`main → {render, ui} → app → orbital`；`app/layout.*` 纯逻辑不碰 ImGui/GL。

| 状态 | 文件 | 职责 |
|---|---|---|
| 新增 | `src/app/layout.{h,cpp}` | `EditorType`、`AreaNode`、`WorkspaceLayout`、拆分/合并/比例/clamp/`computeRects`；不碰 ImGui |
| 新增 | `src/app/camera` 扩展（`camera.h` 或新 `app/camera_control.*`） | 相机环绕/平移/缩放的纯函数（中文注释；不含 GL） |
| 新增 | `src/ui/workspace_model.{h,cpp}` | 工作区预置布局（Atom / Periodic / Energy / Crystal / Edit）与 `WorkspaceState` |
| 新增 | `src/ui/workspace_host.{h,cpp}` | 绘制顶栏、区域树、分隔条、底状态栏；命中/拖动/拆分/合并/编辑器切换；调用各编辑器绘制函数 |
| 新增 | `src/ui/editors_*` 或 `src/ui/properties_editor.*`、`outliner.*`、`output_editor.*`、`viewport_ui.*`、`top_bar.*`、`status_bar.*`、`tool_shelf.*`、`viewport_gizmo.*`、`search_popup.*`、`context_menu.*` | Blender 式各 UI 部件 |
| 新增 | `src/ui/icons.{h,cpp}` | 16×16 `ImDrawList` 矢量图标（编辑器类型、工具、菜单、Gizmo）；不引入外部图片 |
| 改造 | `src/ui/theme.{h,cpp}` | 石墨灰 Blender 风色板 + 控件尺寸 + `applyTheme()`；保留 `drawModeBlock` 可删/改为状态块 |
| 改造 | `src/ui/command_line.{h,cpp}` | 升级为 F3 搜索输入与候选弹层（保留历史/补全逻辑）；`:` 命令条共用输入缓冲 |
| 改造 | `src/ui/shell_actions.{h,cpp}` → 建议更名 `ui/actions.*` | 动作落点从 `panelOrder` 改为工作区/编辑器操作（见 §7） |
| 改造 | `ui/control_panel.*` | 拆出 Properties 各分组、标签绘制（视口叠加）、图例/键位说明 → Help/Preferences；原 `drawControlPanel` 可先保留过渡 |
| 改造 | `ui/orbital_panel.*`、`ui/cloud_panel.*` | 从「折叠区」改为被 Properties 调用的分组函数，复用现有状态与控件 |
| 改造 | `ui/periodic_table.*`、`ui/energy_diagram.*`、`ui/atom_view_2d.*`、`ui/molecules_panel.*` | 从独立窗口改为「在给定 rect 内绘制」的编辑器；逻辑与数据不变 |
| 改造 | `ui/startup.*` | 改成可选 Splash 或退役（待确认） |
| 改造 | `ui/shell.*` | 拆除/并入 `workspace_host.*`；`main.cpp` 只调 `ui::drawWorkspace()`（仍保持 ≤ 220 行目标） |
| 改造 | `src/app/app_state.h` | `ShellState` → `WorkspaceState`（当前工作区、布局树、活动区域、F3/命令条状态、Splash 标志）；`UiState` 增视口矩形/标签等运行参数；`g_pan` 等相机字段 |
| 改造 | `src/render/renderer.cpp`、`src/app/camera.h`、`src/app/scene.*`、`src/picking.h` 使用点 | 视口矩形渲染（`glViewport`/`glScissor`）+ 相机 aspect/拾取坐标按矩形 |
| 新增 | `src/app/selection.{h,cpp}`（或复刻 `doPick` 到纯逻辑） | 供 UI 点击选择调用；**不改冻结的 `src/app/input.cpp`** |
| 保留 | `src/app/command.*`、`command_table.cpp`、`src/app/mode.*` | 命令表/解析/补全/Help 文本；Mode 保留给 Edit / 模态操作（见 §7） |

### 4.2 3D 视口从「整窗背景」改为「区域渲染」

现状：`renderer.cpp` 整帧占满窗口，UI 用前景 DrawList 盖在上面；`camera::projection()` 用 `g_winW/g_winH`；`picking` 用整窗尺寸。Blender 式布局下 3D 场景只应出现在 3D Viewport 区域：

- 布局在渲染前确定：每帧先由 `workspace_host` 计算布局（或 `main` 调纯逻辑取 `viewRect`），把 3D 视口矩形（UI 坐标 → GL 坐标，含 HiDPI 逻辑/物理像素换算）传给渲染层。
- `renderer.cpp`：清整窗为 UI 窗口底色（或让 ImGui 覆盖）→ `glEnable(GL_SCISSOR_TEST)` + `glViewport/glScissor` 限定到视口矩形 → 清背景色 + 渲染场景 → 恢复视口与 scissor。
- 相机投影宽高比用 `rect.w / rect.h`；拾取射线、原子屏幕标签都用**视口局部坐标**；点击仅当鼠标在视口矩形内才触发。
- 多个 3D 视口：v1 约束为至多一个 `View3D` 区域（拆分/切换编辑器时若已有 3D 视口，新区域默认不给 3D 或提示「only one 3D Viewport」）；后续若要双视口再扩展每区域相机。
- 2D Schematic、周期表、能级图都是 ImGui 绘制，天然限制在各自区域子窗口内。

### 4.3 输入路由（不碰冻结的 `src/app/input.cpp`）

背景：`src/app/input.cpp` 带有冻结的 Web 相关未提交改动（当前约定不提交/不修改）；旧回调里已有左键拖拽旋转、左键点选、滚轮缩放和快捷键。D45 已通过 `WantCaptureKeyboard/Mouse` 在 ImGui 侧接管。新 UI 延续这个原则：

- **视口鼠标交互在 UI 层用 ImGui IO 实现**：鼠标在 3D 视口矩形内时，用 `ImGui::IsMouseDragging(Middle)` / `io.KeyShift` / `io.MouseWheel` 做环绕/平移/缩放；左键点选用新 `app::selection` 的纯逻辑（复用 `picking` 与 `camera`）并传入视口矩形；右键打开上下文菜单（`BeginPopupContextItem` 或自绘弹窗）。
- 这样旧 `input.cpp` 回调因 ImGui 捕获鼠标而不再抢事件；同时完全不改该文件（避免把冻结 Web 改动带进提交）。拖放文件仍由旧回调处理（拖到窗口任何位置都加载），不受影响。
- 键盘：延续 D45 做法，在 UI 层消费 ImGui 按键（F3、T、N、Ctrl+O 仍由旧回调优先处理、P/L/V/A/I/... 视情况保留为工作区/显示快捷键）；旧 `key_callback` 在 `WantCaptureKeyboard` 时自动让路。
- 相机状态扩展：`g_panX/g_panY`（或 `g_cameraTarget`，沿相机右/上方向偏移）加入 `app_state.h` 与 `app/camera.h`；`position()/viewAt()/picking/labels` 统一读同一目标点，保证所见即所点。

### 4.4 新 CTest 组与纯逻辑边界

- `layout`（`tests/test_layout.cpp`，链 `app/layout.cpp`）：树拆分/合并/关闭、比例 clamp、最小尺寸、`computeRects` 覆盖全区域且不重叠（随机窗口尺寸）、`hitArea`、工作区预置树合法性（无重复 areaId、至少一个叶子）。
- 现有 `command`（675）/ `mode`（18）随动作扩展同步更新（如命令动作从 `OpenPanel` 改为 `OpenEditor`/`SetWorkspace` 时改断言，保持覆盖）。
- 数据层 3 组与 30 条 `--dump*` 逐字回归作为红线不动。

---

## 5. 工作区与交互细节

### 5.1 预置工作区（1440×900 基准，按比例 + clamp）

| 工作区 | 布局（左→右 / 上→下） | 用途 |
|---|---|---|
| `Atom`（默认） | 左 3D Viewport（含工具条 + N 侧栏）≈ 68% 宽；右侧列：Outliner（上 30%）+ Properties（下 70%；默认选 `Atom` 属性页） | 原子 / 离子 / 3D 主工作台 |
| `Periodic` | 左 Periodic Table ≈ 62% 宽；右侧 Properties（`Atom` 页，显示选中元素属性）≈ 38% | 查表与元素详情 |
| `Energy` | 左 Energy Levels ≈ 55%；右上 3D Viewport（预览，给激发闪光）≈ 45% 高；右下 Properties（`Orbital` 页） | 能级 / 轨道 / 跃迁 |
| `Crystal` | 左 3D Viewport ≈ 68%；右侧 Outliner + Properties（`Crystal` 页） | 离子晶体 |
| `Edit`（阶段 G） | 左 3D Viewport + 工具条；右 Properties（`Editor` 页）+ Outliner | 分子编辑（预留） |

- 顶栏左侧工作区标签顺序即上表；窗口窄于约 900 px 时允许区域压缩，但保持最小可读尺寸（编辑器最小约 160×120，超出则收起低优先级区域/显示折叠按钮）。
- 切换工作区不清空状态（`g_atom` / `g_app` / 选中 / 相机/视图不变）；只改布局树与活动编辑器。
- `P` / `L` 快捷键：从旧「开周期表/能级图窗口」改为切换到 `Periodic` / `Energy` 工作区（或若当前区域是空白/选中区域，则把该区域切编辑器；具体映射待定，见 §11）。

### 5.2 顶栏（28 px）

- 左：`Atomotheca` 应用菜单（下拉）：
  - `File`：Open...（Ctrl+O）、Reload、Recent（最近 5 个，会话内）、Quit（Ctrl+Q / `:q`）
  - `Edit`：（阶段 G 起 Undo / Redo；当前置灰占位或省略）
  - `View`：工作区布局重置、Toggle Fullscreen?（暂不做）、Overlays 子菜单、Frame All、Front/Right/Top
  - `Window`：Workspaces（Atom / Periodic / Energy / Crystal / Edit...）、Panels?（打开独立面板的替代：Split Area with...）
  - `Help`：About、Keyboard & Mouse、Command List（帮助面板）
- 中/右：工作区标签（当前高亮）；右端：当前文件名（或 `Startup`）、版本号。
- 所有菜单项由 `CommandRegistry` 生成/调用同一动作，避免出现「菜单能点但命令行没有」的分叉。

### 5.3 3D Viewport

- 头部（24 px）：编辑器类型下拉（小立方体图标 + `3D Viewport`）、`View` 菜单、`Select` 菜单、着色/显示下拉（Ball-and-Stick / Space-Filling）、Overlays 弹出（Labels: All / Selected / Off；Axes/Gizmo 开关；Grid 可选）、快捷图标（原子模型 / 离子晶体显隐）。
- 左工具条（`T`，约 36 px 宽，竖排图标 + 悬停提示）：Select（默认）、Orbit、Pan、Zoom、Measure。
  - v1 工具的实际含义：Select 点选；Orbit/Pan/Zoom 分别是 MMB 导航的显式等价物（LMB 拖动执行对应操作）；Measure 只在已选原子时显示键长/键角读数提示，或直接依赖 Properties > Molecule。**不放假工具**；若某个工具不增加能力就只做图标高亮/键位提示。
- 右 N 侧栏（`N`，默认折叠，宽约 220 px）：当前选中原子 / 当前元素摘要（符号、Z、电荷、电子排布、壳层）、View 快捷设置（标签、自动旋转）。详细项仍在 Properties。
- 导航 gizmo（右上角小圆球/三轴）：X/Y/Z 轴点击 → 右/顶/前视图（设置 yaw/pitch）；拖动旋转视角（可选）；显示当前视角朝向。
- 底部叠加/状态由全局状态栏提示当前鼠标动作（`LMB Select | MMB Orbit | Shift+MMB Pan | Wheel Zoom | RMB Context | F3 Search`）。
- 右键上下文菜单（视口内）：Copy Info?（不做）、Labels 子菜单、Ball/Stick ↔ Space-filling、Reset View、Frame All、Show Orbital / Cloud / Crystal / Atom Model 开关。
- 视角重置：初始 yaw/pitch 已有（0.6, 0.4）；View 菜单提供 Front/Right/Top/Perspective-default；`Home` = Frame All（按 `g_app.molR` 重新 `camera::fitToRadius` 并重置 pan）；`Numpad .` 或菜单 Frame Selected（按选中原子包围球）。

### 5.4 Outliner

- 树结构：`Scene` → `Molecule`（文件名/示例名；选中显示属性）、`Atom model`（核 / 壳层 / 电子子项或一行 + 子开关）、`Ionic crystal`（名称/重复次数）、`Orbital shape`、`Electron cloud`、`Labels`、`2D Schematic`。
- 行为：点击行切换 Properties 对应页或选中对象；行右侧眼睛图标切换可见性（调用统一入口，如 `setAtomModelVisible` / `setIonicVisible`）；选中原子时可在 `Molecule` 下或底部展开显示选中原子列表（C1, C2...）与 Clear selection 按钮（可用搜索框/过滤框，可选）。
- 空状态（无分子/无数据）：显示 `No molecule loaded` / 对应条目隐藏或灰显。

### 5.5 Properties（右侧属性编辑器）

- 顶部上下文标签（带自绘小图标）：`View`、`Atom`、`Orbital`、`Cloud`、`Crystal`、`Molecule`（`Editor` 在阶段 G 加）。
- `View`：Display（Ball-and-Stick / Space-Filling、半径/填充系数）、Labels（选中 / 全部）、Animation（Auto rotate / Speed）、Lighting（Ambient / Specular / Shininess / Fill / Reset）、Background（颜色 / Reset）、Legend（可折叠）。
- `Atom`：元素摘要（符号 / Z / 名称 / 分区 / 电子排布 / 壳层）、电荷控制（加减电子、氧化态按钮跳转/或复用现有）、离子半径、3D 模型开关与核/壳层开关。
- `Orbital`：显隐、亚层下拉、形状下拉、alpha、隐藏分子；f 形状提示 `f shape not implemented yet` 保留。
- `Cloud`：显隐、n、角动量、点数、点径、透明度、重采样、⟨r⟩ / r98、隐藏分子。
- `Crystal`：显隐、晶体选择（当前 NaCl）、Repeat 1..3、离子半径比例。
- `Molecule`：文件信息、Atoms/Bonds/Radius、Selection（选中原子位置、邻居、键长、键角、Clear selection）、Open / Reload 按钮。
- 支持 Blender 式面板分组（`CollapsingHeader` 带三角箭头、小字号标题、紧凑行距），所有数值控件用主题样式统一。

### 5.6 其他编辑器与行为

- **Periodic Table / Energy Levels**：保留现有绘制逻辑与内部状态（`g_periodic` / `g_energy`），只改外层：从 `ImGui::Begin("Periodic Table")` 改为 `drawPeriodicTableEditor(rect, ...)`；周期表详情区在编辑器内仍可用；`g_periodic.visible` / `g_energy.visible` 逐渐退役（由布局/工作区决定编辑器是否存在），旧命令 `:table` / `:levels` 改为切换到对应工作区并聚焦/打开对应编辑器。
- **2D Schematic**：`drawAtomView2D` 改为在 rect 内绘制（当前按窗口尺寸绘制，需参数化宽高/偏移）；`V` 在 Atom 工作区的中心区域在 `View3D` 与 `Schematic2D` 间切换。
- **Library（Molecules）**：沿用 `MoleculesPanelState` 的扫描与加载；在区域里显示列表 + Open + New（阶段 G 占位文案）。
- **Output**：环形缓冲保留最近若干条消息（命令回显、错误 `E:`、`:dump*` 文本）；`Output` 编辑器等宽文本、可滚动、可清空（右键或按钮）；`:dump*` 成功后自动切到/打开 Output（若当前工作区没有 Output，则在底部拆分或切工作区，行为见 §11 可确认）。
- **Preferences**：先用弹窗或编辑器承载 `:set` 的键值（如 `theme`、`show tips`、`auto rotate` 不必须重复）；v1 只做最基本的设置（主题/UI 缩放或字体开关若引入字体），具体项随 D48 保留。
- **Help**：Help 菜单可打开只读帮助面板/弹窗，列命令表（`CommandRegistry::helpText()`）与键位；不再有独立 Help 面板占位报错 `available from day 48`。
- **单一 3D 视口限制**：拆分出多个区域时，编辑器类型下拉里若当前工作区/布局已有一个 `View3D`，则 `3D Viewport` 选项灰显或选择后提示并拒绝（保持结构简单，后续要支持多视口再扩展每区域相机）。

### 5.7 鼠标 / 键盘总表（默认 Blender 风格）

| 场景 | 输入 | 动作 |
|---|---|---|
| 全局 | `F3` | 打开/关闭操作搜索（命令表；输入过滤；↑↓ 选择；Enter 执行；Esc 关闭） |
| 全局 | `:` | 打开底部快捷命令条（可选，默认隐藏；Enter 执行；Esc 关闭；历史/补全沿用 `command_line`） |
| 全局 | `T` / `N` | 折叠左侧工具条 / 右侧 N 侧栏（仅 3D 视口激活时） |
| 全局 | `Ctrl+O` | Open 文件对话框（沿用现有 input.cpp 优先处理） |
| 全局 | `P` / `L` | 切到 `Periodic` / `Energy` 工作区（原快捷键语义迁移，最终待确认） |
| 全局 | `V` | Atom 工作区中心区域 3D ↔ 2D Schematic |
| 全局 | `F1` 或 `Help` 菜单 | 帮助 |
| 全局 | `Esc` | 逐层关闭：弹窗/F3/右键菜单 → 模态工具 → 清除选择；不再退出程序 |
| 全局 | `Ctrl+Q` / `:q` | 退出（`:q` 保留命令语义） |
| 3D 视口 | 中键拖动 | 环绕（orbit） |
| 3D 视口 | `Shift` + 中键拖动 | 平移（pan，新增相机目标偏移） |
| 3D 视口 | 滚轮 | 缩放（复用 `g_radius` clamp） |
| 3D 视口 | 左键单击 | 选择原子；`Shift`+左键多选（沿用现有语义） |
| 3D 视口 | 右键 | 上下文菜单 |
| 3D 视口 | `Home` / `Numpad .` | Frame All / Frame Selection |
| 3D 视口 | 鼠标移到 gizmo 轴并单击 | 前 / 右 / 顶视图切换 |
| 任意区域 | 拖动区域间分隔条 | 调整比例（clamp） |
| 任意区域头部 | 右键菜单 | Split Horizontal / Split Vertical / Join / Close / Change Editor Type |
| 任意区域头部 | 点击编辑器类型图标 | 编辑器类型下拉 |

> 现有的 `Space` 切球棍/空间填充、`A` 原子模型、`I` 离子晶体、`O`/`C` 轨道/电子云、`N`/`E`、`=`/`-` 电荷等旧键位：不在 Blender 默认键位表里，但可作为兼容快捷键继续生效或放到菜单/搜索中（不冲突即可）；最终保留清单在确认后写入计划（见 §11）。

---

## 6. 命令系统、F3 搜索与复用 D43–D45

### 6.1 保留什么

- `app/command.{h,cpp}` + `command_table.cpp`：**唯一命令表**继续作为单一事实来源；`CommandRegistry::execute` 解析；`complete` 补全；`helpText` 生成帮助。
- `ui/command_line.*`：输入缓冲、历史 100 条、Tab 补全、Ctrl+U/W、块光标等逻辑保留，升级为 F3 搜索弹层（或与 `:` 命令条共用）。
- `ui/shell_actions.*` 的「动作 → 状态副作用」模式保留；动作落点换成工作区/编辑器/属性。
- `app/mode.*`：`Mode{Startup, Normal, Command, Edit}` 精简为适合新 UI 的集合（例如保留 `Edit` 与模态工具/Command 条状态）；`decideEsc` 优先级按新层次重写（popup/search/context menu → modal tool → selection → none），`mode` 单测同步更新。

### 6.2 要改什么

- 动作扩展：`OpenPanel/CloseTop/CloseOthers/ShowSwitcher` 等旧面板动作改为或新增 `SetWorkspace`、`FocusEditor`、`OpenEditor`、`SplitArea` 等；`GoStartup` 改为 `ShowSplash` / `ResetLayout`；`SetOption` 接 Preferences；`Output` 写到 Output 编辑器缓冲。
- 命令表补充（具体清单在确认后写）：如 `:workspace <atom|periodic|energy|crystal>`、`:editor <type>`、`:split h|v`、`:layout reset`、`:prefs` 等；`open/reload/q/qa/version/charge/element/table/levels/orbital/cloud/crystal/molecules` 等保留语义并映射到新落点。
- `:help` / `:panels` 等 D45 占位：Help 用新帮助面板/弹窗；`panels` 概念取消或改为 `workspaces`/`editor`。
- D46 原计划：参数补全（元素符号、形状、面板/工作区、晶体、文件路径）、`:dump*` 命令、Output —— 全部保留，Output 浮层改成 Output 编辑器；`-dump*` CLI 逐字不变。
- 启动页动作/菜单：`applyStartupAction` 逻辑被菜单与命令表复用；若保留 Splash，其按钮同样调用命令表。

### 6.3 F3 搜索行为

- 弹窗位于顶部居中（类似 Blender 的 Search，宽约 `min(620, W-40)`）。
- 输入为空显示最近使用 / 常用分类；输入后按命令名、缩写、描述、分类过滤（前缀优先 + 简单子串/模糊评分即可，v1 不追求复杂模糊算法）；结果分组显示（File / View / Panel & Editor / Dump / Set / Edit / Crystal）。
- 键盘：↑↓ 选择，Enter 执行，Esc 关闭，Tab 若有参数则补全参数；鼠标可点选。执行后关闭并回显状态（成功消息进底栏，错误 `E:` 进底栏红字，输出进 Output 编辑器）。
- 参数补全（D46）在 F3 输入空格后进入参数位候选（与 `:` 命令条共用 `complete()`）。

---

## 7. 视觉主题（Blender 风石墨灰）

### 7.1 色板草案（UI 专用，不改 CPK / 周期表数据色）

| 用途 | 色值（草案） |
|---|---|
| 窗口外框 / 空区 | `#1D1D1D` |
| 顶栏 / 区域背景 | `#282828` / `#303030` |
| 面板 / 子面板背景 | `#272727` / `#333333` |
| 输入框 / 按钮 | `#545454` / hover `#656565` / 按下 `#4772B3` |
| 边框 / 分隔线 | `#131313` / `#1A1A1A` |
| 主文字 / 次要文字 / 禁用 | `#E6E6E6` / `#A0A0A0` / `#666666` |
| 强调蓝（选中/激活） | `#4772B3`（hover `#5B8AD1`） |
| 提示 / 警告 / 错误 / 成功 | `#FF8A3D` / `#E0A23B` / `#E5484D` / `#70B252` |
| 坐标轴 X / Y / Z | `#E05252` / `#7FB800` / `#4A90D9` |

- 具体色值可在实现时微调以通过对比度检查；文档、代码与 `ui/theme.h` 保持唯一来源。
- 目前 Vim 主题的琥珀 `:` 与青色强调可保留极小面积用于命令条/选中态，但不作为主视觉；整体以 Blender 蓝色为强调色。
- 保留阶段 F 的 `paper` 主题扩展位（只换 `ui/theme` 色板）。

### 7.2 图标与字体

- **图标**：`ui/icons.*`，用 `ImDrawList` 画 16×16 线性图标（`AddLine/AddRectFilled/AddCircle` 等），覆盖：编辑器类型（立方体/网格/能级/属性滑杆/树/书本/终端/编辑器/2D）、工具（箭头/手/放大镜/尺子）、可见性眼睛、折叠三角、加号/减号/关闭、菜单三点、Gizmo 轴。全部项目自绘，MIT 无外部素材；GT 周期表的矢量图标库在阶段 P 可复用同一风格。
- **字体**：ImGui 内置 ProggyClean 是位图风，和 Blender 观感差距较大。建议**引入一份小型 ASCII TTF**（如开源 OFL/Apache 的 Inter / DejaVu Sans / Droid Sans 等，取 ASCII 子集约 100–300 KB），随仓库或 build 打包；这需要用户确认（见 §11 Q4）。若不引入，则 v1 继续内置字体，仅靠控件样式还原布局与配色。
- 行高：区域头 24 px、顶栏 28 px、状态栏 24 px、属性行 22 px；`ui/theme.h` 统一定义常量，避免散布魔法数。

---

## 8. 工作量与排期影响（粗估，待确认后细化）

### 8.1 三波交付（建议）

| 波次 | 内容 | 粗估 | 可验收成果 |
|---|---|---|---|
| **W1 工作台骨架** | `app/layout.*` + `layout` 单测；顶栏 / 状态栏 / 区域树 host（分隔条、拆分/合并/切换编辑器、工作区切换）；Blender 风主题 + 基础图标；3D 视口矩形渲染（scissor/viewport）+ 相机 aspect/拾取坐标改造；旧面板先粗嵌入 → 新编辑器逐一迁移；冻结 `input.cpp` 无改动 | 6–8 天 | 可启动并看到 Atom / Periodic / Energy / Crystal 四工作区；区域可拆分/调比例/切换编辑器；3D 场景只在视口区域渲染；现有功能全部可达 |
| **W2 视口交互与编辑器完善** | 3D 视口头部/工具条/N 侧栏/导航 gizmo；MMB 环绕 / Shift+MMB 平移 / 滚轮 / LMB 拾取 / RMB 菜单；相机 pan 与视角预设/Frame All/Selected；Properties 各页（View/Atom/Orbital/Cloud/Crystal/Molecule）完整迁移；Outliner 树与眼睛开关；Library / 2D / Output 编辑器；F3 搜索 + 可选 `:` 命令条；D46 参数补全 / `:dump*` / Output；Help / Preferences | 5–7 天 | Blender 式鼠标操作完整；F3 可搜全部命令并执行；`:dump*` 输出进 Output；所有旧功能在新界面可完成 |
| **W3 工作区/拆分打磨与收尾** | 角落拖动拆分/合并手势、区域头部菜单完善、编辑器切换约束（单 3D 视口）、响应式（1280×720 / 1600×900 / 1920×1080 与小窗）、主题细节、图标补齐、快捷键表、状态栏提示、Help 文案、测试补齐、`30/30 --dump*` 回归、文档与原理/release notes | 4–6 天 | 全部验收项通过、0 warning、ctest（含 `layout`）全绿、视觉/交互清单验收、文档同步 |
| **合计** | | **15–21 天** | 相对原 D46–D49 的 4 天，阶段 E 净增约 11–17 天 |

> 估算前提：沿用当前「一天一个可验收增量」的节奏，AI 独立实现与验证，不含用户临时新增的非 UI 功能；若 W1 布局原型遇到 ImGui 子窗口焦点/裁剪的意外问题，可能 +1–2 天。方案 B 估计总差不超 ±1–2 天，不把它当工期理由。

### 8.2 阶段与版本影响（待用户定，不在本次重排）

- 阶段 E 名称/主题改为「Blender 式工作台」，收口仍 `1.0.0`；后续阶段 F（原子浏览增强，1.1.0）、P（GT 周期表，1.2.0）、G（分子编辑器，1.3.0）、H（晶体创建，1.4.0）、I（Web，`web-v1.5.0`）、最终 `2.0.0` 内容不变，整体顺延约 2–3 周。
- 版本选项：
  1. **保持 `0.7.0-alphaN` 预览线**（延续既有阶段 E 预览），按波次/W1 完成打 `0.7.0-alpha4`、W2 后 `alpha5`、W3 打磨后 `beta1/rc1`，最后 `1.0.0`；
  2. 因 UI 范式更换，另起 **`0.8.0-alphaN`** 作为 Blender 式 UI 预览线，收口 `1.0.0`；`0.7.0-alpha3`（D45）保留为 Vim Shell 的最后一个预览。
  - 倾向选项 2（清晰区分两套 UI 范式，避免 `0.7.0-alpha4` 与之前 Vim 预览混淆）；最终由用户定。
- 原 D46–D49 的每日任务将并入新 W1–W3，不在本次直接改 `dailyplan.md` / `milestone.md`；待用户确认方案（及 §11 的问题）后再重排。

---

## 9. 验证计划

### 9.1 自动化

- CTest：现有 5 组保持全绿（`element_data` 6457、`crystal_data` 48、`chemistry_data` 28170、`command` 675（随动作/命令表更新而调整断言）、`mode` 18（按新 Esc 优先级更新））+ 新增 `layout` 组（见 §4.4）。
- 30 条 `--dump*` 对基线（`build/regress/d41`）逐字节回归 30/30；`--dump-cache-stats` exit 0。
- 构建 0 warning；`<glad/glad.h>` 仍恰好 3 处（`main.cpp`、`shader.h`、`render/renderer.cpp`）；源码字符串非 ASCII 扫描 0；`main.cpp` 行数目标仍 ≤ 220。
- `app/layout.*` 不 include ImGui/GL；`ui/` 不碰 GL。

### 9.2 手工 / 截图验收清单（供用户自查）

- 启动后进入 `Atom` 工作区：顶栏菜单可开合、工作区标签可切换；3D 视口只占区域，不溢出到顶栏/侧栏。
- 区域：拖动分隔条改比例；右键区域头拆分水平/垂直、合并、关闭；切换编辑器类型；各工作区预置正确；窗口缩到 1000×650 不崩不乱。
- 3D 视口：MMB 环绕、Shift+MMB 平移、滚轮缩放、LMB 点选/SHIFT 多选、RMB 菜单；gizmo 点轴切前/右/顶视图；`Home`/Frame。
- 功能保全：周期表选元素/离子；能级图点击激发；轨道形状/电子云面板改参数后 3D 生效；晶体开关/repeat；2D Schematic 可显示；Library 可加载示例；Properties 各页控件与旧面板等价。
- F3：输入 `charge` / `orb` / `open` 可过滤并执行；`:` 命令条执行 `:charge +1`、`:dump Fe` 输出进 Output；`:q` 退出；错误 `E:` 红色显示。
- Esc 逐层：先关 F3/右键菜单 → 清除选择；不再直接退出。
- Web 构建不在本轮验证（冻结到阶段 I；方案 A 不新增依赖，预期兼容但延后验证）。

---

## 10. 风险与对策

| 风险 | 影响 | 对策 |
|---|---|---|
| ImGui 子窗口/图层焦点导致视口鼠标事件被抢或穿透 | 视口导航/拾取失效 | W1 先做最小原型验证「根窗口 + 区域子窗口 + 分隔条 + 视口输入」；输入用 ImGui IO 明确按鼠标所在矩形判定，不依赖旧回调 |
| 3D 场景从整窗改为区域渲染引入拾取/标签偏移 bug | 点选错位、标签飘移 | 视口矩形作为单一输入传给投影/拾取/标签；加几何探针测试（相机投影到屏幕像素与拾取反算一致性） |
| 旧面板直接塞进区域时样式/宽高硬编码 | 布局溢出/截断 | 统一改为「给定 rect + BeginChild」；旧窗口尺寸常量清理；编辑器内部滚动 |
| 范围膨胀（Blender 细节太多） | 工期失控 | 按 §1.2 非目标收口；W1–W3 每波有明确验收，不追 Blender 100% 还原 |
| 主题/字体/图标占太多时间 | 核心功能延期 | 先主题色板 + 20 个内联矢量图标（够用），字体先保持内置，等确认后再单独换；图标渐进补齐 |
| 冻结 `input.cpp` 不改导致旧键位残留/冲突 | 新旧键位同时触发 | UI 始终 `WantCaptureKeyboard`（除弹窗需文本输入时），旧回调自动让路；需要保留的旧键位在 UI 层用 ImGui `IsKeyPressed` 重绑；拖放仍走旧回调 |
| 方案 B 需改 `build.yml`（冻结）且 CI 依赖变化 | CI 红 / 违反约定 | 本文推荐 A；若选 B，先由用户授权改 `build.yml` 的 `IMGUI_VERSION` 与文档 clone 指引，并在 W1 首日先验证 CI/本地/Web 构建链 |
| 阶段顺延影响 1.0.0 预期 | 版本节奏变化 | 在确认后同步更新 `milestone/dailyplan/generalplan` 与版本线，保留「UI 完成即 1.0.0」原则 |

---

## 11. 需要你确认的问题（确认后我再重排逐日计划并改 main 文档）

| # | 问题 | 推荐默认 |
|---|---|---|
| Q1 | 布局实现选 **方案 A（自研 AreaLayout，非 docking，不动 `build.yml`）** 还是方案 B（ImGui docking 分支，需授权改 CI 固定版本）？ | **A** |
| Q2 | 启动画面：改成 Blender 式可选 **Splash**（版本/示例/Open/About，Esc/点击关闭），还是直接进 `Atom` 工作区无 Splash？原 Vim 启动页是否退役？ | 默认 `Atom` 工作区 + 可选 Splash（无文件参数时显示，可关） |
| Q3 | 命令行 `:` 是**保留为默认隐藏的快捷命令条**（`:` 呼出，F3 为主），还是完全取消只留 F3？ | 保留（可随时隐藏/关闭，命令表不变） |
| Q4 | 字体是否允许引入一份小型开源 ASCII TTF（约 100–300 KB，随仓库/构建）以接近 Blender 观感？ | 建议引入（需你同意）；否则沿用内置字体 |
| Q5 | 默认快捷键取舍：旧的 `Space`（球棍/空间填充）、`A`/`I`/`O`/`C`/`N`/`E`/`P`/`L`/`V`/`=`/`-` 是否继续作为兼容快捷键保留；`hjkl` 确认退场？ | 旧非冲突键位尽量保留为别名（写进帮助）；`hjkl` 不保留 |
| Q6 | 工作区清单：`Atom / Periodic / Energy / Crystal`（+阶段 G `Edit`）是否够用？是否需要 `Molecules` 单独工作区或更多？ | 这四个 + `Edit` 预留 |
| Q7 | 排期与版本：接受阶段 E 延长约 15–21 天、后续 F/P/G/H 顺延？预览版本用继续 `0.7.0-alphaN` 还是新起 `0.8.0-alphaN`？ | 接受顺延；建议 `0.8.0-alpha1` 起新预览线（或按你偏好） |

---

## 12. 与既有文档的关系

- 本文件是 **草案**：正式生效前，[plan-vim-ui.md](../vim-ui/plan-vim-ui.md) 仍是 D43–D45 的已执行历史；`devlog/dailyplan.md`、`milestone.md`、`generalplan.md`、`AGENTS.md`、`README.md` 暂不改。
- 用户确认本方案与 §11 问题后，下一步：
  1. 重写 `dailyplan.md` 阶段 E（D46 起改为 W1–W3 拆日）、更新 `milestone.md` / `generalplan.md` 的阶段 E 描述、版本线与进度快照；
  2. 更新 `devlog/atomotheca-ui-plans/README.md`（标注 Vim 计划部分被取代）与相关引用；
  3. 再按新计划开工（W1 首日先做 `app/layout.*` 与最小可视原型验证交互可行性）。

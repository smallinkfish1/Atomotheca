# Atomotheca Blender 式 UI 对照方案（草案）

> 日期：2026-12-31；**2027-01-01 按用户评审意见修订**（新增 §3.5 / §4.5 / §4.6 / §8.0 / §8.3 / §10.2 / §11 落点表；修订 §0.1、§1.2、§3.1、§4.1–4.2、§4.4、§5.6、§8.1、§9、§10、§11、§12）。
> 状态：**方案对照与影响分析，待确认**；本文件**不改**既有 `dailyplan.md` / `milestone.md` / `generalplan.md` 排期与版本计划，**不改代码**。
> 基线：`main` `1b2bae2`（D45 代码基线 `c86f5ac` + 本草案初版；`0.7.0-alpha3` 待用户打 tag），CTest 5/5。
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
| 布局实现（**2027-01-01 已确认**） | **方案 A：自研 `AreaLayout` 树，保持非 docking ImGui 1.90.9** | 语义贴近 Blender；零依赖/CI 变更；纯逻辑可单测；范围严格限定在 §3.5 的封闭清单，**不是通用 GUI 框架** |
| 备选 | **方案 B：Dear ImGui docking 分支** | 省去部分停靠代码，但更偏 IDE 式 tab 停靠；且会触碰 `build.yml` 中固定的 `IMGUI_VERSION: v1.90.9`（当前冻结项），需要额外授权 |
| 复用 D43–D45 | 命令表 / 解析 / 补全 / 动作层 / 主题工具 / 内容面板保留 | `app/command.*`、`command_table.cpp`、`ui/shell_actions.*`、`ui/theme.*`、周期表 / 能级图 / 2D 视图等 |
| 状态所有权 | **四层**：会话数据（现有 `g_*` 全局，本轮不新增、不全面重构）→ 工作区树 → 编辑器实例状态（按 `AreaId`）→ 瞬态交互状态 | 生命周期、拆分/合并/关闭/重复打开/工作区切换行为见 §4.5 |
| 退场 / 降级 | Vim 启动页、底部常驻命令行、`hjkl` 与 Normal 模式块、旧 `panelOrder` | 启动页改成可选 Blender 式 Splash；`: ` 命令行降级为默认隐藏的快捷命令条 |
| 粗估工作量 | **先 W0 原型验证（0.5–1 天，硬上限 1.5 天），再 W1–W3 约 13–19 天 + 缓冲，总计约 15–22 个开发日**（见 §8） | **W0 后重估，天数不是硬性承诺**；原 D46–D49 剩 4 天，阶段 E 需延长，后续 F/P/G/H 顺延 |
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
- v1 **策略上只允许一个 3D Viewport 区域**（编辑器类型下拉拒绝第二个），但布局模型与渲染接口不假设只有一个视口，未来放开不需要改树模型（见 §4.2 / §4.6）。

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

### 3.1 区域树数据模型（方案 A 采用；方案 B 对照保留）

自研树需要一份**纯逻辑**的布局模型（不碰 ImGui/GL，可无窗口单测），分两层：

```text
EditorType { View3D, Outliner, Properties, Periodic, Energy, Schematic2D, Library, Output, Preferences, Edit, None }

第 1 层（app/layout，纯值语义，可单测）:
  AreaNode:
    leaf:  areaId (uint32，会话内单调递增、永不复用), EditorType
    split: axis (Horizontal | Vertical), ratio (0.15..0.85), first, second
  AreaTree: root, activeAreaId

第 2 层（ui/workspace_model，运行态，归属 ui::WorkspaceState）:
  Workspace:  key, name, AreaTree tree, instances: map<AreaId, EditorInstanceState>
  WorkspaceState: workspaces[], activeWorkspaceIndex, nextAreaId, OutputLog(会话级), 瞬态字段
```

- 操作的**精确语义、边界条件与状态转移不变量**见 §4.5（状态所有权与生命周期）；**范围上限与不做清单**见 §3.5。
- 操作集合（封闭）：`split(areaId, axis, newType)`、`join(areaId)`（v1 仅兄弟叶子）、`close(areaId)`、`setEditorType(areaId, type)`、`setRatio(splitId, ratio)`、`computeRects(tree, clientRect)`（纯数学，输出每个叶子矩形、分隔条矩形与每块可用尺寸）、`hitTest(tree, rects, point)`、`resetWorkspace(ws)`。
- `EditorInstanceState` 是**纯数据**（不含 ImGui 类型），这样 `layout` 组的单测可以直接链 `ui/workspace_model` 的纯逻辑部分；各编辑器的 ImGui 瞬态（如文本输入缓冲、悬停）不进实例状态。
- 渲染层只负责把矩形变成 ImGui 宿主窗口/子窗口并画内容；测试直接测树、几何与实例状态同步（clamp、最小尺寸、拆分/合并/关闭结果）。**放 `src/app/layout.{h,cpp}`（不 include ImGui/GL）**，`tests/test_layout.cpp` 作为新 CTest 组 `layout`。

### 3.2 方案 A：自研 AreaLayout 树（非 docking ImGui 1.90.9）——已确认（2027-01-01）

**做法**

- 根窗口（全屏 `NoDecoration`）或若干顶层 `NoDecoration` 窗口按 `computeRects` 摆放：每个叶子一块内容区，顶端 24 px 头部（编辑器类型下拉按钮 + 编辑器自己的菜单/控件），四周 4 px 分隔条；顶栏 28 px、底状态栏 24 px 固定在根布局里。
- 拆分/合并：
  - 区域头部右键菜单：`Split Horizontal`、`Split Vertical`、`Join with Neighbor`、`Close Area`、`Change Editor Type`；
  - 区域角落热区拖动（Blender 手势）：**降级为 W3 可选/backlog**，成本 > 1 天即砍（§3.5）；菜单已覆盖全部能力。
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

- 需要自己实现分隔条拖动、拆分/合并、ID 与焦点管理（W0 先验证最小宿主原型，W1 完成；见 §8.0）。
- 没有 ImGui docking 自带的拖动停靠、标签堆叠、浮动窗口（这些本来也不是 Blender 核心语义，列为非目标）。
- 需要把旧的「独立窗口面板」全部改成「矩形内绘制」（工作量在 §8 已计入，与方案 B 基本相同）。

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
| 需自研布局代码 | W0 验证 + W1（树、分隔条、拆分/合并；见 §8.0） | ~1 天（配置 DockBuilder，仍需区域类型/工作区封装） |
| 焦点与输入可控性 | **高**（全部自管，纯逻辑可测） | 中（docking 内部状态多） |
| 样式统一（Blender 风） | **高** | 中低（tab/拖放预览需覆盖） |
| 拆分/合并手势 | 自己实现（菜单 + 可选角落拖动） | 原生拖放停靠/合并 |
| 浮动窗口/多窗口 | 不支持（非目标） | 支持（非目标但白送） |
| 风险 | 前期布局 bug（有单测 + 早原型兜底） | CI/构建依赖 + 冻结文件授权 + 样式割裂 |
| 粗估工作量 | 见 §8（W0 后重估；总计约 15–22 天，非承诺） | 仅对照；W0 失败改选时重估 |

**结论：选方案 A（2027-01-01 用户确认）**。理由：本项目的核心诉求是 Blender 的「工作台感」而不是 IDE 停靠；方案 A 既更贴近语义，又不触碰冻结的 CI 与依赖；两方案大部分工作（主题、编辑器迁移、视口 chrome）相同。

---

### 3.5 AreaLayout 的范围边界与复杂度控制（2027-01-01 修订，回应第 2 点）

用户评审第 2 点要求：自研 AreaLayout 只做 Atomotheca 实际需要的功能，不能演变成通用 GUI 框架。为此把「做什么 / 不做什么 / 多大算失控」写成封闭清单。

**v1 必须实现（封闭清单，超出即拒收）**

| 操作 | 语义 | 说明 |
|---|---|---|
| `split(areaId, axis, newType)` | 把叶子按水平/垂直切成两块：原区域保留 `areaId` 与实例状态（占 0.5 一侧），新叶子获得新 `AreaId` + 默认实例状态 | `newType` 由调用方给；UI 的 Split 菜单默认「同类型，若源是 `View3D` 则退化为 `Properties`」（v1 单视口策略，见 §4.6；模型本身允许同类型） |
| `join(areaId)` | 把当前区域与**同一父节点的兄弟叶子**合并：当前区域取代父节点（面积 = 两区 + 分隔条），兄弟叶子及其实例销毁 | **v1 只支持兄弟叶子**；兄弟是子树时菜单禁用（提示 `cannot join: neighbor is a group`）。跨层几何邻接查找留 backlog |
| `close(areaId)` | 删除叶子，父节点折叠为兄弟子树；销毁该实例状态 | 工作区只剩一个区域时拒绝（树不变）；允许关掉最后一个 `View3D`（之后无 3D 视口，仍可把某区域切换回 3D） |
| `setEditorType(areaId, type)` | 叶子换类型；销毁旧实例状态、建新默认实例 | 同类型为 no-op；违反 v1 策略（如第二个 `View3D`）由 host 拒绝，模型不禁止 |
| `setRatio(splitId, ratio)` | 记录比例并 clamp 到 `[0.15, 0.85]` | 像素最小尺寸在 `computeRects` 时叠加处理 |
| `computeRects(tree, clientRect)` | 纯函数：输出叶子矩形、分隔条矩形、每块可用尺寸 | 最小编辑器 160×120；容器不足时「先保最小、再按比例分配余量」确定性压缩；永不重叠、永不出界 |
| `hitTest(tree, rects, point)` | 返回命中的 `AreaId` / `SplitId` / 空 | 分隔条命中宽度 4 px（两侧各 2 px 容差） |
| `resetWorkspace(ws)` | 按预置重建树（旧 `AreaId` 全部作废，重新分配） | 顶栏 View 菜单/区域 Tab 右键可用 |

- 上限：**每个工作区最多 8 个区域、树深最多 6**；达到上限时 Split 菜单禁用（避免病态布局与测试爆炸）。
- 数据结构只用值语义容器（`std::vector` / `std::unique_ptr` 或索引数组），不存 ImGui 窗口指针、不存 GL 句柄。

**明确不做（v1 非目标，写进文档防止顺手实现）**

- 任意拖拽停靠、tab 堆叠、浮动窗口/拖出为独立窗口、多 OS 窗口。
- 区域拖动手势切换编辑器类型、拖放停靠预览、拆分动画。
- 布局持久化到磁盘、自定义工作区保存、布局 undo/redo（v1 只有「重置当前工作区」）。
- 自动均衡/吸附/网格对齐/按内容自动建议拆分方向。
- 通用停靠框架抽象（`DockNode`、`TabBar`、`DropTarget`、编辑器插件注册 API）；编辑器类型是固定枚举 + `ui/editor_registry` 静态表（§2.1 的 10 种），新增编辑器必须改代码，不做运行时插件。
- 角落拖动拆分/合并（Blender 手势）：菜单已覆盖全部能力，该手势降级为 W3 可选/backlog；若实现成本 > 1 天直接放弃。

**复杂度预算与熔断信号**

- `app/layout.{h,cpp}` 预算 **≤ 300 行（含注释）**，大致 10 个自由函数 + 2 个值类型；无模板元编程、无动态多态、无 RTTI。
- 熔断信号（出现任一即停下来砍需求、回归简单实现，而不是加抽象）：
  1. `layout.cpp` 超过约 350 行；
  2. `computeRects` 需要迭代/多次回退才能满足最小尺寸，或单测需要枚举几十种窗口尺寸才能稳定；
  3. 开始出现「为将来可能的多窗口/停靠」服务的通用 API；
  4. `workspace_host` 里出现与布局无关的业务逻辑（应进编辑器或 `actions`）。
- `workspace_host` 只做四件事：把 `computeRects` 的结果摆成 ImGui 窗口/子窗口、画区域头/分隔条并处理拖动与区域菜单、把输入分派给活动编辑器、调用 `editor_registry` 画当前编辑器；业务逻辑不写在这里（按职责拆成 `top_bar` / `status_bar` / `area_host` / `editors/*`，每文件目标 ≤ 300 行）。

---

## 4. 技术架构与关键改造

### 4.1 分层与文件

保持四层单向：`main → {render, ui} → app → orbital`；`app/layout.*` 纯逻辑不碰 ImGui/GL。

| 状态 | 文件 | 职责 |
|---|---|---|
| 新增 | `src/app/layout.{h,cpp}` | `EditorType`、`AreaNode`、`AreaTree`、`EditorInstanceState`（纯数据）、§3.5 封闭操作（split/join/close/setEditorType/setRatio/computeRects/hitTest/reset）+ 状态同步不变量；不碰 ImGui/GL |
| 新增 | `src/app/camera` 扩展（`camera.h` 或新 `app/camera_control.*`） | 相机环绕/平移/缩放的纯函数（中文注释；不含 GL） |
| 新增 | `src/ui/workspace_model.{h,cpp}` | 工作区预置布局（Atom / Periodic / Energy / Crystal / Edit）与 `WorkspaceState`（拥有 4 个 `Workspace`：树、`activeAreaId`、`instances` 映射、`nextAreaId`、会话级 `OutputLog`；替换 `g_shell`，见 §4.5） |
| 新增 | `src/ui/editor_registry.{h,cpp}` | `EditorType` 静态元数据表（显示名/图标/绘制函数/允许条件）；固定 10 种，不做插件注册 |
| 新增 | `src/ui/viewport_rect.h` | 逻辑 UI 矩形 → GL 帧缓冲像素矩形的纯函数换算（Y 翻转 + HiDPI scale），单测覆盖（§4.2） |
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
| 改造 | `src/app/app_state.h` | 删除 `ShellState` / `g_shell`，换成单个 `g_workspace`（`ui::WorkspaceState`）；**不再新增其他 `g_*` 全局**；`UiState` 增相机 pan 目标等会话字段；视口矩形是每帧局部结果（不落全局） |
| 改造 | `src/render/renderer.cpp`、`src/app/camera.h`、`src/app/scene.*`、`src/picking.h` 使用点 | 视口矩形渲染（`glViewport`/`glScissor`）+ 相机 aspect/拾取坐标按矩形 |
| 新增 | `src/app/selection.{h,cpp}`（或复刻 `doPick` 到纯逻辑） | 供 UI 点击选择调用；**不改冻结的 `src/app/input.cpp`** |
| 保留 | `src/app/command.*`、`command_table.cpp`、`src/app/mode.*` | 命令表/解析/补全/Help 文本；Mode 保留给 Edit / 模态操作（见 §7） |


> 状态所有权总原则（见 §4.5）：会话数据沿用现有 `g_*` 全局但**禁止新增**；工作区树与实例状态归 `WorkspaceState`；瞬态交互状态归 `workspace_host` 成员；`app/layout` 只含纯数据与纯函数。

### 4.2 3D 视口从「整窗背景」改为「区域渲染」

现状：`renderer.cpp` 整帧占满窗口（`render::init()` 用 `glfwGetFramebufferSize` 设 viewport，`drawScene()` 里 `glClearColor + glClear`），UI 用前景 DrawList 盖在上面；`camera::projection()` 直接读 `g_winW/g_winH`；`picking::makeRay()` 与 `worldToScreen()` 用整窗尺寸；冻结的 `input.cpp` 直接改相机并做拾取。Blender 式布局下 3D 场景只能出现在 `View3D` 区域里：

- **每帧顺序**（保持现有「UI 先跑、场景后画」的时序不变）：
  1. `ImGui::NewFrame()` → `ui::drawWorkspace(...)`：这一遍同时完成（a）按 `g_winW/g_winH` 计算当前工作区布局，（b）画顶栏/状态栏/各区域内容，（c）把当前所有 `View3D` 区域的逻辑矩形（0..N 个）写入本帧渲染请求列表。
  2. `main` 对每个视口矩形：逻辑矩形 → 帧缓冲像素矩形（见下），用该区域的相机姿态算 view / projection（`aspect = rect.w / rect.h`）。
  3. `render::drawView(viewportPx, view, projection)`（新增，内部沿用 `drawScene` 的三阶段顺序）：`glViewport` + `glScissor` 限定到矩形 → 清该矩形（背景色 + 深度）→ 不透明 → 点云 → 半透明 → 恢复整窗 viewport/scissor。
  4. 若本帧没有 `View3D` 区域：跳过场景绘制，整窗清成 UI 底色（`#1D1D1D`）避免残影/黑屏。
  5. `ImGui_ImplOpenGL3_RenderDrawData()` 最后执行（它自身会按 display size 设置 viewport；W0 需验证我们恢复的状态不会影响它）。
- **坐标换算（纯函数、可单测）**：UI 矩形是逻辑像素（左上原点），GL viewport/scissor 是帧缓冲像素（左下原点）：`fbX = x * sx`，`fbY = fbH - (y + h) * sy`，`fbW = w * sx`，`fbH_ = h * sy`，其中 `(sx, sy)` 来自 `glfwGetFramebufferSize / glfwGetWindowSize`（或 `io.DisplayFramebufferScale`）。写成 `ui/viewport_rect.h` 的纯函数，单测覆盖 scale=1 与 scale=2。
- **相机**：`camera::projection()` 增加 `aspect` 参数（旧无参版本可过渡期保留并标注「整窗用」），不再直接读 `g_winW/g_winH`。
- **拾取与标签**：`picking::makeRay()` 的 `screenX/Y` 改为**视口局部坐标**、`screenW/H` 改为**视口逻辑尺寸**；`worldToScreen` 返回视口局部位移，标签绘制时加回视口原点，并用 `PushClipRect(视口矩形)` 防止标签溢出到 Properties/Outliner（当前 `drawAtomLabels` 用前景 DrawList 整窗绘制、按 60 px 余量粗判，必须改）。新增 `app/selection.*` 承担「视口内点击 → 拾取 → 改选中集」，纯逻辑，供 UI 与单测共用；冻结的 `input.cpp` 不动。
- **未来多视口（回应第 3 点）**：模型与渲染接口从第一天就按「0..N 个 `View3D` 区域」设计：
  - `app/layout` **允许**出现多个 `View3D` 叶子（单测显式覆盖「同一工作区两片 View3D、各自 rect、关闭其一」）；
  - `render::drawView(rect, view, projection)` 接受矩形参数，`main` 只是循环调用列表；本帧渲染请求不是单个全局矩形；
  - `View3DInstanceState` 在实例状态里预留位置：v1 相机仍用会话级 `g_yaw/g_pitch/g_radius`，未来多视口时把相机字段放进实例结构并让 `main` 按实例取相机，不改布局模型与 `drawView` 签名（只需 host 放开限制 + 遍历）；
  - v1 的「只有一个 3D 视口」是 **UI 策略**，只在 `workspace_host` 的编辑器类型下拉/Split 默认类型里检查，**不写进 `app/layout` 的通用规则**（详见 §4.6）。

### 4.3 输入路由（不碰冻结的 `src/app/input.cpp`）

背景：`src/app/input.cpp` 带有冻结的 Web 相关未提交改动（当前约定不提交/不修改）；旧回调里已有左键拖拽旋转、左键点选、滚轮缩放和快捷键。D45 已通过 `WantCaptureKeyboard/Mouse` 在 ImGui 侧接管。新 UI 延续这个原则：

- **视口鼠标交互在 UI 层用 ImGui IO 实现**：鼠标在 3D 视口矩形内时，用 `ImGui::IsMouseDragging(Middle)` / `io.KeyShift` / `io.MouseWheel` 做环绕/平移/缩放；左键点选用新 `app::selection` 的纯逻辑（复用 `picking` 与 `camera`）并传入视口矩形；右键打开上下文菜单（`BeginPopupContextItem` 或自绘弹窗）。
- 这样旧 `input.cpp` 回调因 ImGui 捕获鼠标而不再抢事件；同时完全不改该文件（避免把冻结 Web 改动带进提交）。拖放文件仍由旧回调处理（拖到窗口任何位置都加载），不受影响。
- 键盘：延续 D45 做法，在 UI 层消费 ImGui 按键（F3、T、N、Ctrl+O 仍由旧回调优先处理、P/L/V/A/I/... 视情况保留为工作区/显示快捷键）；旧 `key_callback` 在 `WantCaptureKeyboard` 时自动让路。
- 相机状态扩展：`g_panX/g_panY`（或 `g_cameraTarget`，沿相机右/上方向偏移）加入 `app_state.h` 与 `app/camera.h`；`position()/viewAt()/picking/labels` 统一读同一目标点，保证所见即所点。

### 4.4 新 CTest 组与纯逻辑边界

- `layout`（`tests/test_layout.cpp`，链 `app/layout.cpp` + `ui/workspace_model.cpp` 纯逻辑部分，不碰 ImGui）：树拆分/合并（v1 仅兄弟叶子）/关闭、比例 clamp、最小尺寸、`computeRects` 覆盖全区域且不重叠（随机窗口尺寸）、`hitTest`、工作区预置树合法性（无重复 areaId、至少一个叶子）、§4.5 的实例状态同步不变量（split/close/join/setEditorType 后 `instances` 的 key 集合 == 叶子集合；切工作区往返状态不变；模型允许两个 `View3D` 叶子且 rect 正确），以及两块纯数学：逻辑矩形→帧缓冲像素换算（scale=1/2，Y 翻转）、`worldToScreen` ↔ `makeRay` 往返误差 < 1 px（§4.2）。
- 现有 `command`（675）/ `mode`（18）随动作扩展同步更新（如命令动作从 `OpenPanel` 改为 `OpenEditor`/`SetWorkspace` 时改断言，保持覆盖）。
- 数据层 3 组与 30 条 `--dump*` 逐字回归作为红线不动。

---

### 4.5 状态所有权与生命周期（2027-01-01 修订，回应第 1 点）

旧架构的现状：`app_state.h` 有 30+ 个 `inline` 全局（`g_atom` / `g_ui` / `g_orbital` / `g_cloud` / `g_selected` / `g_yaw` ...），模块之间直接读写。Blender 式 UI 会引入「工作区、区域、编辑器实例」这批有明确生命周期的对象，**不能继续把它们塞进同一堆全局**。本轮定四条边界：

| 层 | 内容 | 拥有者（唯一写入口） | 生命周期 | 切换工作区 / 拆分 / 关闭时 |
|---|---|---|---|---|
| **会话数据（Session）** | 元素库、当前分子、`g_atom`（当前元素/电荷）、`g_ui`（显示/光照/背景）、`g_ionic`、`g_orbital`、`g_cloud`、`g_selected`、相机 `g_yaw/g_pitch/g_radius`、`g_winW/g_winH` 等现有全局 | 现有 `app_state.h` 全局**保持不动**（本轮不做全面重构）；只能经 `actions` / 编辑器控件修改 | 进程 | **不变**（跨工作区共享） |
| **工作区状态（Workspace）** | 每个工作区的 `AreaTree`、`activeAreaId`、`instances` 映射；以及会话级 `OutputLog`（命令回显/`E:`/`:dump*` 的环形缓冲） | `ui::WorkspaceState`（`app_state.h` 里唯一的 `g_workspace`，替换 `g_shell`） | 进程（会话内记忆，不落盘） | 切换时不销毁、不重建；每个工作区各自保留布局修改与 `activeAreaId` |
| **编辑器实例状态（Instance）** | 某区域内编辑器自己的本地状态：Properties 当前页、Outliner 折叠、Output 滚动位置、Library 列表滚动等 | `Workspace::instances[AreaId]`，按 `AreaId` 索引；纯数据结构，不含 ImGui 类型 | 与对应区域共存亡 | 见下表 |
| **瞬态交互状态（Transient）** | 分隔条拖动中、区域菜单/F3/右键弹窗是否打开、悬停目标等 | `workspace_host` 成员变量（不进 `WorkspaceState` 持久结构） | 帧 / 操作 | 切换工作区、`Esc`、鼠标松开、窗口失焦时**清零** |

**关键规则（比表格更重要）**

1. **禁止新增全局**：新状态要么放 `WorkspaceState`（工作区/会话级），要么放 `instances[AreaId]`（实例级），要么作为 `workspace_host` 成员（瞬态）；**不再往 `app_state.h` 加 `g_*`**。`g_shell` / `ShellState` 随旧 Shell 退役被 `g_workspace` 替换（加一删一，全局总数不增）。
2. **领域状态共享、视图状态隔离**：同类编辑器的两个实例共享会话数据（选中的元素、标签开关、电荷……），但滚动位置、当前页签、折叠状态各自独立；一边改会话数据，另一边下一次绘制自然看到新值。
3. **`AreaId` 是唯一身份**：`WorkspaceState::nextAreaId` 单调递增、**永不复用**；关闭/合并后的 id 作废。ImGui ID 用 `PushID(workspaceIndex, areaId)`，不与已销毁状态残留混叠，也为将来布局持久化留稳定键。
4. **编辑器绘制函数无持久静态状态**：`editor_registry` 的绘制函数签名统一为 `draw(rect, EditorInstanceState&, ...)`；需要状态一律走实例参数或会话数据，不写 `static` 局部缓存。
5. **不持有外部资源**：布局与实例状态只存值/字符串/容器，不存 `ImGuiWindow*`、GL 句柄、`GLFWwindow*`；退出时随值析构，没有手动销毁顺序问题。

**操作 → 状态转移表（实现与单测共同遵守）**

| 操作 | `AreaId` | 实例状态 | `activeAreaId` | 说明 |
|---|---|---|---|---|
| `split(areaId, axis, newType)` | 原 id 保留；新叶新 id | 原实例保留；新叶建默认实例 | 不变（焦点留原区域） | 两区各占 0.5/0.5；源为 `View3D` 时 UI 传入的 `newType` 退化为 `Properties`（v1 策略，见 §4.6；模型本身允许同类型） |
| `join(areaId)`（与兄弟叶） | 当前保留；兄弟 id 销毁 | 当前实例保留；兄弟实例销毁 | 若指向被销毁兄弟 → 改为当前区域 | 当前区域取代父节点；兄弟是子树时拒绝（树不变） |
| `close(areaId)` | 移除该 id；父节点折叠为兄弟子树 | 销毁 | 若指向被关闭区域 → 取阅读顺序的前一个叶，否则后一个 | 最后一个区域拒绝关闭；允许关掉最后一个 `View3D`（之后跳过场景渲染） |
| `setEditorType(areaId, type)` | 不变 | 旧实例销毁，建新默认实例 | 不变 | 同类型为 no-op；违反单 `View3D` 策略由 host 拒绝 |
| `setRatio(splitId, r)` | 不变 | 不变 | 不变 | 只改比例数字（clamp） |
| 切换工作区 | 全工作区不变 | 不变 | 各工作区保留自己的 | 取消进行中的拖动/关闭弹窗；**不**清空选中/相机/会话数据 |
| `resetWorkspace` | 全部作废、重新分配 | 全部销毁重建 | 预置默认 | 仅当前工作区 |
| 退出 | — | 值析构 | — | 无显式清理 |

**拆分 / 关闭 / 重复打开 / 切换工作区的具体行为（直接回答评审问题）**

- **拆分**：原区域面积变小但身份与实例状态不变（滚动位置、属性页、输出文本都还在）；新区域是干净的新实例，不复制原区域状态（避免「两份输出」或「两个 Properties 抢同一页签状态」）。
- **关闭**：只销毁自己的实例状态，不影响其他区域；重新打开同类编辑器得到默认实例状态（Output 仍能看到历史，因为历史在会话级 `OutputLog`，滚动位置才是实例状态）。
- **重复打开同类编辑器**：除 `View3D`（v1 限 1 个，host 策略拒绝）外**允许**；各自独立实例状态、共享会话数据；Properties 的默认页签由会话里的「当前关注对象」决定，不同实例可翻到不同页签互不影响。
- **工作区切换**：O(1) 换活动索引；不销毁树、不触发编辑器重初始化；返回后布局修改与实例状态原样保留；每个工作区首次创建时用 §5.1 预置树。
- **窗口缩放**：不改树与实例状态，只重算 rect（`computeRects` + clamp）。

**可单测的不变量（`tests/test_layout.cpp`）**

1. 每个工作区叶子 `AreaId` 唯一；`instances` 的 key 集合与叶子集合始终一致（split/join/close/setEditorType 后断言）。
2. `activeAreaId` 始终指向存在的叶子。
3. 关闭最后一个区域被拒绝且树与实例不变；关闭非最后一个区域后，兄弟子树提升且叶子数 -1。
4. 同一工作区往返切换（改布局 → 切走 → 切回）后，树、`activeAreaId`、实例状态完全一致。
5. 布局模型允许同一工作区存在两个 `View3D` 叶子且 rect 不重叠；「只允许一个」由 host 策略函数测试。

### 4.6 单 3D 视口限制的位置与未来多视口（2027-01-01 修订，回应第 3 点）

- **v1 约束**：同一时刻只开放一个 `View3D` 区域。实现位置只在 `workspace_host`：
  - 编辑器类型下拉：若当前工作区已有 `View3D`，`3D Viewport` 选项灰显并附提示 `only one 3D Viewport`；
  - Split 菜单默认类型：源为 `View3D` 时新区域默认 `Properties`（命令 `:split` 同理）；
  - 现有 `View3D` 被关闭后限制自然解除。
- **模型 / 接口不为单视口让步（验收标准）**：
  1. `app/layout` 不含「最多一个 View3D」规则，单测显式构造两个 `View3D` 叶子并验证 rect/关闭/合并正确；
  2. `render::drawView(rectPx, view, projection)` 按矩形参数渲染，`main` 对列表循环调用（v1 列表长度为 0 或 1）；
  3. 每帧渲染请求是 `std::vector<ViewportRequest>`（rect + view/projection 或相机参数），不是单个全局矩形；
  4. `View3DInstanceState` 在实例状态里预留，未来多视口只加相机字段并让 host 放开限制 + 遍历，不改布局模型与渲染函数签名。
- **明确不承诺**：多视口性能（当前每视口 = 一次完整场景重绘）、多视口同步导航、跨视口拖动选择，留 backlog。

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
- **单一 3D 视口限制（v1 策略）**：见 §4.6 —— 编辑器类型下拉灰显 + Split 默认类型退化，仅存在于 `workspace_host`，不写进布局模型；重复打开其他编辑器类型的行为见 §4.5。
- **Output 历史与实例状态**：命令回显 / `E:` / `:dump*` 文本进会话级 `OutputLog`（`WorkspaceState` 持有，环形缓冲上限约 500 行）；Output 编辑器的滚动位置是实例状态。重新打开 Output 仍可见历史。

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

## 8. 工作量与排期影响（粗估，**W0 后重估；不是硬性承诺**）

> 2027-01-01 修订：按用户第 4、5、6 点，排期改为「W0 原型验证 → 决策门 → W1–W3」，并把「功能迁移优先于视觉打磨」写成硬顺序（§8.3）。下面的天数是**估算区间**，完成与否以验收清单为准，不按天数倒推牺牲质量。

### 8.0 W0 原型验证（开工前决策门，2027-01-01 增补）

用户第 4 点要求先做最小原型，验证风险最高的技术点。W0 **不是可交付 UI**：不进 Release 说明，不迁旧面板，不做主题/图标/字体；目标是拿到「方案 A + 区域渲染 + 输入路由」可行与否的证据。

**时间盒**：**0.5–1 个开发日；硬上限 1.5 天**。到硬上限仍未打通就停手，带着结论回来调整方案（候选：改用 per-area 顶层无装饰窗口宿主、砍掉拆分只保留固定工作区、或重新评估方案 B），由用户决定，不硬撑。

**W0 范围（最小）**

1. `app/layout.{h,cpp}` 最小组：叶子/切分树 + `split` / `close` / `setRatio` / `computeRects` / `hitTest`（`join` 留 W1）+ 3–5 条单测（新 CTest 组 `layout`）。
2. 最小 `workspace_host`：全屏宿主 + 28 px 顶栏 + 左 3D 视口矩形（约 60% 宽）+ 右占位区域（粗嵌旧控制面板或纯文本）+ 可拖分隔条 + 区域头右键 `Split Horizontal/Vertical`、`Close Area`。
3. 非全屏 3D 视口：`render::drawView(rectPx, view, projection)` 雏形（scissor + viewport + 现有三阶段）；矩形外清 UI 底色；`camera::projection(aspect)` 按矩形宽高比。
4. 视口输入：矩形内 MMB 拖动环绕、滚轮缩放、LMB 点选（局部坐标 `picking`）；矩形外这些操作不生效。
5. 焦点/输入：右侧放一个临时 `InputText`，聚焦输入时按键不触发全局快捷键；`Esc` 先退焦点/关弹窗、不退出。

**W0 验收单（6 个必须回答的问题）**

| # | 验证点 | 通过标准 | 记录 |
|---|---|---|---|
| 1 | ImGui 宿主方式 | 先试「单全屏 `NoDecoration` 主窗口 + 绝对定位 `BeginChild` 区域」，不行再试「每区域一个 `NoDeco` 顶层窗口」；选定一种并记录：区域裁剪正确、右键菜单/F3 弹窗在最上层、活动区域可明确判定 | 结论写入本文件附录或 `principles` |
| 2 | 裁剪与重绘 | 3D 只画在视口矩形内（缩窗到 500×350、拖动分隔条均不溢出、无残影）；ImGui 区域内容不越界；标签（若显示）被 `PushClipRect` 限制在视口内 | 目视 + 逻辑检查 |
| 3 | 输入路由 | 视口内 MMB/滚轮/LMB 生效、视口外无效；拖分隔条不触发拾取；`WantCaptureKeyboard` 与 **`WantCaptureMouse`** 能可靠压住冻结的 `input.cpp` 旧回调（键盘 D45 已验证，鼠标必须 W0 实测）；文本输入时快捷键不触发 | 若 `WantCaptureMouse` 压不住旧鼠标回调：记录并停下讨论（只能 UI 侧绕过或申请解冻 `input.cpp`，不擅自改） |
| 4 | GL 状态与 HiDPI | 逻辑矩形→帧缓冲像素换算（Y 翻转 + scale）纯函数单测（scale=1 / 2）；`drawView` 结束恢复整窗 viewport/scissor 后 ImGui 绘制不错位；resize、最小化恢复正确 | 单测 + 运行 |
| 5 | 相机比例 | 视口 500×350 与 300×700 时球保持正圆、不拉伸 | 目视（用户）+ 投影矩阵可单测 |
| 6 | 拾取坐标 | 视口四角/中心点击同一原子均命中；resize/改分隔条后仍正确；数学探针：`worldToScreen(原子中心)`（视口局部）→ `makeRay` 反算 → 命中/距离误差 < 1 px | 单测（纯逻辑）+ 目视 |

**W0 产出与决策门**

- 产出：最小原型代码（尽量直接落在 `app/layout.*` 与 `ui/workspace_host.*` 雏形上，不写一次性丢弃代码；允许 W1 重写）、6 项结论记录、已知问题清单。
- **通过** → 重估 W1–W3 并写入正式计划，进 W1；**不通过** → 带具体阻塞向用户报告并选替代方案，不擅自开新路。
- 验证边界：本环境无显示服务器，W0 的裁剪/鼠标/视觉效果 AI 不能自测；纯逻辑与数学单测由 AI 跑，W0 结束后请用户跑一次原型逐项确认（给清单）。

### 8.1 分阶段交付（基准估算，W0 后重估）

| 阶段 | 内容（按「功能迁移优先」排序） | 粗估 | 完成标准（验收为主） |
|---|---|---|---|
| **W0 原型** | 见 §8.0 | 0.5–1 天（硬上限 1.5） | 6 项验收单有结论；决策门通过 |
| **W1 工作台骨架 + 旧功能保底接入** | `app/layout.*`（含 join）+ `layout` 单测；`ui/workspace_model.*`（4 工作区 + `WorkspaceState` + 实例状态）；`workspace_host`（顶栏/状态栏/区域树/分隔条/拆分合并/切换编辑器）；`editor_registry`；3D 视口区域渲染（`drawView` + 相机 aspect + 局部拾取/标签裁剪）；旧面板**机械改造**成「给定 rect 内绘制」并粗嵌入四工作区（不做视觉精修） | 5–7 天 | 四工作区可切换；区域可拆分/合并/调比例/换类型；§2.2 旧功能在粗糙布局内**全部仍可操作**；30/30 `--dump*` 回归不变；0 warning、ctest 全绿 |
| **W2 功能完全迁移 + 视口交互** | 3D 视口头部/工具条/N 侧栏/导航 gizmo；MMB 环绕 / Shift+MMB 平移 / 滚轮 / LMB 拾取 / RMB 菜单；Properties 分页拆分（View/Atom/Orbital/Cloud/Crystal/Molecule）；Outliner（树 + 眼睛开关）；Library / 2D / Output 编辑器；F3 搜索 + 默认隐藏 `:` 命令条；D46 参数补全 / `:dump*` / Output；Help / Preferences；动作层从 `panelOrder` 改为工作区/编辑器动作；删除旧 Shell 面板绘制路径与旧 `panelOrder` | 5–7 天 | §2.2 功能保全清单逐项可验证；`command`/`mode` 单测按新动作更新并全绿；无旧实现双路径残留 |
| **W3 交互打磨与视觉收尾** | 拆分手势（角落拖动，可选/可砍）、响应式（1280×720 / 1600×900 / 1920×1080 / 小窗）、主题精修、图标补齐、字体（仅在 Q4 批准后）、快捷键总表、状态栏提示、Help 文案、测试补齐、文档/原理/release notes | 3–5 天 | 视觉与交互清单验收；文档同步；0 warning、ctest 全绿、30/30 回归 |
| **合计** | | **约 15–22 个开发日（中位数 ~17–18，含缓冲；W0 后重估）** | 相对原 D46–D49 的 4 天，阶段 E 净增约 11–18 天 |

- 估算**不确定性来源**：旧 UI 约 2400 行按顶层窗口写死（`control_panel.cpp` 549、`periodic_table.cpp` 548、`energy_diagram.cpp` 718 等），迁移是机械但量大的活；W0 若发现宿主/焦点有意外问题会改变 W1 方案；视觉打磨可无限膨胀（靠 §8.3 门禁封顶）。
- 估算**不含**：阶段 F/P/G/H 的功能内容、Web 解冻、用户新增的非 UI 需求、引入外部字体/图标的审批与获取时间、Windows 本地交叉编译验证（留给 CI）。
- 方案 B（docking）仅作对照，不再按它估工期；若 W0 失败改选 B，重新估算。

### 8.2 阶段与版本影响（待用户定，不在本次重排）

- 阶段 E 名称/主题改为「Blender 式工作台」，收口仍 `1.0.0`；后续阶段 F（原子浏览增强，1.1.0）、P（GT 周期表，1.2.0）、G（分子编辑器，1.3.0）、H（晶体创建，1.4.0）、I（Web，`web-v1.5.0`）、最终 `2.0.0` 内容不变，整体顺延约 2–3 周。
- 版本选项：
  1. **保持 `0.7.0-alphaN` 预览线**（延续既有阶段 E 预览），按波次/W1 完成打 `0.7.0-alpha4`、W2 后 `alpha5`、W3 打磨后 `beta1/rc1`，最后 `1.0.0`；
  2. 因 UI 范式更换，另起 **`0.8.0-alphaN`** 作为 Blender 式 UI 预览线，收口 `1.0.0`；`0.7.0-alpha3`（D45）保留为 Vim Shell 的最后一个预览。
  - 倾向选项 2（清晰区分两套 UI 范式，避免 `0.7.0-alpha4` 与之前 Vim 预览混淆）；最终由用户定。
- 原 D46–D49 的每日任务将并入新 W1–W3，不在本次直接改 `dailyplan.md` / `milestone.md`；待用户确认方案（及 §11 的问题）后再重排。

### 8.3 功能迁移优先于视觉打磨（硬顺序，2027-01-01 增补，回应第 6 点）

优先级从高到低，**前一层未完成不投入后一层**：

1. **功能保全**：§2.2 全部旧能力在新布局内可达、行为等价（含 30/30 `--dump*`、拾取、键长键角测量、周期表氧化态按钮、能级激发、轨道/云/晶体控件、2D 视图、示例库、打开/重载/拖放）。
2. **基础布局可用**：工作区切换、拆分/合并/关闭、分隔条调比例、窗口缩放 clamp。
3. **视口交互**：MMB/滚轮/LMB/RMB/F3、工具条/N 侧栏/gizmo。
4. **视觉打磨**：Blender 风化色板精修、自绘图标集、字体替换、间距/层次、过渡动画。
5. **可选手势**：角落拖动拆分/合并（菜单已覆盖能力，成本 > 1 天即砍/backlog）。

落地规则：

- **W1–W2 期间禁止投入**：自绘图标集（可用文字占位或极少量必要图标）、替换字体、主题精修、动效、角落拖动拆分。迁移期只用最小配色（区域底/文字/弱文字/选中蓝/错误红/成功绿 6 色）+ 内置字体。
- **每个编辑器迁移的完成定义（DoD）**：① 在给定 rect 内绘制（去掉顶层 `Begin("...")`，不读 `g_winW/g_winH` 决定自身尺寸）；② 旧控件/数值范围/提示/错误文案逐项保留；③ 状态归属正确（会话数据或实例状态，不新增全局）；④ 旧路径删除或替换，不长期双份并存；⑤ 有验证（单测或人工清单条目）。
- **机械改造优先**：先包成 `BeginChild` + rect 参数让旧面板能画能用，再逐项适配；**不借迁移之名重写面板内部逻辑**（内容重写属于阶段 F/P/G/H）。
- **门禁检查**：W2 结束门槛 = 功能保全清单全部打勾 + 旧 Shell 绘制路径删除；未过门槛不进 W3 视觉项。

---

## 9. 验证计划

### 9.1 自动化

- CTest：现有 5 组保持全绿（`element_data` 6457、`crystal_data` 48、`chemistry_data` 28170、`command` 675（随动作/命令表更新而调整断言）、`mode` 18（按新 Esc 优先级更新））+ 新增 `layout` 组（树操作 / 实例状态不变量 / `computeRects` / `hitTest` / 逻辑→帧缓冲矩形换算 / `worldToScreen` ↔ `makeRay` 往返一致性；见 §4.4、§4.5）。
- W0 验收单（§8.0 6 项）的结论记录随 W0 提交；纯逻辑/数学项有单测，GUI 项由用户实测确认并写明验证边界。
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
| ImGui 子窗口/图层焦点导致视口鼠标事件被抢或穿透 | 视口导航/拾取失效 | **W0（§8.0）先做最小原型**验证宿主窗口/区域子窗口/分隔条/视口输入/焦点；输入用 ImGui IO 按鼠标所在矩形判定，不依赖旧回调 |
| 3D 场景从整窗改为区域渲染引入拾取/标签偏移 bug | 点选错位、标签飘移 | 视口矩形作为单一输入传给投影/拾取/标签；加几何探针测试（相机投影到屏幕像素与拾取反算一致性） |
| 旧面板直接塞进区域时样式/宽高硬编码 | 布局溢出/截断 | 统一改为「给定 rect + BeginChild」；旧窗口尺寸常量清理；编辑器内部滚动 |
| 范围膨胀（Blender 细节太多） | 工期失控 | 按 §1.2 非目标收口；W1–W3 每波有明确验收，不追 Blender 100% 还原 |
| 主题/字体/图标占太多时间 | 核心功能延期 | §8.3 硬门禁：功能保全集未完成（W2 结束前）不做视觉打磨；W3 才做主题精修/图标/字体（仅 Q4 批准后），且限定最小图标集 |
| 冻结 `input.cpp` 不改导致旧键位残留/冲突 | 新旧键位同时触发 | UI 始终 `WantCaptureKeyboard`（除弹窗需文本输入时），旧回调自动让路；需要保留的旧键位在 UI 层用 ImGui `IsKeyPressed` 重绑；拖放仍走旧回调 |
| 方案 B 需改 `build.yml`（冻结）且 CI 依赖变化 | CI 红 / 违反约定 | 本文推荐 A；若选 B，先由用户授权改 `build.yml` 的 `IMGUI_VERSION` 与文档 clone 指引，并在 W1 首日先验证 CI/本地/Web 构建链 |
| 阶段顺延影响 1.0.0 预期 | 版本节奏变化 | 在确认后同步更新 `milestone/dailyplan/generalplan` 与版本线，保留「UI 完成即 1.0.0」原则 |

---

### 10.2 方案自身的工程风险与主动识别（2027-01-01 增补）

重读本方案后，以下是原草案没写透、需要主动防的风险：

| 风险 | 为什么会发生 | 对策 / 触发条件 |
|---|---|---|
| 自研布局逐渐长成通用 GUI 框架 | 「顺手支持拖拽/停靠/多窗口」的诱惑 | §3.5 封闭清单 + 行数预算与熔断信号；超出清单的需求先记 backlog 并与用户确认 |
| 迁移期新旧两套 UI 长期并存、状态分叉 | 旧 `shell.cpp` 面板绘制与新编辑器同时在代码里 | 每个编辑器 DoD 要求删除旧路径；W2 结束门槛删除旧 Shell 绘制路径；禁止两套并存式的长期修补 |
| 借 UI 重做之名重构全局状态 | 看到 `app_state.h` 30+ 全局会手痒 | 本轮**只禁新增、不全面重构**；`g_shell` 换 `g_workspace` 是唯一替换；全局收敛列为独立 backlog（与另一份评审信的原则一致） |
| 「单视口」假设写进模型/渲染接口 | 图省事把视口矩形做成全局、把「禁第二个 View3D」写进 layout | §4.6 验收：模型允许双 View3D 单测、渲染请求是列表、`drawView(rect,...)` 参数化 |
| 工作量大头是迁移而不是新写 | 旧面板约 2400 行按顶层窗口与窗口尺寸写死 | §8.3 机械改造优先、逐个编辑器 DoD；W0 后重估时把迁移量单列；不重写面板内部逻辑 |
| 冻结 `input.cpp` 的输入边界不可控 | 新 UI 依赖 `WantCaptureMouse` 压旧鼠标回调，从未实测过鼠标一侧 | W0 第 3 项专测；失败即停，不擅自改冻结文件；向用户要授权或换 UI 方案 |
| `renderer.cpp` 状态恢复不干净破坏 ImGui/其它批次 | scissor/viewport/depth/blend 状态在 `drawView` 前后要成对 | `drawView` 内严格保存/恢复；W0 第 4 项验证；以后新增渲染批次同样规则 |
| 工期估算乐观 / 被当作承诺 | 旧草案给出 15–21 天硬数字 | §8 改区间 + W0 决策门 + W0 后在正式计划里重估；完成以验收清单为准 |
| 文档先行、实现漂移，造成「虚假完成」 | 计划写得细，代码只做一半就标完成 | 每日 devlog 记录实际验证命令与输出；未跑 GUI 的项明确写「待用户自查」；W0/W1 每步对照验收单 |
| Windows/MSVC 告警与 ASCII 约束回退 | 新 UI 文件多、字符串多 | 延续既有约束：源码非 ASCII 扫描 0、MSVC `/W4`（CI windows job）0 warning；本机只验 Linux，Windows 交 CI |
| 用户待定项（Q2–Q8）未定就开工导致返工 | 启动页/命令行/字体/工作区清单还悬着 | 只做 Q1 已确认的方案 A 设计与 W0；W1 开工前把 Q2–Q8 定稿写进正式计划 |

---

## 11. 需要你确认的问题（确认后我再重排逐日计划并改 main 文档）

**2027-01-01 评审意见落点**

| 用户评审意见 | 落点 |
|---|---|
| 1 状态所有权与生命周期 | §4.5（四层状态、操作转移表、拆分/关闭/重复打开/工作区切换行为、可单测不变量） |
| 2 AreaLayout 复杂度范围 | §3.5（封闭清单、明确非目标、行数预算与熔断信号） |
| 3 单 View3D 但模型支持多视口 | §4.2 / §4.6（策略层限制 + 模型/渲染接口支持 0..N 视口） |
| 4 W0 原型验证 | §8.0（最小范围、6 项验收单、时间盒与决策门） |
| 5 工期重估、不作硬承诺 | §8.1（区间 + W0 后重估）+ §10.2 |
| 6 功能迁移优先于视觉打磨 | §8.3（硬顺序 + 门禁 + 编辑器 DoD） |

| # | 问题 | 推荐默认 / 状态 |
|---|---|---|
| Q1 | 布局实现选 **方案 A（自研 AreaLayout，非 docking，不动 `build.yml`）** 还是方案 B（ImGui docking 分支，需授权改 CI 固定版本）？ | **已确认：方案 A**（2027-01-01） |
| Q2 | 启动画面：改成 Blender 式可选 **Splash**（版本/示例/Open/About，Esc/点击关闭），还是直接进 `Atom` 工作区无 Splash？原 Vim 启动页是否退役？ | 默认 `Atom` 工作区 + 可选 Splash（无文件参数时显示，可关） |
| Q3 | 命令行 `:` 是**保留为默认隐藏的快捷命令条**（`:` 呼出，F3 为主），还是完全取消只留 F3？ | 保留 |
| Q4 | 字体是否允许引入一份小型开源 ASCII TTF（约 100–300 KB，随仓库/构建）以接近 Blender 观感？ | 建议引入（需你同意）；否则沿用内置字体；**排在 W3 视觉阶段** |
| Q5 | 默认快捷键取舍：旧的 `Space`（球棍/空间填充）、`A`/`I`/`O`/`C`/`N`/`E`/`P`/`L`/`V`/`=`/`-` 是否继续作为兼容快捷键保留；`hjkl` 确认退场？ | 旧非冲突键位尽量保留为别名（写进帮助）；`hjkl` 不保留 |
| Q6 | 工作区清单：`Atom / Periodic / Energy / Crystal`（+阶段 G `Edit`）是否够用？是否需要 `Molecules` 单独工作区或更多？ | 这四个 + `Edit` 预留 |
| Q7 | 排期与版本：接受阶段 E 延长（W0 后重估，基准约 15–22 天、**非承诺**）、后续 F/P/G/H 顺延？预览版本继续 `0.7.0-alphaN` 还是新起 `0.8.0-alphaN`？ | 接受顺延；版本线可在 W0 通过后再定（草案仍倾向 `0.8.0-alphaN`） |
| Q8 | 重复打开同类编辑器：除 `View3D`（v1 限 1 个）外允许同一工作区出现多个（独立实例状态、共享会话数据）？`join` v1 仅支持兄弟叶子？ | 允许重复；`join` 仅兄弟叶子（兄弟是子树时禁用并留 backlog） |

## 12. 与既有文档的关系

- 本文件是 **草案（2027-01-01 修订）**：正式生效前，[plan-vim-ui.md](../vim-ui/plan-vim-ui.md) 仍是 D43–D45 的已执行历史；`devlog/dailyplan.md`、`milestone.md`、`generalplan.md`、`AGENTS.md`、`README.md` **均不改**；本次修订**没有任何代码改动**，也不改正式版本计划。
- 下一步（按用户评审意见调整）：
  1. 你回复 §11 剩余问题（Q2–Q8；Q1 已确认方案 A）后，再把正式计划重排进 `dailyplan.md`（D46 起改为 W0 → W1–W3 拆日）、`milestone.md` / `generalplan.md`（阶段 E 描述、版本线、进度快照）；
  2. **先做 W0 原型验证（§8.0）**：0.5–1 天，过决策门后按 W0 结论重估 W1–W3 并开工；不通过则带结论回来一起改方案；
  3. W1 起按 §8.3 顺序走：功能迁移 → 视口交互 → 视觉打磨；每个编辑器按 DoD 验收并删旧路径。
- `devlog/atomotheca-ui-plans/README.md` 已同步修订说明。

---
doc: architecture-review
last_updated: 2027-01-01
baseline_commit: f7e3e70
version: 0.6.0
---

# ARCHITECTURE_REVIEW — 架构现状、债务、风险与目标

> 本文件回答「结构怎样、哪里该担心、接下来往哪走」。清单见 [PROJECT_INVENTORY.md](PROJECT_INVENTORY.md)，
> 状态见 [IMPLEMENTATION_STATUS.md](IMPLEMENTATION_STATUS.md)。架构约束变化时必须同步本文件；
> 旧规则原文在 `devlog/archive/generalplan.md`（仅作历史）。

## §1 分层与依赖（现状 = v0.6.0 + 保留命令纯逻辑）

```text
main.cpp（246 行）──► render/（OpenGL 状态、着色器、drawScene）
   │
   └───────────────► ui/（旧式独立 ImGui 面板：控制面板/周期表/能级图/轨道/电子云/2D）
                       │
                       ▼
                    app/（会话状态、CLI、输入、相机、scene 辅助、excitation；另含仅测试编译的 command/mode 纯逻辑）
                       │
                       ▼
                     orbital/（轨道网格、电子云采样）   chemistry/（元素库、Aufbau、排布、跃迁）
                                                         │
                                                      data/（晶体加载、核子布局）、scene/（场景数据构建）
```

- 依赖只能向下；`ui/` 需要 GPU 数据时由 `main` 传参（如 `render::cloudStats()`），不 include `render/`。
- **glad 只允许出现在 3 个文件**：`src/main.cpp`、`src/shader.h`、`src/render/renderer.cpp`（检查命令见 [BUILD_TEST_BASELINE.md](BUILD_TEST_BASELINE.md) §5）。
- `chemistry/`、`data/`、`scene/`、`orbital/` 不 include glad / ImGui；`chemistry/` 不 include glm。
- `app/command.*`、`app/mode.*` 不 include ImGui / GLFW / glad / glm，可无窗口单测；它们**不在主程序编译**，只由 `tests/` 链接。
- 平台相关代码只在 `path_utils.h`、`file_dialog.h` 等适配文件，用 `#ifdef` 隔离。
- 化学数据只放 `assets/data/*.json`；`chemistry/element_database.cpp`、`chemistry/transition.cpp`、
  `data/crystal_loader.cpp` 三处是唯一允许 include `nlohmann/json.hpp` 的文件。
- 资源三级回退：cwd → exe 目录 → exe 上级；渲染循环内禁止动态分配。

## §2 状态所有权现状（v0.6.0）

`src/app/app_state.h`（243 行）里的 `inline` 全局（含少量辅助函数与常量），UI / 渲染 / 输入 / 面板互相直接读写：

| 分组 | 代表全局 | 说明 |
|---|---|---|
| 原子 / 视图 | `g_atom`（`AtomState`：z / charge / view / showAtom3D）、`g_elements`、`g_configEngine`、`g_crystals`、`g_transitions` | 看哪个原子只此一处（D23）；`AtomState::addCharge` 夹紧 `[-4, Z]` |
| 面板 / 交互 | `g_ui`（`UiState`：显示、光照、背景、`showPanel = true`、标签策略）、`g_periodic`（默认可见）、`g_energy`（默认隐藏）、`g_orbital`、`g_cloud`、`g_selected`、`g_mouseX/Y`、`g_leftPressed` 等 | `ui::OrbitalState` 存亚层/形状（D11，不进 `AtomState`） |
| 原子模型 / 晶体 | `g_ionic`（`IonicState`：可见、晶体、半径、repeat）、`g_atomic3d`（原子模型可见性等）、`g_atomShowNucleons/Electrons` | `ionicActive()` 与 `atomModelActive()` 必须互斥，走 `setIonicVisible/setAtomModelVisible` |
| 相机 / 窗口 | `g_yaw/g_pitch/g_radius`、`g_winW/g_winH`、`g_cameraPos`、`g_firstMouse`、`g_lastX/Y` 等 | `picking` 必须用当前帧 `camera::viewAt(camera::position())` |
| 跃迁 / 动画 | `g_excitation`、`g_autoAngle`、`g_lastFrame`、`g_spinMatrix` | `app/excitation.*` 三相位状态机 |

- **回退后不再有 `g_shell` / `ShellState` / `g_molecules`**（这些随 D43–D45 留在 `dev-ui-vim` 分支）。
- 本项目 ImGui 立即模式代码有意采用「状态在外部」风格（见归档 `generalplan.md` 与历史技术债说明），**不做全局大重构**。
- 从 Blender 方案起仍执行硬规则：**新子系统自持状态，不再往 `app_state.h` 新增 `g_*`**；
  工作区/实例/瞬态状态由新的 `ui::WorkspaceState` / `workspace_host` 成员拥有（落地时只允许一个 `g_workspace` 入口，待 W1 评审）。
- 既有正确性约束：原子/电荷唯一来源 `AtomState`；排布唯一实现 `chemistry/electron_config.cpp::fillOrbitals`
  （UI 侧无第二个洪特实现）；缓存共享用 `g_configEngine`（`getCachedByZ` 指针稳定）。

## §3 关键契约与不变量

**设计决定 D1–D12（长期有效，压缩；原文见归档 `generalplan.md` §3）**

| ID | 规则 |
|---|---|
| D1 | `exceptions` 是唯一排布覆盖来源，元素条目不放 `ground_state_override` |
| D2 | `exceptions[Z]` 是补丁（只写要改的亚层），在 Aufbau 结果上按 `(n,l)` 改值并校验总数 == Z |
| D3 | 错误不用异常：`ElectronConfigResult` 带 `valid` / `error` |
| D4 | 周期表分类由 `ElementDatabase::categoryOf()` 推导，不存 `category` 字段；`cpk_color` 仅用于分子/3D |
| D5 | `common_oxidation_states`（118 个都有）生成详情页离子按钮；`common_ions` 保留作 Shannon 半径 + 中文名查询（晶体/半径用，可空） |
| D6 | 保留单参数 `computeElectronConfig(...)`；UI 用 `ElectronConfigEngine` 便于注入测试 |
| D7 | schema v2 保留 `atomic_mass` / `neutron_count` / `cpk_color` / `common_ions`；缺值 `null`，不用 0 代替 |
| D8 | （历史，已完成）D28–D32 过渡用 `elements.v2.json`，D33 切换后删除 |
| D9 | 跃迁模块在 `chemistry/transition.*`（`namespace chemistry`），接口与行为与 D26 一致 |
| D10 | 排布式只 ASCII（如 `1s2 2s2 2p4`）；Unicode 上标不进 UI/控制台 |
| D11 | 亚层 / 轨道形状选择在 `ui::OrbitalState`，不进 `AtomState` |
| D12 | 文件名小写 snake_case、命名空间 `chemistry`；`elements*.json` 只由 `element_database.cpp` 读取 |

**核心契约（现状已实现）**
- 元素库：`ElementMeta` / `IonInfo` / `Subshell` / `ElementDatabase::loadFromFile` 逐字段校验并定位错误字段/下标；
  `parseInput` 支持符号（大小写不敏感）与 Z；`elements()` 118 条 + 20 条例外补丁。
- 排布引擎：`ElectronConfigResult`（`meta` 值拷贝、`charge`、`shellElectrons[8]`、`subshells` 按 rank 升序、`configText/configAscii`、`valid/error`）；
  `compute/computeByZ(symbolOrZ, charge)`，`charge > 0` 阳离子先失最外层（n 大优先，同 n l 大优先），`charge < 0` 按 Aufbau 续填，
  `|charge| > 8` 或失电子过多 → `valid=false`；中性走 119 格固定数组缓存（指针稳定、不扩容），离子现算不缓存；
  `cacheStats()` 供 `--dump-cache-stats`。
- schema v2（`assets/data/elements.json`）：`schemaVersion=2`；`Z/symbol/name_en/name_cn/period/group/block/atomic_mass/neutron_count/cpk_color/
  electronegativity/covalent_radius/vdw_radius/common_oxidation_states/common_ions`；`exceptions` 键为 Z 字符串，值为 `{n,l,electrons[,note]}` 补丁；
  不存 `subshells/electronConfiguration/ions/category`；校验范围 `Z∈1..118`、`group∈1..18`（f 区=3 占位）、`block∈{s,p,d,f}`、可空字段 number 或 null
  （来源说明见 [docs/data-sources.md](docs/data-sources.md)）。
- 能级图：`LevelRow` 持 `chemistry::SubshellResult`，方框数 = `orbitals.size()`（f 区 7 框），按 `key.rank` 稳定排序；占位/目标行用 0 电子空轨道。
- 轨道形状：`ShapeKind` 仅 9 种（s + p×3 + d×5）；`shapeSupported()` 只允许 `l≤2`；`--dump-orbital` 校验顶点数、包围盒、法线、绕序、体积、ASCII 剖面。
- 电子云：`CloudState` 按 `(n, kind, pointCount, seed)` 比对才重建点云；单点 alpha 恒定，深度测试开、深度写关。
- 渲染顺序不可反：不透明 → 点云 → 半透明；透明结束必须还原 `glDepthMask(GL_TRUE)`、`glDisable(GL_BLEND)`、`glCullFace(GL_BACK)`；
  壳层两趟（`GL_FRONT` 外→内再 `GL_BACK` 内→外）。
- 命令单一来源（保留纯逻辑）：`CommandSpec` 表（27 条）+ `CommandRegistry::{specs,execute,complete,helpText}`；`CommandResult{ok,message,output,action}` 无副作用；
  原副作用层 `ui/shell_actions.cpp` 仅在 `dev-ui-vim`。
- UI / 控制台文案一律英文 ASCII；`name_cn` 不进 UI；版本唯一来源 `CMakeLists.txt` 的 `project(VERSION)`（当前无后缀）。

**UI 约定 U1–U8（原 Vim 计划期制定；当前仅部分适用）**
- U1 模式/命令/键位纯逻辑在 `app/`（已保留 `command.*`/`mode.*`，不碰 ImGui/GL）；UI 外壳与主题在 `dev-ui-vim`，Blender UI 另起。
- U2 `main.cpp` 只做入口与调度（v0.6.0 为 246 行）；Blender UI 目标 ≤220 行。
- U3 命令单一表；`--dump*` 输出逐字不变；命令 UI 是否启用待 Q3 / W1–W2。
- U4 模式与 Esc 语义代码保留在 `app::Mode` / `decideEsc` 纯逻辑测试中；**当前 main 界面仍是 v0.6.0 行为：Esc 清选择、无选中时退出程序**。
- U5 旧式面板默认可见性按 v0.6.0（`showPanel=true`、周期表可见、能级图默认隐藏）；默认关闭等为原 Vim 计划遗留、不适用于 main。
- U6 UI 文案英文 ASCII、不显示中文名、不打包中文字体；Blender 字体 TTF 待 Q4。
- U7–U8（阶段 P 未来）：GT 周期表双配色 + 自绘 16×16 矢量图标；新增 `assets/data/gt_elements.json`（尚未创建）单源，不改 `elements.json`。

**阶段 F 预留约定 F1–F6（未来，未实现）**：`app::AtomViewOptions`（动画/速度/层距/聚焦/2D paper 主题）；
默认参数与 D24 逐位一致以保 30 条回归；纯函数 `scene/atom_motion.*` 与 `ui/schematic_layout.*`；
电子位姿无随机（黄金角确定性）、`|position|==radius`、内层更快；2D 课本示意图核圆 `+Z` + ±55° 弧线 + 层电子数，`--dump-schematic` 同源；
`:anim` / `:shell` / `:shellscale` / `:set ...` 进命令表。详见归档 `generalplan.md`。

## §4 技术债（`D-xx`）

| ID | 问题与现状 | 严重度 | 建议 / 触发点 |
|---|---|---|---|
| D-01 | 保留的命令纯逻辑超行数预算：`app/command.cpp` 352（预算 300）、`app/command_table.cpp` 445（260）；仅测试编译、未接入主程序；原 `ui/shell.cpp` 等已移到 `dev-ui-vim` | 低–中 | W1/W2 决定是否复用及接入方式；按分类拆 handler；`command_table` 单一来源不破坏 `command` 675 checks |
| D-02 | `render/renderer.cpp` 1222 行，三个 pass 共用 `Resources` | 中 | 独立重构（拆 `molecule_pass` / `orbital_pass` / `cloud_pass`），不阻塞 Blender W0–W3 |
| D-03 | `AppState` 与 `UiState` 边界模糊（如 `renderMode` 在 `UiState`、`molR` 在 `AppState`） | 低 | 判据「是否用户直接拖出来」；一次对齐所有字段，不顺手大改 |
| D-04 | `app_state.h` 内联全局较多（模块互相读写）；回退后已无 `g_shell`/`g_molecules` | 中 | 不做一次性大重构；**新子系统自持状态，禁新增 `g_*`**（WorkspaceState 方案见 §5） |
| D-05 | 键推断启发式未在 UI 标注：`src/molfile.h::inferBonds` 只在加载时打印 stdout 提示，`Molecule` 无标记，面板/测量看不出键来自文件还是推断 | 中（科学表述） | 给 `Molecule` 加 `bondsInferred` 标记，在控制面板/状态栏显示 `bonds: from file` 或 `bonds: inferred (covalent radii)` |
| D-06 | 示意模型未显式标注：现行 2D 玻尔视图（旧同心圆 + 电子点）与未来电子运动/能层缩放都是教学示意，不是真实轨迹/能量标尺 | 中（科学表述） | 阶段 F 开工前定契约：相关 UI/文档标 `schematic`；能层缩放注明「显示缩放，非能量标尺」 |
| D-07 | `picking.h` / `molecule.h` / `sphere.h` 仍在 `src/` 根被各层共用 | 低 | 可建 `src/core/`，不急 |
| D-08 | 透明排序近似：轨道只做瓣级排序；点云不排序（深度写关），沿轴观察会混色 | 低（有意取舍） | 精确需 OIT/逐三角形排序，超出项目范围 |
| D-09 | 无 f 轨道形状（`ShapeKind` 只到 d）；亚层可选 f 但提示 `f shape not implemented yet` | 低 | 7 个实球谐公式；排期在 backlog |
| D-10 | 点云只有氢样径向函数（Z=1，无屏蔽/相对论修正） | 低（教学近似） | 真元素需 Slater 有效核电荷；属化学模块后续 |
| D-11 | 轨道固定分子中心、形状未按相位（±）染色；网格固定 96×48 无 LOD | 低 | 相位染色可由 `lobeCenters` 低成本补；跟随原子需交互设计 |
| D-12 | 旧面板在小窗口（如 800×600）会互相遮挡（独立窗口按像素摆位） | 低 | 旧布局限制；Blender 工作台布局会替换 |
| D-13 | 跃迁 `app/excitation.cpp` 无单测（依赖 `glfwGetTime()`）；波长是示意值且只从 HOMO 激发 | 低 | 可把 `updateExcitation(now)` 改纯函数传时间；精确光谱不在计划内 |
| D-14 | 周期表氧化态按钮与 `common_ions` 不完全重合（如 Cr6+ 无半径不显示） | 低（有意） | 保持「有才显示」 |
| D-15 | Web/WASM：只有 D27 基础实测；缺文件对话框/拖拽/触控/小屏/部署；异常捕获默认关闭；体积未定预算 | 中（冻结） | 阶段 I 解冻处理；当前不碰 `web/`、`web.yml`、`input.cpp` |
| D-16 | Windows MSVC 产物未实机跑过；macOS 未验证；中文 UI 缺字形（U6 已定英文） | 低 | 需要 Windows 机器；中文另排 |
| D-17 | 文档规模大且易漂移（已归档 + 5 份主文档；2027-01-01 已按回退状态同步） | 中 | 按各文档维护规则更新；任务状态写入 `docs/development/reports/`（GitHub tracker 暂缓）；归档不作规范 |

## §5 目标架构：Blender 式工作台（压缩自方案原文，**待用户确认 Q2–Q8，尚未开工**）

基线：`main` / `dev-ui-blender` = `f7e3e70`（v0.6.0 代码 + 保留命令纯逻辑）。旧 Vim Shell 代码在 `dev-ui-vim` 分支。

**编辑器与工作区**
- 编辑器类型（10 种固定枚举，不做运行时插件）：`View3D`、`Outliner`、`Properties`、`Periodic`、`Energy`、`Schematic2D`、`Library`、`Output`、`Preferences`、`Edit`（阶段 G）。
- 工作区（`Workspace`）：`Atom`（默认）、`Periodic`、`Energy`（2027-01-01 已确认：**Crystal 暂不设**，用户注 crystal 先不弄；+ 阶段 G `Edit`；Molecules/Library 作为编辑器而非独立工作区）。
- 每个编辑器把旧面板能力搬进「给定 rect 内绘制」；旧独立窗口路径在 W2 结束前删除。

**状态所有权（四层，回答评审第 1 点）**

| 层 | 内容 | 拥有者（唯一写入口） | 生命周期与切换行为 |
|---|---|---|---|
| 会话数据 Session | 现有 `g_atom/g_ui/g_ionic/g_orbital/g_cloud/g_selected`、相机等全局 | `app_state.h`，**本轮不新增**，只能经 actions/控件修改 | 进程；跨工作区共享、不随切换销毁 |
| 工作区状态 Workspace | 每工作区 `AreaTree`、`activeAreaId`、`instances` 映射；会话级 `OutputLog`（约 500 行环形） | 新的 `ui::WorkspaceState`（Blender UI 落地时建立；不复制现有全局） | 会话内记忆不落盘；切工作区 O(1)、保留布局与 `activeAreaId` |
| 编辑器实例 Instance | 属性页签、Outliner 折叠、Output 滚动、Library 滚动等；纯数据不含 ImGui 类型 | `Workspace::instances[AreaId]`，`AreaId` 单调递增、永不复用 | 与区域共存亡；重复打开同类编辑器各自独立、共享会话数据（View3D 除外） |
| 瞬态交互 Transient | 拖分隔条、弹窗/F3/右键菜单、悬停 | `workspace_host` 成员（不进 `WorkspaceState`） | 帧/操作；切工作区、Esc、松开鼠标、失焦时清零 |

操作 → 状态转移要点：`split` 原区域保留 id 与实例、新叶新 id + 默认实例、各占 0.5；
`join`（v1 仅兄弟叶子，兄弟是子树时拒绝）当前保留、兄弟销毁；`close` 删叶并折叠父节点、销毁自身实例，最后一个区域拒绝关闭，
允许关掉最后一个 View3D；`setEditorType` 同类型 no-op、否则销毁旧实例建新实例；`setRatio` 只 clamp 比例；
`resetWorkspace` 全部重建；切换工作区不销毁任何树/实例；窗口缩放只重算 rect。
5 条可单测不变量：叶子 id 唯一、`instances` key 集合 == 叶子集合、`activeAreaId` 始终有效、关闭最后一个区域被拒、
往返切工作区后树/活动区/实例完全一致；布局模型须允许两个 View3D 叶子且 rect 不重叠。

**AreaLayout 范围与预算（回答评审第 2 点）**
- 封闭操作 8 个：`split(areaId, axis, newType)`、`join(areaId)`、`close(areaId)`、`setEditorType(areaId, type)`、`setRatio(splitId, ratio)`、
  `computeRects(tree, clientRect)`、`hitTest(tree, rects, point)`、`resetWorkspace(ws)`。
- 上限：每工作区最多 8 区域、树深 6；比例 clamp 0.15..0.85；最小编辑器 160×120；分隔条命中 4 px。
- 明确不做：拖拽停靠/tab 堆叠/浮动窗口/多 OS 窗口、拖放预览与动画、布局持久化/自定义工作区/布局 undo、自动均衡/吸附/网格、
  通用停靠框架抽象/插件 API、角落拖动拆分合并（降级为 W3 可选，成本 >1 天即砍）。
- `src/app/layout.{h,cpp}` 预算 ≤300 行；熔断信号：`layout.cpp` >350 行、`computeRects` 需迭代回退、出现通用多窗口/停靠 API、
  `workspace_host` 混入业务逻辑。`workspace_host` 只做四件事：摆放 ImGui 窗口/子窗口、区域头/分隔条与菜单、分派输入、调编辑器注册表；
  业务逻辑拆到 `top_bar` / `status_bar` / `area_host` / `editors/*`（每文件目标 ≤300 行）。

**单 View3D 策略与多视口预留（回答评审第 3 点）**
- v1 只在 `workspace_host` 策略层限制「同一时刻最多一个 View3D」：类型下拉灰显并提示 `only one 3D Viewport`，Split 默认类型从 View3D 退化为 Properties；关闭后解除。
- 模型与接口不为单视口让步：`app/layout` 不含该规则并单测双 View3D；渲染请求是 `std::vector<ViewportRequest>`（rect + 相机）；
  `render::drawView(rectPx, view, projection)` 参数化，`main` 循环调用（v1 长度 0 或 1）；`View3DInstanceState` 预留相机字段。
- 不承诺：多视口性能（每视口一次完整重绘）、跨视口联动/拖动选择，留 backlog。

**渲染流程与坐标**
- 每帧：`ImGui::NewFrame()` → `ui::drawWorkspace(...)` 计算布局、画顶栏/状态栏/区域内容、收集本帧视口矩形 →
  `main` 逐个视口换算帧缓冲像素矩形并调 `render::drawView`（`glViewport` + `glScissor` 限定矩形，内部沿用不透明→点云→半透明，结束恢复）→
  无视口时整窗清 UI 底色 → `ImGui_ImplOpenGL3_RenderDrawData()`。
- 逻辑矩形→帧缓冲像素（Y 翻转 + HiDPI scale）为纯函数 `ui/viewport_rect.h`；`camera::projection(aspect)` 不再读 `g_winW/g_winH`；
  `picking::makeRay` 用视口局部坐标与视口逻辑尺寸；标签绘制加回视口原点并 `PushClipRect(视口矩形)`。
- 输入：冻结的 `src/app/input.cpp` 不改，视口交互走 ImGui IO（MMB 环绕、Shift+MMB 平移、滚轮缩放、LMB 拾取、RMB 菜单），
  以 `WantCaptureMouse` 压旧鼠标回调（**W0 必须实测**）；视口矩形外不触发。

**命令与迁移**
- main 保留 `app/command.*` / `command_table.cpp` / `app/mode.*` 纯逻辑与 `command` / `mode` 单测；原 `ui/command_line.*` / `ui/shell_actions.*` / `ui/theme.*`
  在 `dev-ui-vim` 分支，Blender W1–W2 按需移植或重写（先决定 Q3 是否保留 `:` 命令条，F3 搜索为主）。
- 动作从旧的「独立窗口开关」改为「切工作区 / 聚焦或创建编辑器 / 拆分区域」；`:dump*` 改为 Output 编辑器（具体方案 W2 定）。
- 迁移优先级（硬顺序，回答评审第 6 点）：① 功能保全（旧能力全部可达且行为等价）→ ② 基础布局可用 → ③ 视口交互 → ④ 视觉打磨 → ⑤ 可选手势。
  W1–W2 禁止投入图标集/字体替换/主题精修/动效，只用 6 色最小配色 + 内置字体。
- 每个编辑器迁移 DoD：① 在给定 rect 内绘制、不读 `g_winW/winH` 决定自身尺寸；② 旧控件/数值范围/提示/错误文案逐项保留；
  ③ 状态归属正确（会话或实例，不新增全局）；④ 删除旧路径不双份并存；⑤ 有单测或人工清单条目。
- W2 结束门槛：功能保全清单全部打勾 + 旧面板独立窗口路径删除；未过门槛不进 W3。功能保全清单原文见归档 Blender 方案 §2.2。

## §6 工程风险（`W-xx`）

| ID | 风险 | 触发原因 | 对策 / 触发条件 |
|---|---|---|---|
| W-01 | 自研布局长成通用 GUI 框架 | 顺手支持拖拽/停靠/多窗口 | §5 封闭清单 + 行数预算 + 熔断信号；超出先记 backlog 并与用户确认 |
| W-02 | 新旧 UI 两套并存、状态分叉 | 旧面板与新编辑器同时在代码里；旧 Vim UI 仍在 `dev-ui-vim` | 每个编辑器 DoD 要求删旧独立窗口路径；W2 结束门槛检查；不把 `dev-ui-vim` 代码直接反向合入 |
| W-03 | 借 UI 重做之名重构全局状态 | `app_state.h` 现有内联全局较多 | 本轮只禁新增、不全面重构；WorkspaceState 自持工作区/实例状态；全局收敛列 backlog |
| W-04 | 单视口假设写进模型/接口 | 图省事把视口矩形做成全局、把禁第二 View3D 写进 layout | §5 验收：双 View3D 单测、渲染请求列表、`drawView(rect,...)` 参数化 |
| W-05 | 工作量实际在迁移而非新写 | 旧面板按独立窗口与像素写死（control_panel 549、periodic_table 548、energy_diagram 718 等，约 2400 行 UI） | W0 后单列迁移量重估；机械改造优先（先 `BeginChild` 包进 rect，不借机重写面板内部） |
| W-06 | 冻结 `input.cpp` 的鼠标边界未知 | 依赖 `WantCaptureMouse` 压旧鼠标回调（旧输入直接改相机与拾取），从未在 GUI 实测 | **W0 第 3 项专测**；压不住就停，带结论回来讨论（不擅自改冻结文件） |
| W-07 | `drawView` GL 状态恢复不干净破坏 ImGui/后续批次 | scissor/viewport/depth/blend 状态成对要求 | `drawView` 内严格保存/恢复；W0 第 4 项验证；新渲染批次同规则 |
| W-08 | 工期被当成承诺、为赶工牺牲质量 | 基准 15–22 天是区间非承诺 | W0 决策门 + 通过后重估；完成以验收清单为准 |
| W-09 | 文档先行、实现漂移、虚假完成 | 5 份主文档只写不做或做完不更新；任务状态与本地报告不同步 | 每任务收尾更新对应文档 + `docs/development/reports/<ID>.md` + 证据命令；未跑 GUI 标 `UNVERIFIED` |
| W-10 | Windows/MSVC 告警与 ASCII 约束回退 | 新 UI 文件与字符串多 | 继续 ASCII 0 扫描、Linux 0 warning；Windows 交 CI；用户可见字符串英文 |
| W-11 | Q2–Q8 未定就开工导致返工 | 2027-01-01 已全部确认（选 A）；风险降级 | 答案已落档 `DECISIONS_REQUIRED.md`；W1 按确认答案细化任务包 |

## §7 健康度结论与建议

- **健康**：分层边界清楚且被检查（glad 3 行、JSON 许可 3 文件、纯逻辑可单测）；化学数据与规则集中在 `chemistry/` + JSON；
  测试覆盖数据层与保留命令/模式纯逻辑；v0.6.0 基线简单干净（无 Shell 状态污染）；文档与分支角色已对齐。
- **主要风险集中**：全局状态（D-04）、UI 迁移量（W-05）、冻结 `input.cpp` 鼠标边界（W-06）、科学表述缺口（D-05/D-06）、
  以及 Blender 重做的范围控制（W-01/W-04/W-11）。
- **建议（小步）**：① 不推翻重来，保数据层、渲染与测试；② 新子系统自持状态；③ 先做 W0 而不是直接写 W1；
  ④ 下一批小修顺手补 `bondsInferred` 标注与 schematic 标注；⑤ 每个阶段收口按删除旧路径清单检查；
  ⑥ 任务/技术债/待决策及时写入 `docs/development/` 与主文档（GitHub tracker 暂缓，见 HANDOVER §9）。
- **明确不做**：全局大重构、换 ImGui docking、改冻结的 `build.yml`/Web 文件、通用 GUI 框架抽象。

## §8 更新规则

- 新增/改变模块边界、状态归属、契约、重要债务或风险时更新本文件对应小节；已解决的债务标 `DONE` 或删除并在提交说明写明。
- 目标架构（§5）在用户回答 Q2–Q8 并正式重排后才从「待确认方向」改为「已确认计划」；在此之前不得按它改代码（W0 原型例外）。
- 归档原文只读；不要把旧约定抄回来覆盖本文件。

# Atomotheca 总体计划与开发约定（General Plan）

> 这份文件放**跨天、跨阶段都成立的规则与契约**：目标、基线、架构、接口、数据格式、验证、版本发布、交付规范。
> 配套文档：
> - [milestone.md](milestone.md) —— 阶段 / 里程碑 / 版本节奏 / 进度快照
> - [dailyplan.md](dailyplan.md) —— D28–D74 逐日任务
> - [backlog.md](backlog.md) —— 阶段 I（D75+，Web）与顺延项（f 轨道形状、2.0.0）
> - [atomotheca-ui-plans/](atomotheca-ui-plans/README.md) —— 2026-12-25 UI 计划包（Vim 式 Shell、GT 周期表、数据与视觉稿）
>
> 2026-12-19 整理：取代已弃用的 `plan1.md` / `plan2.md` / `plan3.md`（旧版本保存在 git 历史里）。
> **2026-12-25 计划更新（第一次）**：阶段 E（D43–D49，`1.0.0`）改为 **Vim 式 Shell**；新增阶段 P GT 周期表；
> 原 F（分子编辑器）、G（晶体创建）顺延；Web 后移。
> **2026-12-25 计划更新（第二次，按用户要求）**：在阶段 E 与 P 之间新增阶段 **F「原子浏览增强」**（D50–D56，收口 **`1.1.0`**）：
> 3D 核外电子运动、能层间距缩放与聚焦、2D 课本式原子结构示意图；**UI 完成即 1.0.0**（2026-12-26 用户确认）：阶段 E 收口 `1.0.0`，之后继续 1.x 版本线：
> F `1.1.0` → P `1.2.0`（D57–D61）→ G 分子编辑器 `1.3.0`（D62–D68）→ H 晶体创建 `1.4.0`（D69–D74）→ I Web（D75+，`web-v1.5.0`），最终收口改为 `2.0.0`。
> 本轮只同步计划文档，**尚未改代码**；代码基线仍为 D42 `0.6.0`，待确认项见 §11。（2026-12-26 更新：阶段 E 已推进到 D45，代码基线见 §2。）
> **计划跟着代码走**：计划里出现的任何「某文件 N 行」「某能力已完成」都必须先用命令复核再写。
> **分支约定（2026-12-19）**：代码与这四份计划文档留在 `main`（本文件的 `devlog/` 目录）；每日原理 `principles/`、截图 `screenshots/` 与发布说明 `releasenotes/` 在独立 `devlog` 分支（根目录只留这 3 个文件夹 + `README.md`；本地 worktree：`../molecule-viewer-devlog`；「使用说明」已取消）。

---

## 1. 项目目标与非目标

Atomotheca（原子典）：C++17 + OpenGL 3.3 手写的分子与原子结构 3D 可视化程序，学习导向。

### 目标（G1–G4）

| 编号 | 目标 | 关键能力 |
|---|---|---|
| **G1** | 原子与离子结构可视化 | 核内质子/中子、能级电子、2D/3D 切换、加减电子成离子、周期表与 118 元素 |
| **G2** | 晶体结构可视化 | 晶胞、晶格、多晶胞扩展、常见离子晶体（当前已有 NaCl；阶段 H D69–D74 做成 5 种内置晶体与创建） |
| **G3** | 有机分子与自定义分子 | 查看（已完成）+ 编辑能力（阶段 G D62–D68 的 Vim 式 Edit 模式 + `molfile_writer` 导出） |
| **G4** | UI 体验 | **Vim 式 Shell**：无顶栏/侧栏，底部状态栏 + 命令行，启动页、模式状态机、命令表、面板浮层（D43–D49）；**原子浏览增强**：3D 电子运动 / 能层间距与聚焦 / 2D 课本式示意图（阶段 F，D50–D56）；GT 周期表专项（阶段 P，D57–D61） |

### 非目标（明确不做）

- 量子化学计算、分子轨道能级精确求解；分子动力学 / 构象搜索 / 能量最小化
- 蛋白质 / 大分子（>5000 原子）性能优化；多人在线协作 / 云端存储
- 移动端**原生 App**（网页版不属于这条：同一份 C++ 换 wasm 运行时，已后移到阶段 I D75+）
- 3D 打印导出（远期彩蛋）

### 当前方向（2026-12-19 用户调整；2026-12-25 按 UI 计划包更新）

先往**原子 / 结构化学**推进：补全 118 元素周期表（化学规则引擎 + 周期表 UI 补全）→ 能级图/轨道接入新引擎 →
**Vim 式 Shell（E，D43–D49）→ 原子浏览增强（F，D50–D56）→ GT 周期表专项（P，D57–D61）→ Vim 式分子编辑器（G，D62–D68）→ 晶体创建（H，D69–D74）→ Web / WebAssembly（I，D75+）**。
版本线：阶段 E 收口 `1.0.0`（UI 完成即 1.0），之后 F `1.1.0` → P `1.2.0` → G `1.3.0` → H `1.4.0` → I `web-v1.5.0`，最终 `2.0.0`；
Web 工作树改动继续冻结到阶段 I；详细参考在 [atomotheca-ui-plans/](atomotheca-ui-plans/README.md) 与 [backlog.md](backlog.md)。

---

## 2. 当前基线（第 45 天阶段 E 第 3 天，2026-12-26 实测；其余数据基线沿用 D42）

| 项 | 现状 |
|---|---|
| Git | `main` 最新为 D45（阶段 E 第 3 天）+ 预览版号提交；tag 已发 **`v0.3.2`** / **`v0.4.0`**（`9e6a25f`）/ **`v0.5.0`**（`932c4bb`）/ **`v0.6.0`**（`d49983b`），预览 tag **`v0.7.0-alpha1`**（`f5851d8`，已打）/ **`v0.7.0-alpha2`**（`eca04c4`，已打）；下一预览 **`v0.7.0-alpha3` 待用户打**；`CMakeLists.txt` `project(VERSION 0.7.0)` + `MV_VERSION_SUFFIX "-alpha3"`（`--version` → `v0.7.0-alpha3`） |
| 元素数据 | `assets/data/elements.json`：**schema v2，118 个元素 + 20 条例外补丁**（`exceptions`）；过渡文件 `elements.v2.json` 已删除 |
| 化学引擎 | `src/chemistry/`：`orbital_state.h`（19 行）、`element_database.{h,cpp}`（120 / 713 行）、`aufbau_order.{h,cpp}`（43 / 148 行）、`electron_config.{h,cpp}`（124 / 384 行）、`transition.{h,cpp}`（84 / 356 行）；不依赖 glad / GLFW / ImGui / glm |
| 旧元素模块 | 已删除（原 `src/orbital/element.h` 275 行 / `.cpp` 1107 行）；`src/orbital/` 只剩 `cloud.*`（电子云）与 `shape.*`（轨道形状）两个纯数学模块 |
| 调用点 | 全部改走 `chemistry::`：`app/{scene,app_state,excitation,cli,atom_state}`、`scene/{ionic_scene,atom_scene,ion_species}`、`ui/{periodic_table,energy_diagram,atom_view_2d,control_panel,orbital_panel}`、`render/renderer.cpp`、`main.cpp`；`grep -rn "orbital/element" src tests` 为空 |
| 周期表面板 | `src/ui/periodic_table.{h,cpp}`（45 / 548 行）+ `ui/periodic_table_layout.h`（148 行）：118 格（主表 18×7 + 镧系 / 锕系两行，占位格 57-71 / 89-103），分类着色、格子宽自适应；详情区显示完整静态属性（空值 `-`）+ 氧化态按钮（`common_oxidation_states`，选中态由 `atom.charge` 反查）+ 排布式 / 壳层 / 离子半径；中性结果取 `engine.getCachedByZ(z)` 缓存指针，离子才 `computeByZ(z, charge)` 现算；invalid 电荷红字提示 |
| 能级图 | `src/ui/energy_diagram.{h,cpp}`（78 / 718 行）：`LevelRow` 持 `chemistry::SubshellResult`（`key` / `electrons` / `orbitals`），方框数 = `orbitals.size()`（s1 / p3 / d5 / f7）、箭头逐轨道读 `OrbitalState.spinUp / spinDown`（D39 删除 `splitElectrons` 与 `paired` / `single`；占位 / 虚拟目标行填 0 电子空轨道；吸收阶段只改显示拷贝）；D40 起 `refresh` 末尾按 `key.rank` 稳定排序（Pd 的 5s 占位排回 4d 之前）、`kWidestL = 3`（f 区 7 框）、画布在 `BeginChild` 滚动子窗口内（`viewH = min(rows*kRowH, clamp(屏高*45%, 160, 420))`）、重建后 `scrollToHomoFrames = 2` 用 `SetScrollY` 居中 HOMO；中性取 `getCachedByZ` 缓存指针、离子 `computeByZ` 现算；invalid 电荷清空行；D26 点击激发保留 |
| 轨道 / 云面板 | `src/ui/orbital_panel.{h,cpp}`（65 / 284 行）：`OrbitalState` 增 `selectedN / selectedL / allSubshells` 与 `shapeSupported()`（D41）；亚层下拉读引擎 `ElectronConfigResult::subshells`（`electrons > 0`），默认价层 = 最大占据 n 壳层（该层有 d/f 占据时只列 d/f）+ 部分填充与邻外层 d/f，`All subshells` 列全部；标签 `3d (6 e-)`；选中项不在当前列表回退价层第一个（优先 `l <= 2`）；形状下拉按 l 过滤（s/p/d 共 9 种），选到 f 提示 `f shape not implemented yet` 且 scene / renderer 不画；`drawOrbitalControls(state, engine, z, charge)` 展开后才取结果（中性缓存指针、离子局部现算）。`src/ui/cloud_panel.*` 不变 |
| 测试 | `tests/`（`check.h`、`test_element.cpp`、`test_crystal.cpp`、`test_chemistry.cpp`、`test_command.cpp`、`test_mode.cpp`），CTest 5 组：`element_data` 6457、`crystal_data` 48、`chemistry_data` 28170、`command` 675、`mode` 18 断言；`mv_data` 链 `chemistry/{element_database,aufbau_order,electron_config,transition}.cpp` + `data/{crystal,crystal_loader}.cpp`；`command` 额外链 `app/command.cpp`、`app/command_table.cpp`、`app/mode.cpp`、`orbital/{shape,cloud}.cpp`；`mode` 链 `app/mode.cpp` |
| 代码规模 | `main.cpp` 239 行（D45；D27 基线 246，D49 目标 ≤ 220）、`renderer.cpp` 1222 行、`cli.cpp` 1103 行、`app/window.cpp` 158 行；D45 新增 `ui/shell.cpp` 508 行（超 420 预算）、`app/command.cpp` 352 行（超 300）、`app/command_table.cpp` 445 行（超 260），顺延 D46/D47 拆分 |
| 工具链 | Linux GNU 14.2.0，桌面 `build/` 0 告警；Emscripten 3.1.69 可编译（沙箱经 `~/.cache/mv-scripts/with_em.sh`；D38 收口验证 wasm 时临时套用冻结的 `--preload-file=` / `-sMINIFY_HTML=0` 修正后 0 告警，随后还原未提交） |
| CI | 桌面 **Linux + Windows MSVC 两平台**（`.github/workflows/build.yml`；`windows-mingw` job 已于 2026-12-19 移除）；Web 走独立 `web.yml`（冻结中） |
| 未提交 | 仅 Web 相关改动（`web/`、`web.yml`、`input.cpp` 的 Web 段落）；**冻结，到阶段 I（D75+）再处理**（wasm 原理文档已收进 devlog 分支）。`README.md` 已改为每天同步维护并提交（2026-12-20） |
| 阶段 E 进度 | D43–D45 完成（2026-12-26）：D43 `ui/theme.{h,cpp}`（73 / 103 行）、`ui/shell.{h,cpp}`（22 / 208 行）、`ShellState` 固定 Normal、`main.cpp` 230 行；D44 启动页 `ui/startup.{h,cpp}`（32 / 290 行）、`ui/molecules_panel.{h,cpp}`（24 / 131 行）、`shell.cpp` 319 行（前景 DrawList、`ShellMode` 枚举、`ShellState{mode=Startup, startupIndex, commandReturn}`、最小 Command 态、`applyStartupAction`）、`g_molecules`、`theme.h` 增 `kWave`、`periodic_table.h` 默认关闭、`cli` 默认路径清空、`main.cpp` 239 行；D45 `app/mode.{h,cpp}`（60 / 49 行：`Mode{Startup,Normal,Command,Edit}`、`EscAction` 7 档、`decideEsc` 优先级）、`app/command.{h,cpp}`（122 / 352 行：`CommandRegistry` 解析 / 补全 / 帮助）、`app/command_table.cpp`（445 行，27 条命令）、`ui/command_line.{h,cpp}`（51 / 326 行：输入缓冲、Tab 补全、历史、Ctrl+U/W、块光标、候选弹窗）、`ui/shell_actions.{h,cpp}`（39 / 417 行：`panelOrder` + `applyCommandAction`）、`ui/shell.{h,cpp}`（24 / 508 行：`app::Mode` 驱动、`WantCaptureKeyboard/Mouse`、`:q` 退出、旧面板接回）、`app_state.h` 269 行、`main.cpp` 239 行、`tests/test_mode.cpp`（104 行，18 checks）、`tests/test_command.cpp`（451 行，675 checks）；`MV_VERSION_SUFFIX "-alpha3"`（预览 tag `v0.7.0-alpha3` 待用户打；D49 收口仍升 `1.0.0`）；下一开发日 **D46**（参数补全、Output 浮层与 `:dump*`） |

> **2026-12-25 计划同步**：本文件与 [dailyplan.md](dailyplan.md) / [milestone.md](milestone.md) / [backlog.md](backlog.md) 已按
> [atomotheca-ui-plans/](atomotheca-ui-plans/README.md) 更新后续 UI 计划，并新增阶段 F「原子浏览增强」、采用「UI 完成即 1.0.0」的 1.x 版本线；
> **进度更新（2026-12-26）**：阶段 D 已收口并打 tag `v0.6.0`（`d49983b`）；阶段 E D43 完成（预览 tag `v0.7.0-alpha1` 用户已打 `f5851d8`）、D44 完成（预览 tag `v0.7.0-alpha2` 用户已打 `eca04c4`）、D45 完成（模式状态机、命令解析与命令表 27 条，代码版本 `0.7.0-alpha3`，预览 tag `v0.7.0-alpha3` 待用户打）；D46 起继续。

**必须保持不减的既有能力**（本轮迁移的回归底线）：
2D 原子结构视图（阶段 F 起为课本式示意图，数据源与跃迁语义不变）/ 3D 原子核（需要 `neutronCount`、`cpkColor`）、NaCl 离子晶体与离子半径（`commonIons[].radiusPm`）、
分子 CPK 配色、D26 电子跃迁（Rydberg / 查表 / 色带 / 能级图点击）、全部 `--dump*` 系列
（`--dump`、`--dump-table`、`--dump-levels`、`--dump-shells`、`--dump-atom3d`、`--dump-crystal`、`--dump-transition` 等）与测试。

---

## 3. 设计决定 D1–D12（默认执行，有异议开工前说）

- **D1 `exceptions` 是唯一覆盖来源。** 元素条目不再放 `ground_state_override`；JSON 顶层保留 `exceptions`。
- **D2 `exceptions[Z]` 是补丁，不是整体替换。** 只写要改的亚层，例如 Cr 只写 `3d=5, 4s=1`；
  在 Aufbau 结果上按 `(n,l)` 改值，再校验总数 == Z、单亚层 ≤ 容量。
- **D3 错误不用异常。** `ElectronConfigResult` 带 `valid` 与 `error`；另提供 `std::optional` 风格封装给测试用。
- **D4 周期表分类由规则推导，不新增 `category` 字段。** 按 `block` + `period/group` 推导碱金属 / 卤素 / 稀有气体等；
  推导函数放 `ElementDatabase`（`categoryOf(const ElementMeta&)`）。既有 `cpkColor` 仍保留用于分子 / 3D 渲染；
  周期表格子底色改用分类色（D4），详情里显示分类文字。
- **D5 氧化态与常见离子职责分开。**
  - `common_oxidation_states`：118 个元素都填（数据表），周期表详情显示；**周期表的离子按钮由它生成**，面板标注
    「Common oxidation states (ionic schematic)」。
  - `common_ions`：保留，作为「Shannon 半径 + 中文名」补充表（可空数组）；`scene/ion_species`、NaCl 晶体、
    离子详情半径继续读它。`AtomState::registeredIon()` 仍按 `common_ions` 反查半径。
- **D6 对外保留单参数入口，内部优先用引擎对象。**
  保留 `computeElectronConfig(symbolOrZ, charge)`（用 `setActiveDatabase()` 绑定的当前库）；
  UI 侧用 `ElectronConfigEngine(const ElementDatabase&)`，方便测试注入。
- **D7 schema v2 必须保留既有能力字段**：`atomic_mass`、`neutron_count`、`cpk_color`、`common_ions`
  （与附件 11 字段相比的增量）。缺数值写 `null`，不用 0 代替缺失；`cpk_color` / `common_ions` 必填（可为 `[]`）。
- **D8 过渡期双数据文件。** D28–D32 新模块读 `assets/data/elements.v2.json`，旧 app 继续读 `elements.json`；
  D33 切换时把 v2 文件改名为 `elements.json`（并删除旧文件/temp），更新 loader 与所有调用点。
- **D9 跃迁模块迁移不丢功能。** `TransitionDatabase`、`isHydrogenLike`、`hydrogenWavelengthNm`、
  `transitionWavelengthNm`、`wavelengthToRgb`、`isVisibleWavelength`、`wavelengthBandName`、`excitationTargets`、
  `highestOccupied` 迁到 `src/chemistry/transition.{h,cpp}`（`namespace chemistry`），使用新的 `Subshell` 类型。
- **D10 显示字符串只用 ASCII。** 排布式统一 `1s2 2s2 2p4`（`configText` 与 `configAscii` 同值或只留一个 ASCII 字段）；
  Unicode 上标**不进 UI、不进控制台**（D26 规则 + ImGui 默认字体仅 ASCII）。
- **D11 轨道选择状态不进 `AtomState`。** `(n,l)` 选择与形状选择器放 `ui::OrbitalState`（或新的 `ui::SubshellSelection`）；
  切换元素 / 电荷时若该亚层不存在则回退到价层第一个。
- **D12 文件名小写 snake_case，命名空间 `chemistry`；** 类型 / 函数名沿用附件里的 PascalCase / camelCase。
  唯一读 `elements*.json` 的地方是 `chemistry/element_database.cpp`（`data/crystal_loader.cpp` 例外，它读晶体）。

### UI 约定 U1–U8（2026-12-25，阶段 E / P 起按 `atomotheca-ui-plans/` 采纳）

- **U1 目录分层**：模式 / 命令 / 键位纯逻辑放 `app/`（`mode.*` / `command.*` / `command_table.cpp` / `keymap.*`，不 include ImGui / glad / GLFW）；
  面板注册表、主题、Shell 与各浮层放 `ui/`；`editor/` 只在阶段 G 出现；GT 颜色与图标模块见 U7–U8。
- **U2 单一入口**：`main.cpp` 只调 `ui::shell::drawShell(...)` ≤ 220 行；`ShellState` 集中存 shell 层状态
  （`Mode`、命令输入缓冲 / 历史 / 补全、panel 开关 / 位置 / z 序、output 文本；阶段 P 增 palette / gtSource / fluidIcon / selectedForm / periodicFullView），
  不复制已有 `AtomState` / `UiState` / 各面板状态。
- **U3 命令单一来源**：命令表 `CommandSpec` 一份；`: ` 补全、`:help`、`:panels` 都从表生成；`app/command` 返回 `CommandResult{ok, message, output, action}`，
  UI 层执行 `CommandAction`；命令与 CLI 共用 `app/cli` 的 `format*`（`Lang::Zh` 给 `--dump*`、`Lang::En` 给 `:dump*`），`--dump*` 输出逐字不变。
- **U4 模式与 Esc**：模式只有 `Startup / Normal / Command / Edit`（浮层不是模式）；`Esc` 优先级：1 Command 取消输入 → 2 关闭最上层选择器 / Output / Help
  → 3 关闭最上层面板 → 4 取消选中 → 5 Edit 回 Normal → 6 Normal 打开选择器 → 7 Startup 无操作；退出用 `:q` / `:qa`；
  键盘 / 鼠标以 `WantCaptureKeyboard` / `WantCaptureMouse` 为闸（命令输入 / 浮层上不触发相机与拾取）。
- **U5 面板**：Vim 计划 9 个面板项（Control Panel / Periodic Table / Energy Levels / Orbital Shape / Electron Cloud / Molecules / Settings / Help / Editor 占位）
  + 3 个 View 项（3D 原子模型 / 2D 玻尔 / 离子晶体）；**默认全部关闭**、单实例、标题栏可拖、初始位置 / 尺寸由 `DisplaySize` clamp；
  旧快捷键 `Tab P L O C A V I N E Space +/- Ctrl+O` 全部保留；`/` 打开选择器并聚焦过滤框，`?` 打开 Help（原 `/` 帮助）。
- **U6 语言与字体**：UI 文案、报错 `E:`、对话框全英文 ASCII；不显示 `name_cn`；不打包中文字体包；字体待确认（默认 JetBrains Mono 单文件 ~300 KB + OFL，备选 ImGui 内置 ProggyClean）。
- **U7 GT 周期表（P）**：Textbook 保持 10 类分类色；GregTech = 深色格 `#141A22` + 元素色 1 px 边框（亮度阈值 α 0.78 / 0.62 / 0.45）
  + `ImDrawList` 自绘 16×16 逻辑网格矢量图标（锭 / 粉 / 单元 / 液滴 / 等离子 / 色块 / 宝石预留）+ 底部符号；
  **不搬 GTNH/GTCEu 贴图**；数据 = GT5（GTNH 2.9.0，76 个）优先 + GTM（GTCEu 1.20.1，42 个补齐）合并，保留 `gt5` / `gtm` 子源；
  颜色运行时 `ui::color_util::liftForDarkUi(color_hex)` 计算并缓存，与 JSON `ui_color_hex` 单测对拍；多形态按元素记忆（`f` / `F`、`:form`）；
  `fluidicon=cell` 默认，可 `:set fluidicon=droplet`；3D 球体仍 CPK。
- **U8 GT 数据单源**：只新增 `assets/data/gt_elements.json`（由 `references/data/gt-merged-elements.json` 派生，`schema: atomotheca.element-series.v1`），
  不改 `elements.json`；`chemistry/GtMaterialTable` 加载校验并缓存固定 `std::array<GtResolved,119>`；`ui/color_util`、`ui/material_icon` 不 include glad（`material_icon` 只收 `ImDrawList*`）。
  详见 [gt 计划](atomotheca-ui-plans/gt-periodic-table/plan-gt-periodic-table-ui.md)。

### 原子浏览约定 F1–F6（2026-12-25，阶段 F 起按用户要求采纳）

- **F1 状态边界**：新增 `app::AtomViewOptions`（`app_state.h` 的 `inline g_atomView`）存 `animateElectrons / animSpeed / shellGapScale /
  shellGaps[8] / focusShell / schematicPaper` 与 `g_atomTime`；`AtomState` 仍只存 `z / charge / view / showAtom3D`（D23 / D11 不破）。
- **F2 默认不破坏**：`shellGapScale = 1.0`、`shellGaps[2..7] = 1.0` 时层半径与 D24 等距公式逐位一致，既有 30 条 `--dump*`（含 `--dump-atom3d`）逐字不变；
  默认 `animateElectrons = true`（3D 原子模型里电子默认运动，可 `:anim off` 暂停）；默认 2D `paper`（白底黑线课本卡片），可 `:set schematic=theme`。
- **F3 纯函数分层**：`scene/atom_motion.{h,cpp}`（层半径 `computeShellRadii`、电子位姿 `electronPose`，无 GL / ImGui）与
  `ui/schematic_layout.{h,cpp}`（2D 几何，不 include ImGui / glad）；`ui/atom_view_2d.cpp` 只负责绘制，`scene/atom_scene` 只消费结果；
  动画只在 3D 原子模型可见时推进，只更新电子实例子区间（≤ 118 个），**不重建 VAO / 球网格 / 着色器**，热路径无每帧分配。
- **F4 2D 示意图**：核圆内写 `+Z`（核电荷不随离子电荷变化）；右侧同心弧线（约 ±55°）表示各电子层，层电子数写在相邻弧线（核圆为第 0 条边界）的间隙中间；
  支持 1–7 层、离子与 0 电子（H⁺ 只画核圆）；数据仍走 `displayedShells` / 引擎（与 `--dump-shells`、3D 同源）；不画电子点；
  D26 吸收阶段目标层弧线与数字用光子色高亮；`--dump-schematic <sym|Z> [charge]` 输出与图面数字一致。
- **F5 间距与聚焦**：`shellGapScale`（0.5..2.0）缩放最外层距离；`shellGaps[n]`（0.25..4.0）为第 n−1 → n 层的间距倍率（默认 1）；
  `focusShell`（0 = off）聚焦某层时高亮该层、隐藏内层壳层与电子（保留核）；`[` / `]` 循环聚焦上一 / 下一层；切元素 / 电荷后越界自动夹紧或清除。
- **F6 命令与帮助**：`:anim [on|off]`、`:shell <n|off>`、`:shellscale <n> <0.25..4.0>`、`:shellscale reset`、
  `:set electronanim=on|off`、`:set animspeed=<0.25..3.0>`、`:set shellgap=<0.5..2.0>`、`:set schematic=paper|theme` 全部登记进 `CommandSpec` 单一表，
  自动进入 `:help` 与补全；错误统一英文 `E:`；旧快捷键与 E 的 `Esc` 优先级不变。

### 与用户原始化学计划的主要校正（备查）

| 项 | 原始附件 / 旧习惯 | 本仓库采用 | 依据 |
|---|---|---|---|
| 元素数据现状 | 「21 个元素」 | **36 个元素（H–Kr），14 字段** | `assets/data/elements.json` |
| `charge` 符号 | 「负值 = 阳离子」 | **正值 = 阳离子（失电子），负值 = 阴离子（得电子）**（Fe²⁺ → 24 电子） | 既有 `IonInfo` / `AtomState` / D22–D26 约定 |
| v2 schema | 只列 11 个新字段 | **保留** `atomic_mass` / `neutron_count` / `cpk_color` / `common_ions` | 3D 原子核、CPK、NaCl 依赖 |
| 离子按钮 / 常见离子 | 删 `ions` | `common_oxidation_states` 生成按钮，`common_ions` 留作半径/中文名查询表 | D5 |
| 排布式 | 上标串 | **统一 ASCII** | ImGui 默认字体 + D26 控制台约定 |
| 过渡期数据 | 直接改 `elements.json` | 先用 `elements.v2.json`，D33 再替换并删除 | 旧 UI 在 D28–D32 仍需运行 |
| 文件名 | `OrbitalState.h` | 小写 snake_case，`namespace chemistry` | 仓库风格 |
| 轨道选择 | 存进 `AtomState` | 存 `ui::OrbitalState` | D23 规则：`AtomState` 只放「看哪个原子」 |
| CLI | `--dump-element` | 过渡期使用；D33 起并回 `--dump` 并删除 | 避免两个名字 |
| 数据来源文档 | `docs/data-sources.md` | 新建 `docs/` | 仓库尚无 `docs/` |

---

## 4. 架构与模块边界

### 现有分层（D21–D27）

```
main.cpp ─→ app / ui / render
ui       ─→ app / scene / orbital          （渲染数据靠参数注入，不 include render）
scene    ─→ data / orbital                 （只算变换，不碰 GL / ImGui）
render   ─→ scene/draw_item.h              （唯一碰 glad 的层，仅 main/shader/renderer 可 include glad）
data     ─→ 无（除 nlohmann/json）
orbital  ─→ 无（不 include glad / ImGui）
```

- 全局状态集中在 `app/app_state.h`（C++17 `inline` 变量）；`AtomState` 是「看哪个原子」唯一来源（z / charge / view）。
- 化学数据只放 `assets/data/*.json`，C++ 里禁止硬编码大段化学数据。
- 注释中文、标识符英文；控制台 / 报错 / 对话框输出全英文 ASCII。
- 完整分层铁律、渲染约定与排错表见仓库根目录 [AGENTS.md](../AGENTS.md)。

### D28 起新增 `src/chemistry/`

```text
src/chemistry/
├── orbital_state.h          # 只含 POD 结构体，无依赖
├── element_database.h/.cpp  # 加载 elements.json、查询、校验、分类推导、getActiveDatabase
├── aufbau_order.h/.cpp      # Madelung 排序、容量、rank
├── electron_config.h/.cpp   # 填充、例外补丁、泡利/洪特展开、字符串、按电荷修正、缓存
└── transition.h/.cpp        # 从 orbital/element.* 迁入的 D26 跃迁/色带/激发目标
assets/data/elements.json    # D33 起为 v2 schema（118 元素 + exceptions）
assets/data/elements.v2.json # D28–D32 过渡文件（D33 删除）
docs/data-sources.md         # 新目录：118 元素字段来源 / 取舍 / Lr 争议说明
.dev/build_elements.py       # 新：生成 elements.json（数据块 + 校验输出）
tests/test_chemistry.cpp     # 数据层单测，不链接 glad/glfw/imgui
```

依赖方向（单向，不许回指）：

```text
ui / scene / app  ──▶  chemistry/electron_config.h  ──▶  chemistry/aufbau_order.h
                              │
                              └──────────▶  chemistry/element_database.h
```

硬约束：

- `chemistry/` 不 include `<glad/glad.h>`、不 include ImGui、不感知窗口，连 glm 都不需要。
- `ui/`、`scene/` 只 include `chemistry/electron_config.h`（及必要的 `transition.h`），
  **不解析 JSON**，不直接读 `elements.json` 的细节。
- 全局数据改成 `inline chemistry::ElementDatabase g_elements;` + `inline chemistry::ElectronConfigEngine` 或
  `g_engine`（由 `app::preloadDatabases()` 初始化后 `setActiveDatabase`）。
- 既有 `orbital/shape.*`、`orbital/cloud.*` 留在 `orbital/`（几何与点云数学不是元素数据）。

### 阶段 E / P 新增模块（D43 起，按 atomotheca-ui-plans；阶段 F 模块见下）

```text
src/app/
├── mode.{h,cpp}            # Mode 枚举、Esc 决策纯函数、模式转移（≤ 120 行）
├── command.{h,cpp}         # 命令解析、注册表、执行、补全、帮助文本（≤ 300 行）
├── command_table.cpp       # CommandSpec 表 + handler（≤ 260 行）
└── keymap.{h,cpp}          # Normal / Command / Edit 键 -> Action 纯函数（≤ 120 行）
src/ui/
├── theme.{h,cpp}           # 色板 / 字体 / 间距、applyTheme、常用绘制（≤ 150 行）
├── shell.{h,cpp}           # 唯一 UI 入口 drawShell()：状态栏、命令行、浮层栈、动作执行（≤ 420 行）
├── startup.{h,cpp}         # 启动页（~ 列、标题、5 项菜单）（≤ 220 行）
├── panel_registry.{h,cpp}  # PanelId / PanelSpec 表、开关状态、z 序（≤ 180 行）
├── panel_switcher.{h,cpp}  # Panels & Views 选择器（过滤 / 键盘）（≤ 160 行）
├── output_view.{h,cpp}     # Output 浮层（滚动文本）（≤ 120 行）
├── molecules_panel.{h,cpp} # 示例分子列表 + 打开 + 新建（≤ 160 行）
├── settings_panel.{h,cpp}  # :set 的图形版（≤ 160 行）
├── help_panel.{h,cpp}      # 由命令表生成的帮助（≤ 140 行）
├── color_util.{h,cpp}      # P：RGB/hex、liftForDarkUi、borderAlphaFor、混合（≤ 120 行）
├── material_icon.{h,cpp}   # P：16×16 逻辑网格矢量材料图标（≤ 300 行）
└── periodic_full_view.{h,cpp} # P：全屏周期表 + 260px 侧栏详情（≤ 280 行）
src/chemistry/GtMaterialTable.{h,cpp} # P：gt_elements.json 加载 / 校验 / 缓存（≤ 260 行）
assets/data/gt_elements.json           # P：GTNH 2.9.0 + GTM 合并 118 元素
tests/test_command.cpp / test_mode.cpp / test_gt_palette.cpp
```

### 阶段 F 原子浏览增强新增 / 修改（D50–D56）

```text
src/app/atom_view_state.h         # AtomViewOptions + inline g_atomView 声明（无 GL / ImGui）
src/scene/atom_motion.{h,cpp}     # computeShellRadii + electronPose 纯函数（无 GL / ImGui）
src/ui/schematic_layout.{h,cpp}   # 2D 课本式示意图布局几何（纯数学 POD，不 include ImGui / glad）
src/ui/atom_view_2d.cpp           # 改画课本式示意图（删除旧同心圆 / 电子点绘制）
src/scene/atom_scene.{h,cpp}      # 层半径接 computeShellRadii；记录电子实例子区间
src/render/renderer.cpp           # 动画帧只 glBufferSubData 电子段（不重建 VAO / 网格 / 着色器）
src/app/app_state.h               # inline g_atomView、g_atomTime（不复制 AtomState 字段）
src/ui/control_panel.cpp          # 阶段 E 面板壳内 ATOM VIEW 分组（运动 / 速度 / 层距 / 层列表 / 聚焦 / Reset）
src/app/command*.cpp / keymap.*   # :anim / :shell / :shellscale / :set 新键；[ / ] 聚焦层
tests/test_atom_view.cpp          # 新增 CTest 组 atom_view（半径 / 电子位姿 / 2D 布局 / 离子计数）
```

依赖方向（保持单向）：

```text
main.cpp
  └─ ui/shell ──► ui/{startup, panel_registry, panel_switcher, output_view, theme, ...面板}
                   ├─► app/command ──► app/cli ──► chemistry / data
                   ├─► app/mode / app/keymap（纯逻辑）
                   └─► ui/{control_panel, periodic_table, energy_diagram, orbital_panel, cloud_panel, atom_view_2d}
  └─ render（不变）

F：ui/atom_view_2d ──► ui/schematic_layout（纯函数）
   scene/atom_scene / render/renderer ──► scene/atom_motion（纯函数，无 GL / ImGui）
   app/command_table ──► app/atom_view_state；render/renderer 只读 g_atomView / g_atomTime

P：ui/periodic_table ──► ui/{color_util, material_icon}
   ui/periodic_full_view ──► ui/periodic_table（共享格子绘制）
   main ──► chemistry/GtMaterialTable ──► JSON
```

- `app/command`、`app/mode`、`app/keymap`、`chemistry/GtMaterialTable`、`ui/color_util`、`ui/schematic_layout`、`scene/atom_motion` 不 include ImGui / glad / GLFW；`ui/*` 不 include glad；
  `ui/material_icon` 只收 `ImDrawList*` 与基础几何参数，不碰状态。
- 命令动作（打开文件、改电荷、切视图等）通过 `Shell` 调既有 `app` 函数，不直接碰渲染。
- 阶段 F 的 `scene/atom_motion` / `ui/schematic_layout` / `app/atom_view_state` 按上表分层；阶段 G 新增 `src/editor/`（`molecule_editor` 纯逻辑，不碰 ImGui / GL；`molfile_writer` 在 `data/` 或 `editor/`，按 G 当天计划定）；阶段 H 扩展现有 `data/crystal*` 与 `scene/ionic_scene`。

---

## 5. 接口契约（D28 写进头文件，之后只加不改）

```cpp
// src/chemistry/orbital_state.h
#pragma once
struct OrbitalState {
    int  ml = 0;            // 磁量子数 -l..+l
    bool spinUp = false;    // ↑
    bool spinDown = false;  // ↓
};

// src/chemistry/element_database.h
#include <array>
#include <optional>
#include <string>
#include <vector>

namespace chemistry {

struct IonInfo {            // 既有 D22 能力保留：Shannon 半径 + 中文名
    int         charge = 0;
    double      radiusPm = 0.0;
    std::string nameZh;
};

struct ElementMeta {
    int         Z = 0;
    std::string symbol;           // "Fe"
    std::string nameEn;           // "Iron"
    std::string nameCn;           // "铁"
    int         period = 0;       // 1..7
    int         group = 0;        // 1..18；f 区按附件填 3（占位，布局不能按 group 查 f 区）
    char        block = 's';      // 's' | 'p' | 'd' | 'f'
    std::optional<float> electronegativity; // Pauling；缺失 nullopt
    std::optional<float> covalentRadius;    // Å
    std::optional<float> vdwRadius;         // Å
    std::vector<int>     commonOxidationStates;
    // ---- 保留的既有字段（D7）----
    double       atomicMass = 0.0;
    int          neutronCount = 0;          // 最常见同位素中子数；3D 核用
    std::array<float, 3> cpkColor {{ 1.f, 1.f, 1.f }};
    std::vector<IonInfo> commonIons;        // 可空；NaCl 晶体 / 离子半径用
    int massNumber() const { return Z + neutronCount; }
};

struct Subshell {
    int n = 0;
    int l = 0;                  // 0=s 1=p 2=d 3=f
    int rank = 0;               // 0 起，按 (n+l, n, l) 升序
    int capacity() const { return 2 * (2 * l + 1); }
};

class ElementDatabase {
public:
    bool loadFromFile(const std::string& path, std::string* error = nullptr);
    const ElementMeta* findByZ(int z) const;
    const ElementMeta* findBySymbol(const std::string& sym) const; // 大小写不敏感
    int  parseInput(const std::string& symbolOrZ) const;           // "O"/"o"/"8" -> 8；失败 -> 0
    const std::vector<Subshell>& exceptionsFor(int z) const;       // 无覆盖返回空
    const std::vector<ElementMeta>& elements() const;
    std::size_t size() const;
    bool empty() const;
    std::string categoryOf(const ElementMeta&) const;              // D4 派生分类（UI 着色/详情）
private:
    std::vector<ElementMeta> elements_;
    // 例外：Z -> 补丁列表（{n,l,electrons}，rank 在查询时补）
};

void setActiveDatabase(const ElementDatabase* db);
const ElementDatabase* activeDatabase();

// src/chemistry/aufbau_order.h
std::vector<Subshell> aufbauSubshells();   // 19 项，函数内静态缓存
int capacityOfL(int l);                    // 2(2l+1)
int shellCapacity(int n);                  // 2n²

// src/chemistry/electron_config.h
struct SubshellResult {
    Subshell key;
    int electrons = 0;
    std::vector<OrbitalState> orbitals;    // 固定 2l+1 个
};

struct ElectronConfigCacheStats {         // D37：命中统计（只计 charge == 0）
    long long hits = 0;
    long long misses = 0;
};

struct ElectronConfigResult {
    ElementMeta meta;                      // 值拷贝，生命周期自包含
    int charge = 0;                        // D36 新增：正 = 阳离子，负 = 阴离子
    std::array<int, 8> shellElectrons{};   // 下标 [n]，n=1..7；[0] 恒 0
    std::vector<SubshellResult> subshells; // 按 rank 升序；中性只列 electrons > 0 的，
                                           // 阳离子保留被剥空的亚层（electrons = 0，供能级图画 4s 空行）
    std::string configText;                // ASCII："1s2 2s2 2p4"（D10）
    std::string configAscii;               // 与 configText 同值，保留字段名兼容测试
    int totalElectrons = 0;
    bool valid = false;
    std::string error;
};

class ElectronConfigEngine {
public:
    explicit ElectronConfigEngine(const ElementDatabase& db);
    // charge == 0 走缓存后拷贝返回；charge != 0（离子）每次现算、不缓存。
    ElectronConfigResult compute(const std::string& symbolOrZ, int charge = 0) const;
    ElectronConfigResult computeByZ(int z, int charge = 0) const;
    // D37：charge=0 的缓存（固定 119 格 std::array，不扩容，返回指针稳定）
    // 越界或数据库无此元素返回 nullptr，不计入 hits / misses。
    const ElectronConfigResult* getCachedByZ(int z) const;
    // 统计：--dump-cache-stats 用
    ElectronConfigCacheStats cacheStats() const;
private:
    const ElementDatabase& db_;
    static constexpr int kCacheSlots = 119;   // 下标 = Z，0 空置
    mutable std::array<std::optional<ElectronConfigResult>, kCacheSlots> cache_{};
    mutable long long cacheHits_ = 0;
    mutable long long cacheMisses_ = 0;
};

// 便捷入口（用 activeDatabase()）
ElectronConfigResult computeElectronConfig(const std::string& symbolOrZ, int charge = 0);

} // namespace chemistry
```

**`charge` 语义**：

- **正值 = 阳离子**（失去 `charge` 个电子）：按「最外层优先」失电子，`n` 大的先失，`n` 相同 `l` 大的先失。
  Fe²⁺ 从 `3d6 4s2` 先失 4s 两个 → `3d6`；Fe³⁺ 再失 1 个 3d → `3d5`。
- **负值 = 阴离子**（得到 `|charge|` 个电子）：按 Aufbau 顺序继续填；O²⁻ → `2p6`。
- 失电子数超过可用电子、或 `|charge| > 8` → `valid=false`、`error` 非空（UI 提示，不改状态）。
- 规则实现位于 `ElectronConfigEngine::compute(..., charge)` / `computeByZ(..., charge)`（D36 起与中性填充同一趟计算，`kMaxAbsCharge = 8`）；D33 的 `applyIonCharge` / `computeIonByZ` / `computeIonConfig` 过渡适配已删除。界面侧电荷夹紧范围 `AtomState::addCharge` 为 `[-4, Z]`，超过 ±8 时周期表详情红字提示 invalid、能级图清空行，不改状态。
- 缓存（D37）：`ElectronConfigEngine` 内部固定 119 格 `std::array<std::optional<ElectronConfigResult>, 119>`（下标 = Z，0 空置），只缓存中性 `charge == 0`；`getCachedByZ(z)` 首访 miss 计算并 emplace、之后 hit 返回 `const ElectronConfigResult*`，数组不扩容所以指针稳定；越界或未知 Z 返回 `nullptr` 且不计统计。全局共享实例为 `app_state.h` 的 `g_configEngine(g_elements)`（引擎持有元素库引用，元素库只在启动时加载一次），周期表详情 / 能级图 / 2D 视图 / 控制面板中性路径只取指针、不构造临时引擎不拷贝 `subshells`，离子才现算一份临时结果。

**跃迁（D9）**：`chemistry/transition.h` 保留 D26 同名接口，只把 `Subshell` / `ElementMeta` 类型与命名空间换掉；
`kernel` 不变（Rydberg + `transitions.json` 查表），行为逐字不变。

### UI / 命令 / GT 周期表契约（D43 起，详细见计划原文）

```cpp
// app/command.h（草案，D45 落地）
namespace app {
enum class CommandCategory { File, Panel, Dump, Set, Edit, Crystal };
enum class Stage { Now, Edit, Crystal };
enum class ActionKind {
    None, OpenFile, OpenDialog, OpenPanel, CloseTop, ShowSwitcher,
    SetCharge, SelectElement, SetView, SetModel, SetLabels, SetRotate,
    SetOrbital, SetCloud, SetCrystal, LoadMolecule, Quit, GoStartup,
    Output, EnterEdit, ExitEdit, SetOption, Undo, Redo,
    SetPalette, SetForm, OpenFullView   // 阶段 P 追加
};
struct CommandAction { ActionKind kind = ActionKind::None; int iarg = 0; float farg = 0.0f; std::string sarg; };
struct CommandResult { bool ok = true; std::string message; std::string output; CommandAction action; };
struct CommandSpec { const char* name; const char* abbrev; const char* args; const char* desc; CommandCategory category; Stage stage; };
class CommandRegistry {
public:
    static const std::vector<CommandSpec>& specs();
    static CommandResult execute(const std::string& line);
    static std::vector<std::string> complete(const std::string& line);
    static std::string helpText(const std::string& topic);
};
} // namespace app
```

- 命令表 / 键位 / 模式 / `ShellState` / `PanelSpec` 字段见 Vim 计划 §6.3、§7.1、§8、§9；
  完整命令别名与错误文案（`E: unknown command` / `E: ambiguous command` / `E: argument required` 等）见 §6.2–6.3。
- GT 周期表（P）数据契约：`assets/data/gt_elements.json`（`schema: atomotheca.element-series.v1`，`series: gt-merged`，118 条 Z 连续；
  `color_hex / ui_color_hex / color_source / forms_source / forms[] / gt5 / gtm`）、`GtMaterialTable::loadFromFile`、`colorFor / formsFor / defaultForm`、
  `color_util::{rgbFromHex, liftForDarkUi, borderAlphaFor, lighten, darken, mix}`、`drawMaterialIcon` 签名与命令 `:palette` / `:form` / `:table [panel|full]` / `:set fluidicon`
  见 [GT 计划](atomotheca-ui-plans/gt-periodic-table/plan-gt-periodic-table-ui.md) §1.2–§4。
### 阶段 F 原子浏览接口（D50 落地）

```cpp
// src/app/atom_view_state.h（app_state.h 中 inline AtomViewOptions g_atomView;）
struct AtomViewOptions {
    bool  animateElectrons = true;
    float animSpeed        = 1.0f;                     // 0.25..3.0
    float shellGapScale    = 1.0f;                     // 0.5..2.0，最外层距离倍率
    std::array<float, 8> shellGaps {{ 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f }}; // 下标 2..7：n-1 -> n 层间距
    int   focusShell       = 0;                        // 0 = 不聚焦；1..7
    bool  schematicPaper   = true;                     // 默认白底黑线课本卡片；:set schematic=theme 可改
};
// src/scene/atom_motion.h（不 include glad / ImGui）
struct ShellSpacing { float gapScale = 1.0f; std::array<float, 8> gaps {{ 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f }}; };
struct ShellRadii   { std::array<float, 8> radius {}; int count = 0; };
ShellRadii computeShellRadii(int shellCount, float rFirst, float rOuter, const ShellSpacing&);
// 默认 gaps=1 / gapScale=1 时与 D24 公式 rFirst + (rOuter-rFirst)*(n-1)/(N-1) 逐位一致
struct ElectronPose { glm::vec3 position { 0.0f }; };
ElectronPose electronPose(int shellN, int index, int count, float radius, float timeSec, float speed);
// 轨道平面 / 相位由 (shellN,index) 黄金角确定性生成；ω_n = kBaseSpeed / sqrt(n)；|position| == radius
// src/ui/schematic_layout.h（纯数学，不 include ImGui / glad）
struct SchematicLayout {
    float centerX = 0.0f, centerY = 0.0f, nucleusRadius = 0.0f;
    int   shellCount = 0;
    std::array<float, 8> arcRadius {};      // 下标 1..shellCount
    std::array<float, 8> countAnchor {};    // 每层数字所在中间半径
    float boxWidth = 0.0f, boxHeight = 0.0f;
};
SchematicLayout computeSchematicLayout(float width, float height, int shellCount);
```

- 命令补充（进 `CommandSpec` 单一表）：`:anim [on|off]`、`:shell <n|off>`、`:shellscale <n> <0.25..4.0>`、`:shellscale reset`、
  `:set electronanim=on|off`、`:set animspeed=<0.25..3.0>`、`:set shellgap=<0.5..2.0>`、`:set schematic=paper|theme`；
  错误 `E: no shell 9` / `E: invalid value: 3.0`。键位：Normal 下 `[` / `]` 循环聚焦能层。
- 2D 示意图语义：核圆文字 `+Z`（Z 为原子序数，不随离子电荷变化）；每层弧线约 ±55°；数字为该层电子数（`displayedShells`）；
  0 电子只画核圆；吸收阶段目标层弧线与数字用光子色高亮。
- 阶段 G 的 `MoleculeEditor`（原子 / 键 / 选中 / 撤销栈）与 `molfile_writer` 接口在 D62 前补到对应头文件；阶段 H 的晶体 JSON 扩展在 D69 前补 schema。

---

## 6. 数据文件 schema（v2）

```json
{
  "schemaVersion": 2,
  "elements": [
    {
      "Z": 8,
      "symbol": "O",
      "name_en": "Oxygen",
      "name_cn": "氧",
      "period": 2,
      "group": 16,
      "block": "p",
      "atomic_mass": 15.999,
      "neutron_count": 8,
      "cpk_color": [1.0, 0.13, 0.0],
      "electronegativity": 3.44,
      "covalent_radius": 0.66,
      "vdw_radius": 1.52,
      "common_oxidation_states": [-2, -1],
      "common_ions": [
        { "charge": -2, "radius_pm": 140, "name_zh": "氧离子" }
      ]
    }
  ],
  "exceptions": {
    "24": [
      { "n": 3, "l": 2, "electrons": 5 },
      { "n": 4, "l": 0, "electrons": 1 }
    ],
    "29": [
      { "n": 3, "l": 2, "electrons": 10 },
      { "n": 4, "l": 0, "electrons": 1 }
    ]
  }
}
```

约定：

- **不存** `electronConfiguration` / `subshells` / `ions` / `category`（分类由 D4 推导；排布由引擎算）。
- 缺失数值写 `null`（`electronegativity` / `covalent_radius` / `vdw_radius`），解析为 `std::nullopt`，
  UI 显示 `—`，**不许用 0 代替缺失**。
- `common_oxidation_states`：1–118 全填（可为 `[]`）；按「常见程度从低到高/来自来源表」排序并去重。
- `common_ions`：继承现有 36 元素的数据（`charge` / `radius_pm` / `name_zh`），其余元素可为 `[]`。
- `exceptions`：键是 Z 的十进制字符串；值是 `{n,l,electrons[,note]}` 补丁数组。
  清单（20 个）：24 Cr、29 Cu、41 Nb、42 Mo、44 Ru、45 Rh、46 Pd、47 Ag、57 La、58 Ce、
  64 Gd、78 Pt、79 Au、89 Ac、90 Th、91 Pa、92 U、93 Np、96 Cm、103 Lr。
  Lr 的基态排布有争议（`5f14 6d1 7s2` vs `5f14 7s2 7p1`）：本轮采用 `5f14 6d1 7s2` 并加 `note`；
  其余 19 个无争议，写进单测。
- 校验（loader，报错定位到 `elements[i].字段名` / `exceptions[Z][k]`）：
  Z ∈ 1..118 且不重复；symbol 不重复且 1–2 字母；period ∈ 1..7；group ∈ 1..18（f 区 = 3）；
  block ∈ {s,p,d,f} 且与 `(period, group)` 不矛盾；`neutron_count >= 0`；`cpk_color` 3 个 0..1 浮点；
  `common_oxidation_states` 每项 |x| ≤ 8 且不重复；`common_ions` 电价不重复、radius_pm ≥ 1 或 0；
  可空字段必须是 number 或 null；`schemaVersion == 2`。

---

## 7. 验证与回归策略

### 三层验证

| 层 | 手段 | 触发时机 |
|---|---|---|
| 数据层 | 不依赖 OpenGL 的独立测试程序 + 断言（CTest） | 改 `chemistry/` / `data/` / `orbital/element` / molfile |
| 场景层 | 纯函数输出比对（`--dump*` 的实例/球/壳层数量、坐标） | 改 `scene/*` 或数据 |
| 渲染层 | 2026-12-19 晚授权后可自行启动 GUI 截图自检（截完关进程，图存 devlog `screenshots/`）；预期结果仍写进当日原理文档 | 改渲染状态、着色器、UI |

### 每日收工前检查

1. 新增数据文件能否被加载器拒绝错误输入，并指出下标 / 字段（P 起含 `gt_elements.json` 的非法颜色 / form 白名单校验）。
2. 新功能在 2D 与 3D 下数值一致（电子数、电荷、层电子数、距离）。
3. 窗口缩到 800×600 是否仍可用（UI 重做后按阶段 E 四档检查：1440×900 / 1280×720 / 800×600 / 640×480）。
4. `ctest --test-dir build --output-on-failure` 是否全绿（E 收口起应含 `command` / `mode` 两组；F 加 `atom_view` 共 6 组；P 起加 `gt_palette`）；没跑就说没跑。
5. 既有 `--dump*` 输出是否回归（功能日允许格式变化但必须在文档写明；`:dump*` 用英文，CLI 保持中文）；阶段 F 起同时回归 `--dump-schematic`。
6. `grep -rnE "^[[:space:]]*#[[:space:]]*include[[:space:]]*<glad" src/` 恰好 3 行；
   `chemistry/`、`data/`、`scene/`、`orbital/`、`app/command`、`app/mode`、`app/keymap`、`ui/color_util`、`ui/schematic_layout` 无 glad / ImGui。
7. 源码字符串字面量非 ASCII 扫描为 0（D26 规则；阶段 E / F / P 的 UI 文案与 GT 详情保持英文 ASCII）。
8. 新增 GL 调用不在 Web 黑名单（`glPolygonMode`、`glLineWidth(>1)` 等），详见 [backlog.md](backlog.md)「Web 差异清单」。
9. 编译 0 告警（`cmake --build build -j$(nproc)`）；推送后看 CI 两平台是否绿。
10. UI 日（E / F / P）：`WantCaptureKeyboard` / `WantCaptureMouse` 闸生效（命令输入或浮层上不触发相机旋转与原子拾取）；
    面板默认关闭、旧快捷键全部可达；`main.cpp` 不增长（E 收口后 ≤ 220 行）；阶段 F 还要检查 `[` / `]` 与命令输入不冲突。

> Web / wasm 编译验证随 Web 一起冻结到阶段 I（D75+）；D27 已实测通过，原理见 devlog 分支
> `principles/day27-wasm编译实现原理.md`，差异清单见 [backlog.md](backlog.md)。

### 验证矩阵（单测必须覆盖，排布式用 ASCII）

| 输入 | 排布式（按 n 排序） | shellElectrons[1..7] | 关键轨道断言 |
|---|---|---|---|
| O / 8 / "o" | `1s2 2s2 2p4` | 2, 6 | 2p: ↑↓ ↑ ↑ |
| Fe / 26 | `1s2 2s2 2p6 3s2 3p6 3d6 4s2` | 2, 8, 14, 2 | 3d: ↑↓ ↑ ↑ ↑ ↑；4s: ↑↓ |
| Cr / 24 | `…3d5 4s1` | 2, 8, 13, 1 | 3d: 5×↑；4s: ↑ |
| Cu / 29 | `…3d10 4s1` | 2, 8, 18, 1 | 3d: 5 对；4s: ↑ |
| Pd / 46 | `…4d10` | 2, 8, 18, 18, 0 | 5s 不出现在 subshells |
| Au / 79 | `…4f14 5d10 6s1` | 2, 8, 18, 32, 18, 1 | 6s: ↑ |
| La / 57 | `…5d1 6s2` | 2, 8, 18, 18, 9, 2 | 4f 不出现 |
| Gd / 64 | `…4f7 5d1 6s2` | 2, 8, 18, 25, 9, 2 | 4f: 7×↑ |
| U / 92 | `…5f3 6d1 7s2` | 2, 8, 18, 32, 21, 9, 2 | 5f: ↑ ↑ ↑ |
| Fe²⁺ | `…3d6` | 只测总数 24 | 3d: ↑↓ ↑ ↑ ↑ ↑ |
| Fe³⁺ | `…3d5` | 只测总数 23 | 3d: 5×↑ |
| O²⁻ | `1s2 2s2 2p6` | 只测总数 10 | 2p: 3 对 |
| "Xx" | invalid | — | error 非空 |

外加三条全局断言：

1. `aufbauSubshells().size() == 19`，容量和 = 118，`rank(4s) < rank(3d)`。
2. 遍历 1..118：`valid && totalElectrons == Z && Σ shellElectrons == Z`。
3. 每个 `OrbitalState` 不出现 `!spinUp && spinDown`（不许只填 down）；且 `orbitals.size() == 2l+1`。

**阶段 F 新增纯函数验证**（`tests/test_atom_view.cpp`，不链 glad / GLFW / ImGui；`--dump-schematic` CLI 回归）：

- `computeShellRadii` 默认参数与 D24 公式逐位一致；只改 `shellGaps[n]` 时第 n 层以内半径不变、外侧按公式变化；`gapScale` 缩放最外层；非法值 clamp。
- `electronPose` 任意时刻 `|position| == radius`；经过 `2π / ω_n` 回到初始位姿；同一 `(shellN, index)` 结果确定、无随机；内层角速度大于外层。
- `computeSchematicLayout` 在 640×480 / 800×600 / 1440×900 画布内：U(7 层) 弧线半径严格递增且不出盒；
  O(2 层)、O²⁻(2,8)、Fe³⁺(2,8,13)、H⁺(0 层) 层数与 `--dump-shells` / `--dump-schematic` 一致；数字锚点位于相邻边界中间。
- 既有 30 条 `--dump*` 与 D42 基线逐字节一致；`--dump-atom3d` / `--dump-shells` 输出不变。

### 迁移与清理清单（D33、D42、D49、D56、D61、D68、D74 各查一次；D33、D42 已过一遍）

| 检查项 | 通过标准 | D33 结果 | D42 结果（2026-12-25） |
|---|---|---|---|
| 旧模块 | `grep -rn "orbital/element" src tests` 为空（D33 后） | 通过 | 通过（空） |
| JSON 访问 | `grep -rnE "include.*nlohmann" src/` 只剩 `chemistry/element_database.cpp`、`chemistry/transition.cpp`、`data/crystal_loader.cpp` | 通过（`transition.cpp` 按 D9 迁入） | 通过（3 个文件） |
| UI 解析 | `grep -rn "json::" src/ui src/scene` 为空 | 通过 | 通过（空） |
| 第二份洪特实现 | 能级图 / 轨道面板里没有电子计数 / 配对循环（`splitElectrons` 删除） | 通过（D39：`splitElectrons` / `paired` / `single` 已删，箭头读 `OrbitalState`） | 通过（`splitElectrons` 仅头注释 2 处；`energy_diagram.cpp` 仅图例文本/注释） |
| 字符串拼接 | 排布式只在 `chemistry/electron_config.cpp` 生成 | 通过（`formatFillOrder` 复用） | 通过（`configText = buildConfigText(...)` 只在 `electron_config.cpp`；其余只读） |
| 旧字段 | `elements.json` 无 `subshells` / `electronConfiguration` / `ions` / `category` | 通过 | 通过（无匹配） |
| 控制台 ASCII | 源码字符串字面量非 ASCII 扫描为 0（D26 规则） | 通过 | 通过（`TOTAL 0`） |
| 分层 | glad include 恰好 3 行；`chemistry/`、`data/`、`scene/`、`orbital/` 不 include glad / ImGui；`chemistry/` 不 include glm | 通过 | 通过（3 行；低层仅注释提及；`chemistry/` 无 glm include） |
| 测试 | `ctest` 含 `chemistry_data`；`mv_data` 不链 glad / GLFW / ImGui | 通过（3/3） | 通过（3/3：6457 + 48 + 28170；3 个测试均只链 `mv_data`） |
| 遗留临时文件 | `assets/data/elements.v2.json`、`--dump-element` 在 D33 后不存在 | 通过（`--dump-aufbau` / `--dump-config` / `--validate-elements` 同步删除） | 通过（文件与命令均不存在） |
| UI 结构（D49 起） | 旧面板 `Begin/End` 残骸与重复状态已删；只有一份 `ShellState`；`main.cpp` 只调 `ui::shell::drawShell`；命令表 / 面板注册表单一来源；命令 / 模式 / 键位不 include ImGui / glad | — | 待 D49 |
| 原子浏览（D56 起） | 旧 2D 同心圆 / 电子点绘制已删；层半径与电子位姿只由 `scene/atom_motion` 计算；2D 布局只在 `ui/schematic_layout`；1–7 层 / 0 电子 / 离子有单测；`--dump-schematic` 与 `--dump-shells` 同源；动画热路径无每帧堆分配、不重建 VAO | — | 待 D56 |
| GT 素材（D61 起） | 不引入 GTNH/GTCEu 贴图（全部 `ImDrawList` 矢量）；`gt_elements.json` 单源；详情 / tooltip 无中文；3D 球体仍 CPK；`elements.json` 未改 | — | 待 D61 |

### 修 bug 的固定流程

1. 先写最小复现场景（能写成测试的就写成测试）
2. 确认它在当前代码上**确实失败**
3. 改代码
4. 确认它通过
5. 跑一遍其他用例，确认没回归

跳过第 2 步，就会出现「以为是这个原因，改完看起来好了，其实只是换了种坏法」。

**明确不做的验证**：GPU 单元测试（跨驱动不可靠）、UI 自动化点击（ImGui 无稳定测试接口）、覆盖率数字。
（2026-12-19 晚授权后，开发期截图做界面自检不再禁止。）

---

## 8. 技术债与行数预算

### `main.cpp` 行数预算

| 节点 | 上限 | 说明 |
|---|---|---|
| D21（基线） | 368 行 | 已达成 |
| D27（当前） | 246 行 | 已达成（≤ 300 规划值） |
| D33 | 不明显增长 | 化学引擎切换不应把调度塞进 main |
| D38 | ≤ 246 行 | 周期表 / 详情都在 ui/ |
| D49 | ≤ 220 行 | UI 重做后 main 只调用单一 `ui::shell::drawShell` |
| D56 / D61 / D68 / D74 | ≤ 220 行 | 阶段 F / P / G / H 不往 main 回流调度逻辑（F 的选项在 `app_state` / `scene`；P 只在启动时加一次 `GtMaterialTable` 加载；G/H 由新模块承担） |

行数是**上限**，不是目标：不接受为凑行数把逻辑塞进别的文件而不分层。

### 已知技术债（与本轮相关）

| 问题 | 现状 | 计划 |
|---|---|---|
| `renderer.cpp` 1222 行 | 三个 pass 共用一个 `Resources` | 独立重构，不在 D28–D74 强制 |
| `elements.json` 只到 Kr（Z=36） | **已解决（D33）**：118 元素 schema v2 + 20 例外 | 周期表 118 格布局已上线（D34），f 区两行见 `periodic_table_layout.h` |
| 能级图自带洪特分配 | **已解决（D39）**：`LevelRow` 持引擎 `SubshellResult`，方框箭头读 `OrbitalState`；UI 只留布局与跃迁瞬时显示 | 完成 |
| 元素数据是存储的 `subshells` | **已解决（D30–D32）**：规则计算 + 例外补丁 | 完成 |
| 离子排布走 D33 过渡适配 | **已解决（D36）**：电荷修正并入 `compute(..., charge)`，适配函数已删除；`\|charge\| > 8` 返回 invalid | 完成 |
| 配置无缓存 | **已解决（D37）**：`ElectronConfigEngine` 119 格固定数组缓存中性结果，`getCachedByZ` 指针稳定；离子仍现算不缓存 | 完成 |
| 周期表 18×7 / 小屏布局限制 | **已解决（D34）**：118 格（主表 18×7 + 镧系 / 锕系两行）、格子宽自适应、窄格只显示符号并可横向滚动；800×600 下窗口仍会盖住控制面板（可拖动）| **阶段 E**（D47 统一面板壳 + 默认关闭）与 **阶段 P**（D59 宽度 `min(720, W−24)`；D61 全屏视图 60×56 + 侧栏） |
| 3D 核外电子静止 / 能层间距固定 / 2D 非课本式 | 电子固定在球面 Fibonacci 点上，层半径等距不可调，2D 画同心圆 + 电子点（旧玻尔视图） | **阶段 F（D50–D56）**：电子轨道运动 + 暂停 / 调速、层距缩放 / 逐层 / 聚焦、2D 课本式示意图（核圆 `+Z` + 弧线 + 层数）+ `--dump-schematic`；默认输出不变 |
| 没有 f 轨道形状 | `ShapeKind` 只到 d；D41 亚层列表已能选到 f 亚层并提示 `f shape not implemented yet`（不绘制） | 阶段 A–H 仍只做数据 / 能级 / 轨道列表；7 个 f 形状放 [backlog.md](backlog.md) |
| 轨道固定在分子中心、点云只有氢样径向函数 | 教学近似 | 后续化学方向再评估，不在 D28–D74 |
| UI 常驻面板 / 无模式 / 命令与 CLI 两套逻辑 | 旧布局按 1100×700 摆放，`Esc` 退出程序；无命令模式 | **阶段 E（D43–D49）**：Vim 式 Shell、命令表与 CLI 共用 `app/cli` 格式化、`Esc` 改面板选择器 / `:q` 退出、面板默认关闭 |
| 周期表仅 Textbook 一类配色 / 无 GT 数据 | 现有 `elements.json` 无 GT 颜色与材料形态 | **阶段 P（D57–D61）**：`gt_elements.json` + `GtMaterialTable` + Textbook/GregTech 切换 + 多形态 + 全屏视图 |
| Web / WASM 交互层 | 已实测内置示例与快捷键；缺文件导入/导出、触控、小屏、部署 | **冻结到阶段 I（D75+）**，见 [backlog.md](backlog.md) |
| 异常捕获 | Emscripten 默认 `DISABLE_EXCEPTION_CATCHING=1`，当前内置数据合法无影响 | Web 接入外部文件时评估 `-fexceptions` |
| 中文 UI 缺字形 | ImGui 默认字体不含中文 | 已定英文 ASCII（U6；阶段 E / F / P 不打包中文字体，`name_cn` 不进 UI）；需要中文另排在阶段 I 之后 |
| 其余（`picking.h` 位置、`AppState`/`UiState` 边界、透明排序近似等） | 见 [AGENTS.md](../AGENTS.md)「技术债」 | 非本轮主线 |

---

## 9. 风险与回退

| 风险 | 影响 | 处理 |
|---|---|---|
| 118 条理化数据有误 | 教学可信度 | 来源写 `docs/data-sources.md`；抽查 10 个；可疑值填 `null` 并标 TODO，不编造 |
| Lr 等争议排布 | 单测误判 | 仅 19 条无争议写入严格单测；Lr 单独一条标注来源，不算「错误」 |
| 例外表写成整体替换 | 电子数对不上 | D2 写死补丁；校验 `Σ == Z` 兜底 |
| 迁移丢 D26 跃迁 / D25 晶体 / D24 核 | 功能回退 | 能力底线 + D33 回归既有全部 `--dump*` 命令 + 四面板预期结果；`common_ions`/`neutron_count`/`cpk_color` 保留 |
| 过渡数据期旧 app 读到新格式 | 启动就坏 | D8：双文件隔离，旧 `elements.json` 不动到 D33 再整体替换 |
| 周期表 18 列在 800×600 太挤 | 不可用 | 小尺寸只显示符号；640×480 允许降级；阶段 E D47 统一面板壳 + 阶段 P D59 宽 `min(720, W−24)` / D61 全屏视图 |
| 缓存引用失效（容器扩容） | 悬空引用 | 固定 `std::array<optional, 119>` 不扩容；`optional` 内对象地址在引擎生命周期内稳定（D37 已落实，`--dump-cache-stats` 校验） |
| UI 重做丢功能 / 误改渲染 | 回归 | 阶段 E / F / P 功能保全清单逐项过；渲染/拾取逻辑不改；`ctest` + `--dump*` 回归；不自动截图，写预期结果 |
| 新 UI 与 Web 不适配 | 阶段 I 返工 | D48 做三档响应式 + HiDPI；Web 仍冻结到阶段 I（D75+）再按 Vim Shell 适配键盘 / 触控 / 软键盘；原生 ImGui + 自算布局，不依赖 docking 分支 |
| 数据整理 / UI 重做超时 | 顺延 | 允许 D32、D43–D74（及 F/P/G/H 各功能日）顺延 0.5–1 天，不压缩验收标准 |
| 工作树 Web 改动被误提交 | 混入无关变更 | 见下方「工作树冻结项」；每天收尾只 `git add` 当天文件，**禁止 `git add -A`** |

**阶段 F（原子浏览增强）专项风险**

| # | 风险 | 对策 |
|---|---|---|
| F-R1 | 动画每帧重建场景 / 上传整个实例缓冲导致卡顿 | 仅更新电子子区间（≤ 118 实例，约 4 KB/帧）；不重建 VAO / 球网格 / 着色器；不在热路径分配；暂停或 2D 时不上传 |
| F-R2 | 每帧 `glBufferSubData` 与 WebGL2 兼容 / 新 GL 调用 | 复用现有实例 VBO 子区间更新，不引入新 GL 调用；阶段 I 解冻后再在浏览器实测 |
| F-R3 | 层距 / 逐层缩放后壳层超出相机或越界 | `shellGapScale` clamp 0.5..2.0、`shellGaps` clamp 0.25..4.0；外层变化后可 `G` 适配；默认参数逐字复现 D24 |
| F-R4 | 聚焦外层时误隐藏核 / 影响拾取 | 仅隐藏内层壳层与电子；核与聚焦层照常；切元素 / 电荷后 `focusShell` clamp；`N` / `E` 独立 |
| F-R5 | 2D 示意图 7 层在 640×480 溢出 / 数字压线 | 纯布局函数按画布 clamp 层间距与字号；三档尺寸 + U（7 层）单测；核内 `+118` 自动缩字 |
| F-R6 | 旧 2D 跃迁语义 / 离子数据丢失 | 继续用 `displayedShells` 与引擎（O / O²⁻ / Fe³⁺ / H⁺ 单测）；吸收阶段目标层光子色高亮；`--dump-schematic` 对拍 |
| F-R7 | 默认参数改变旧 `--dump-atom3d` / 30 条回归 | 半径公式默认与 D24 逐位一致；旧 30 条 `--dump*` 逐字回归；新增 `--dump-schematic` 基线 |

**阶段 E（Vim Shell）与 P（GT 周期表）专项风险**（完整见计划原文）

| # | 风险 | 对策 |
|---|---|---|
| R1 | `Esc` 语义变更破坏旧习惯（原来 Esc 退出程序） | 启动页、Help、README 明确 `:q` 退出；Normal 下 Esc 逐层取消 / 关浮层 / 开选择器；D49 收口检查提示文案 |
| R2 | 命令输入时 `hjkl` 同时触发相机旋转 | 统一走 `WantCaptureKeyboard`；Command 模式 `input.cpp` 不路由相机键；`test_mode` 覆盖 |
| R3 | ImGui `InputText` 与 `Tab` / `Up/Down` 冲突 | 用 `InputTextCallback` 拦截；补全列表打开时由 Shell 处理 Tab；历史由回调接管 |
| R4 | 中文输出在 ImGui 里缺字形成方框 | `:dump*` 用 `Lang::En` 英文标签，CLI 保持中文；不把中文放进 UI（U6） |
| R5 | 命令表与 CLI 逻辑漂移 | 共用 `app/cli::format*`；单测比对 `:dump` 与 `--dump` 关键数值；CLI 逐字回归 |
| R6 | 面板浮层重叠 / 丢焦点 | `PanelSpec` 表 + 初始位置 + clamp + 单实例 + z 序栈；点击面板不穿透 |
| R7 | 启动页 / Shell 在 Web 或小屏不可用 | 纯 ImGui、不依赖 GL；尺寸 clamp；四档实测；阶段 I 再补触控 |
| R8 | 新文件堆进 `shell.cpp`，行数膨胀 | 按 §4 预算拆分；`shell.cpp` ≤ 420，各面板独立文件；`main.cpp` ≤ 220 |
| R9 | 拖拽文件与启动页冲突 | drop 回调直接加载并切 Normal；清启动页状态 |
| G1 | 旧 GTCEu 视觉稿与新 GTNH 数据不一致 | 文档与计划顶部标明旧稿仅布局参考；数值 / 配色以 `references/data/` 与运行时统计为准 |
| G2 | 16×16 小图标发虚 / 糊 | 整数逻辑网格 + 1 px 轮廓；先 26 px 验收再压 18 px；`ImDrawList` 矢量不接贴图 |
| G3 | 深色元素（H、C、Si）在深底上看不见 | 图标用 `liftForDarkUi` 提亮色；边框 α 按亮度提高；详情保留原始 `color_hex` |
| G4 | 多形态状态与源切换不同步 | `selectedForm` 只存偏好 key，渲染 / 命令都经 `resolveForm(Z)`，失效自动回退默认；单测覆盖 |
| G5 | GT 数据 / 图标素材版权与体积 | 不搬 GTNH/GTCEu 的 LGPL 贴图，全部自绘；`gt_elements.json` 为唯一新增数据文件；加载失败降级 Textbook 并在 Output 给一次警告 |
| G6 | `:table full` 与旧快捷键 / `Esc` 冲突 | 全屏是 `ShellState` 视图状态而非新模式；`Esc` 优先级在 `mode::decideEsc` 扩展并加 `test_mode` 用例 |

---

## 10. 版本、发布与交付

### 版本号规则（2026-12-13 定稿，2026-12-19 / 2026-12-25 更新阶段映射）

发版**时机**灵活（你说「今天这些够一次发布」就发），但**号段**有硬规矩：

1. **第一位**：阶段 A–D 为 `0.x`（A `0.3` / B `0.4` / C `0.5` / D `0.6`）；**阶段 E 收口即 `1.0.0`**
   （用户 2026-12-26 确认「UI 做完就是 1.0.0」）；阶段 F 起继续 `1.x`（`1.1.0` 起）；全部阶段与顺延项完成后的最终收口默认 `2.0.0`。
2. **第二位**：
   - `0.x` 阶段映射：A `0.3`、B `0.4`、C `0.5`、D `0.6`；
   - `1.x` 起按阶段顺序 minor +1：**E `1.0`、F `1.1`、P `1.2`、G `1.3`、H `1.4`**；Web 走独立 `web-v1.5.0` 线（阶段 I，D75+）。
   阶段一换，minor 立刻进位、patch 归零。阶段 P（GT 周期表专项）不再留在 `0.7.x`，改为在 F 之后独立 `1.2.x`：
   阶段 F 收口 `1.1.0` → 阶段 P 收口 `1.2.0`（它是 Vim Shell 之上的专项扩展）。
3. **第三位 = 这个阶段的第几次发布**：从 `.0` 起，每次发版 +1，只增不减、**永不复用**。
   中途提前发版消耗一个 patch 号，收口日发「下一个未用号」（阶段 A：D24 发 `0.3.1` → 收口 `0.3.2`）。
   节奏（UI 完成即 1.0）：阶段 E `1.0.0`（D49）→ 阶段 F `1.1.0`（D56）→ 阶段 P `1.2.0`（D61）→ 阶段 G `1.3.0`（D68）→ 阶段 H `1.4.0`（D74）→ 阶段 I `web-v1.5.0`（D75+）→ 最终 `2.0.0`。

操作层硬要求：

- 发版前先 `git tag --sort=-v:refname | head -5` 核对下一个未用号；**已发过的号不能回收**。
- `CMakeLists.txt` 的 `project(VERSION x.y.z)`、**tag 名**、当天/覆盖各天 `releasenotes/dayNN-主题.md` 的 `version` 三者必须一致；
  tag 前缀 `v`（桌面）或 `web-v`（Web 线）。
- 一次 Release 覆盖多天时，这些天的 `releasenotes/dayNN-主题.md` 全填**同一个**版本号，CI 按 `dayNN` 文件名顺序拼成一篇。
- 跨阶段的功能日（不打算发版的日子）仍填 `version: pending`，避免被下一个 tag 一次吸进去。
- **版本号唯一来源是 `CMakeLists.txt` 的 `project(VERSION x.y.z)`**（经 `APP_VERSION` 打印），
  绝不拿天数当版本号（历史坑：`0.14.0` 配 `v0.2.0`）。
- **预发布 tag**（如 `v0.7.0-alpha1`）：`project(VERSION)` 只收点分整数（写 `0.7.0`），后缀写在同文件 `MV_VERSION_SUFFIX`（如 `"-alpha1"`，正常发布留空），拼成 `MV_VERSION_STRING` 供 `APP_VERSION` 与 configure 摘要；`--version` 打印 `v0.7.0-alpha1`。CI 对 tag 截掉 `-xxx` 后缀后按 `0.7.0` 匹配 `releasenotes` 的 `version`；`build.yml` 只把含 `-beta` / `-rc` 的 tag 标为 GitHub prerelease，`-alpha` 需在 Release 页手动勾选；预览 tag 不占用收口号（阶段 E 收口仍 `1.0.0`）。
- 门槛不降：CI 两平台绿、本地编译零告警、GUI 预期结果写清、文档与 `releasenotes/dayNN-主题.md` 已提交（且在打 tag 之前）。
- **git 权限（2026-12-19 晚更新）**：阶段 B 起用户授权代执行 `git add`（只列当天文件，禁止 `-A`）/ `commit` /
  `push origin main|devlog`；**tag 仍由用户打**，不 force push、不改写已推送历史。`build.yml` 归用户维护，只有用户明确要求才改，
  改完说明改了哪几行与本地验证法。

### 两条发布线（不能混）

| 触发 | workflow | 产物 | 是否发 Release |
|---|---|---|---|
| push `main` | `build.yml` | Linux + Windows MSVC 两个桌面包 | 否，只编译验证 |
| tag `v*` | `build.yml` | 同上 | **是**，正文来自 `releasenotes/dayNN-主题.md` |
| push `main` / `workflow_dispatch` | `web.yml`（冻结中，D27 已建） | `molecule_viewer.{html,js,wasm,data}` 上传 artifact | 否，只验还能编过 |
| tag `web-v*` | `web.yml`（顺延） | wasm zip | 独立 Release（顺延） |

- **`build.yml` 里永远不出现 wasm 步骤**；桌面 `v*` tag 不会触发 `web-v*` 线，反之亦然。
- 2026-12-19：`build.yml` 移除 `windows-mingw` job（Windows 只发 MSVC 一份），`release.needs` 为 `[linux, windows]`；
  本地 MinGW 交叉编译（`cmake/toolchain-mingw64.cmake`）保留。
- Web 构建是可选目标，开关是工具链（`emcmake`）；`MV_BUILD_WEB` 只做防呆；完整说明见 [backlog.md](backlog.md)。

### 每天固定交付物（第 15 天以来的格式）

| 项 | 内容 |
|---|---|
| 代码 | 按原路径给全，改动的文件给「修改前 / 修改后」关键对比 |
| 文档 | 写在 **`devlog` 分支**（本地 worktree `../molecule-viewer-devlog`）：`principles/dayNN-<主题>.md`（原理 + commit 建议）、`releasenotes/dayNN-<主题>.md`、`screenshots/dayNN-<描述>.png`；本目录四份计划文件留在 main；「使用说明」已取消 |
| 包 | `molecule-viewer-dayNN.zip`（已被 `.gitignore`；不提交） |
| 提交 | 可复制的 commit message；代码进 main、文档进 devlog 分支，两边分开提交（`feat(...)` / `docs(devlog): ...`） |
| 验证 | 明确写「跑过什么、没跑什么」，不把推测写成已验证 |

- 原理文档 `principles/dayNN-主题.md` 末尾写「今日功能的变化与修改」（用户视角的能力增量、行为变化、命令行变化、本版不支持什么）与可复制的 commit 建议；GUI 视觉项写「预期结果」由用户自查。
- **`releasenotes/dayNN-主题.md` 每天写**：front matter `version` / `day` / `title`；正文用 `## 新增 / ## 改进 / ## 修复 / ## 已知限制`；
  非发版日 `version: pending`；收口日把上次发版后全部天数的 `version` 统一回填成目标版本号。
- 提交粒度：每天至少一条 `feat(chemistry): ...` / `feat(ui): ...` 在 main；文档单独一条 `docs(devlog): ...` 在 `devlog` 分支；
  收口日一条 `refactor(...)`；tag 打在 main 发版日最后一个 commit 上，且**该 commit 对应的版本说明必须已提交并 push 到 `origin/devlog`**（CI 打 tag 时从 `devlog` 分支读 `releasenotes/*.md`）。
- 2026-12-19 晚起授权开发期可启动 GUI 截图自检（用完关进程）；截图存 devlog 分支 `screenshots/`。
- **2026-12-20 起每天同步更新文档**：当天的代码提交同时更新 `README.md`（功能、操作、面板、命令行或目录结构有变化时；里面的 `--dump*` 示例须与实际输出一致）、main 的 `devlog/{milestone,dailyplan,generalplan}.md`、devlog 分支 `principles/dayNN-*.md`、`releasenotes/dayNN-*.md` 与根目录 `README.md` 索引，分别按分支提交推送。

### 工作树冻结项（D28–D74 不提交、不修改；到阶段 I 解冻）

截至 2026-12-19，工作树里除了计划文档与 `build.yml` 改动之外，还有：

- **Web 改动（冻结）**：`web/`、`.github/workflows/web.yml`、
  `CMakeLists.txt` 的 Web 段落、`AGENTS.md` 的 Web 段落、`src/app/input.cpp` 的 Web 微调；
  备份在 `~/.cache/mv-scripts/web-backup-20261219/`。
- 2026-12-25 新增的 UI 计划包 `devlog/atomotheca-ui-plans/` 是文档 / 参考（含数据 JSON、视觉稿 PNG、原型 HTML），不属于冻结的 Web 代码；随计划文档一并提交。
- ~~**`README.md` 既有未提交改动**~~（2026-12-20 已更新并提交；README 不再冻结，改为每天随功能同步更新并提交）。
- **日志与计划分属两个分支（2026-12-19）**：`devlog` 分支根目录只留 `README.md`、`.gitignore` 与 `principles/`（实现原理）、`screenshots/`（截图）、`releasenotes/`（发布说明，CI 读作 Release 正文）；使用说明已取消，旧日志在 git 历史里可查。本地 `git worktree add ../molecule-viewer-devlog devlog` 维护，改完 commit 并 `git push origin devlog`；main 的 `devlog/` 只保留四份计划文档 + `atomotheca-ui-plans/` 参考。打 `v*` tag 前必须确认 `origin/devlog` 已包含该版本的发布说明。
- 每天收尾只 `git add` 当天涉及的文件，**禁止 `git add -A`**；`build-web/`、`molecule-viewer-web.zip`、`devlog/*.zip` 已被 gitignore。
- **D49 收口后按计划做 F → P → G → H；Web 改动继续冻结到阶段 I（D75+）再解冻**，按 [backlog.md](backlog.md) 与 Vim Shell / 原子浏览增强重新排期。

---

## 11. 待确认事项（开工前可随时拍板）

> 2026-12-25 已按 `atomotheca-ui-plans/` 与用户新增要求同步计划；下列默认值已写进文档，如要改请在 D43 前说。

1. **阶段 E 形态**：已从旧「App Shell（顶栏 + 侧栏）」改为 **Vim 式 Shell**（无顶栏 / 侧栏、底部状态栏 + 命令行、启动页、`Esc` 面板选择器、`:q` 退出）；
   若仍想要网页 dashboard 式顶栏 / 侧栏，请在 D43 前说。其余已按 Vim 计划默认采纳：Q1 英文 ASCII（不加中文字体）、Q3 `Esc` 语义、Q4 旧快捷键全保留、Q5 无文件参数才显示启动页、Q6 Vim 命令名 + 直白别名都注册。
2. **字体（Vim Q2）**：默认 **JetBrains Mono Regular**（单文件约 300 KB，SIL OFL，放 `assets/fonts/` 并附许可证；大标题 / 状态栏最接近 Vim 稿）；
   备选 ImGui 内置 ProggyClean（0 字节，但大标题放大有锯齿）。D43 做 theme 时按确认结果定。
3. **排期与版本（Vim Q7 / GT P-Q1 / 新增阶段 F；已按用户 2026-12-26 确认）**：**E 收口即 `1.0.0`（D49，UI 完成即 1.0）** → F 原子浏览增强（D50–D56，`1.1.0`）→ P（D57–D61，`1.2.0`）→ G（D62–D68，`1.3.0`）→ H（D69–D74，`1.4.0`）→ I Web（D75+，`web-v1.5.0`）→ 最终 `2.0.0`；
   若 Web / 最终收口想用别的号，只改版本表与 `CMakeLists` 目标即可。
4. **GT 细节（GT 计划 P-Q2–P-Q6）**：按钮文案默认 `GregTech`（命令参数 `gregtech`，`gt` 为别名）；保留 `gt5` / `gtm` 子源切换；
   流体图标默认 `cell`（可 `:set fluidicon=droplet`）；全屏视图本期做（P5 `:table full`）；详情 / tooltip 只用 `name_en` 不显示中文名。
5. **f 轨道形状**：7 个 f 形状仍不在阶段 A–H（`ShapeKind` s/p/d 共 9 种）；属于 backlog，需要时另排。
6. **阶段 F 细节（默认值）**：3D 电子动画默认开启（`animateElectrons = true`，`dt ≤ 0.1 s` 累加，暂停保持相位，内层 ∝ `1/sqrt(n)` 快于外层）；
   层半径默认 `shellGapScale = 1.0`、`shellGaps = 1.0`（与 D24 逐字一致）；2D 示意图默认 `paper` 白底黑线（核圆 `+Z` 是核电荷，数字为 `displayedShells` 层电子数），
   可 `:set schematic=theme`；`[` / `]` 循环聚焦能层；新命令 `:anim` / `:shell` / `:shellscale` / `:set electronanim|animspeed|shellgap|schematic`。
7. **阶段 G / H 细节**：G 按 Vim 计划 §4.6（EDITOR 面板、放置平面、键级、撤销、`molfile_writer`）；H 按 §10.2（5 种晶体、`cell 1..3`、创建）；
   旧草案里的「磁性 / 成键 / 吸附」等未列入，若要加在 D62 前说。

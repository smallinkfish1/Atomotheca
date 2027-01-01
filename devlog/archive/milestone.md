# Atomotheca 里程碑（Milestone）

> 这份文件回答：**现在走到哪了、每个阶段的完成标准是什么、什么时候发什么版本**。
> 配套文档：
> - [generalplan.md](generalplan.md) —— 总纲与长期规则（架构、契约、schema、验证、版本规则、交付约定）
> - [dailyplan.md](dailyplan.md) —— D28–D74 逐日任务
> - [backlog.md](backlog.md) —— 阶段 I（D75+，Web）与顺延项（f 轨道形状、`2.0.0`）
> - [atomotheca-ui-plans/](atomotheca-ui-plans/README.md) —— 2026-12-25 UI 开发计划与视觉稿（Vim 式 Shell + GT 周期表）
>
> 2026-12-19 整理：取代已弃用的 `plan1.md` / `plan2.md` / `plan3.md`（旧版本保存在 git 历史里）。
> 2026-12-25 计划更新（第一次）：阶段 E 改为 Vim 式 Shell；新增阶段 P（GT 周期表）；F/G 提前并顺延 5 天；Web 后移。
> **2026-12-25 / 12-26 计划更新（第二次，按用户要求）**：在 E 与 P 之间新增阶段 **F「原子浏览增强」**（D50–D56，收口 **`1.1.0`**）；
> **UI 完成即 1.0.0**（2026-12-26 用户确认）：E `1.0.0`（D49）→ F `1.1.0` → P `1.2.0`（D57–D61）→ G 分子编辑器 `1.3.0`（D62–D68）→
> H 晶体创建 `1.4.0`（D69–D74）→ I Web（D75+，独立线 `web-v1.5.0`）；最终收口改为 `2.0.0`。Web 冻结期延长到阶段 I。
> 本目录的四个计划文件留在 `main`；每日原理 `principles/`、截图 `screenshots/`、发布说明 `releasenotes/` 在独立 `devlog` 分支（本地 worktree `../molecule-viewer-devlog`；「使用说明」已取消）。

---

## 当前位置（2026-12-26，阶段 E 进行中：D43–D45 完成；后续计划按 UI 计划包 + 原子浏览增强同步）

- 阶段 B 收口提交 `e4f45d6`（`feat(chemistry): 切换全部调用点到 chemistry 引擎并收口阶段 B（0.4.0）`），
  随后用户提交 README 更新并打 tag **`v0.4.0`**（`9e6a25f`，已推送）。
  发布说明 D28–D33 已全部回填 `0.4.0` 并推送 devlog 分支。
- 阶段 C 收口提交（D38，`chore(release): 阶段 C 收口（0.5.0）与数据来源/文档更新`），`CMakeLists.txt` 版本 **`0.5.0`**；
  D34–D38 五篇 `releasenotes` 已回填 `0.5.0` 并推送 devlog 分支，用户已打 tag **`v0.5.0`**（`932c4bb`）。
- 阶段 C 进度：D34（118 格周期表布局）、D35（元素详情面板）、D36（离子的电子排布）、D37（配置缓存与性能）、D38（阶段 C 收口 `0.5.0`）全部完成。
- 阶段 D 进度：D39（能级图读取 `OrbitalState`）、D40（能级图支持全部元素与能级交错）、D41（轨道选择列表由引擎生成）、D42（阶段 D 收口 `0.6.0`）全部完成；
  阶段 D 收口提交后 `CMakeLists.txt` 版本 **`0.6.0`**，D39–D42 四篇 `releasenotes` 已回填 `0.6.0` 并推送 devlog 分支，**用户已打 tag `v0.6.0`**（`d49983b`）。
- 阶段 E 进度（2026-12-26）：**D43–D45 完成**。D43 统一主题 `ui/theme.*`、Vim 式 Shell 骨架 `ui/shell.*`（全屏 `NoInputs` 壳 + 底部 32 px 状态栏 / 30 px 命令行、`ShellState`、默认背景 `#0D1118`、`main.cpp` 230 行），预览 tag `v0.7.0-alpha1` 已由用户打（`f5851d8`）。D44 启动页与 Startup 模式：`ui/startup.*`（`~` 列 + 字距标题 + 5 项菜单 + 键位提示，`j/k`、`Enter`、`1–5`、`;`、鼠标，`WantCapture*` 挡旧输入）、`ui/molecules_panel.*`（示例列表 / Open / New 占位）、前景 DrawList 底部两行、`ShellState{mode=Startup, startupIndex, commandReturn}`、最小 Command 态（Normal `;` 进 / `Esc` 回）、`applyStartupAction` 过渡接线、`main.cpp` 239 行，预览 tag `v0.7.0-alpha2` 已由用户打（`eca04c4`）。D45 模式状态机、命令解析与命令表：`app/mode.*`（`Mode{Startup,Normal,Command,Edit}` + `decideEsc` 7 级优先级 + `modeName`）、`app/command.*` + `app/command_table.cpp`（`CommandRegistry` 单一命令表 27 条、缩写 / 唯一前缀 / 双引号 / 错误 `E:`、`complete`、`helpText`）、`ui/command_line.*`（输入缓冲、Tab 补全、Up/Down 历史、Ctrl+U/W、块光标、候选弹窗）、`ui/shell_actions.*`（`panelOrder` 栈、`applyCommandAction` 落地 18 种动作、启动页菜单复用命令表）、`ui/shell.*`（`app::Mode` 驱动、`WantCaptureKeyboard/Mouse` 复刻旧键位、`:q` 退出、旧面板接回绘制；Esc 不再直接退出）、`app_state.h` 269 行、`main.cpp` 239 行；`MV_VERSION_SUFFIX "-alpha3"`（`--version` → `v0.7.0-alpha3`，预览 tag **待用户打**，阶段 E 收口 D49 仍升 `1.0.0` 并清空后缀）；D43–D45 发布说明均为 `version: 0.7.0`。下一个开发日 **D46**（参数补全、Output 浮层与 `:dump*`）。
- **2026-12-25 计划更新（第一次，未改代码）**：按用户提供的 [atomotheca-ui-plans/](atomotheca-ui-plans/README.md) 重排：
  - 阶段 E（D43–D49，`1.0.0`）由「App Shell（顶栏+侧栏）」改为 **Vim 式 Shell**（无顶栏/侧栏，底部状态栏 + 命令行，启动页、模式、`: ` 命令、`Esc` 选择器、面板浮层）；
  - 新增阶段 **P**（GT 周期表）：GT 双配色 / 16×16 矢量材料图标 / 多形态 / 全屏视图（GTNH 2.9.0 + GTM 1.20.1 合并数据）；
  - 原 F（Vim 式分子编辑器）与 G（晶体创建）顺延；Web 后移；见下方第二次更新后的最终排期。
- **2026-12-25 / 12-26 计划更新（第二次，按用户要求新增阶段 F、UI 完成即 1.0.0；未改代码）**：
  - 在阶段 E 与 P 之间新增阶段 **F「原子浏览增强」**（**D50–D56，`1.1.0`**）：3D 原子模型核外电子运动（可暂停 / 调速）、
    能层间距整体缩放 + 逐层调节 + 聚焦外层浏览、2D 原子结构示意图改为课本式（核圆 `+Z` + 右侧同心弧线 + 层电子数）；
  - **UI 完成即 1.0.0**（用户 2026-12-26 确认）：E `1.0.0`（D49）→ **F `1.1.0`（D56）** → P `1.2.0`（D57–D61）→ G 分子编辑器 `1.3.0`（D62–D68）→ H 晶体创建 `1.4.0`（D69–D74）→ I Web（D75+，`web-v1.5.0`）→ 最终 `2.0.0`；
  - 待确认项（字体 Q2、GT 按钮文案 P-Q2、阶段 F 细节等）见 [generalplan.md](generalplan.md) §11；默认值已写入计划，可随时改。
- 当前有效路线：**化学规则引擎与 118 元素（B，完成）→ 周期表补全（C，完成）→ 能级图/轨道接入（D，完成）→ Vim 式 Shell（E）→ 原子浏览增强（F）→ GT 周期表（P）→ 分子编辑器（G）→ 晶体创建（H）→ Web（I）→ 2.0.0**；
  D75+ 与顺延参考见 [backlog.md](backlog.md)。
- 工作树冻结项（D28–D74 不提交、不修改）：仅 Web 相关改动（`web/`、`web.yml`、`CMakeLists.txt` / `AGENTS.md` / `src/app/input.cpp` 的 Web 段落），**继续冻结到阶段 I（D75+）**，详见
  [generalplan.md](generalplan.md)「工作树冻结项」。**README.md 不再冻结**：2026-12-20 起每天随功能变化同步更新并提交。

## 阶段总表

| 阶段 | 天数 | 主题 | 版本段 | 收口日 | 状态 |
|---|---|---|---|---|---|
| A | D22–D27 | 原子与离子补完 | `0.3.x` | D27 | **完成**，已发 `v0.3.2` |
| **B** | **D28–D33** | **化学规则引擎与 118 元素数据** | `0.4.x` | D33 | **完成**，已收口并打 tag `v0.4.0`（`9e6a25f`） |
| **C** | **D34–D38** | **周期表补全与元素详情 / 离子** | `0.5.x` | D38 | **完成**，已收口并打 tag `v0.5.0`（`932c4bb`） |
| **D** | **D39–D42** | **能级图与轨道面板接入新引擎** | `0.6.x` | D42 | **完成**，已收口并打 tag `v0.6.0`（`d49983b`） |
| **E** | **D43–D49** | **Vim 式 Shell（启动页、模式、命令、面板浮层）** | `1.0.x` | D49 | **进行中**（D43–D45 完成），收口 `1.0.0` |
| **F** | **D50–D56** | **原子浏览增强（3D 电子运动、能层间距 / 聚焦、2D 课本式示意图）** | `1.1.x` | D56 | 待开始，收口 `1.1.0` |
| **P** | **D57–D61** | **GT 周期表专项（双配色、矢量材料图标、多形态、全屏视图）** | `1.2.x` | D61 | 待开始，收口 `1.2.0` |
| **G** | **D62–D68** | **Vim 式分子编辑器（Edit 模式）** | `1.3.x` | D68 | 待开始，收口 `1.3.0` |
| **H** | **D69–D74** | **晶体 / 晶胞与离子化合物创建** | `1.4.x` | D74 | 待开始，收口 `1.4.0` |
| **I** | **D75+** | **Web / WebAssembly 网页版（独立线 `web-v1.5.0`）** | `web-v1.5.0` | 待定 | 顺延到阶段 H 之后 |
| 最终 | 待定 | `2.0.0` 最终收口 | `2.0.0` | 最终 | 等全部完成后收口 |

> 2026-12-19 方向：先往**原子 / 结构化学**推进，补全周期表，再重做 UI；
> 2026-12-25 按 `atomotheca-ui-plans/` 更新：Vim 式 Shell → 原子浏览增强（新增）→ GT 周期表 → Vim 式分子编辑器 → 晶体创建 → Web；
> UI 完成即 1.0.0：E 1.0（D49）/ F 1.1 / P 1.2 / G 1.3 / H 1.4，默认值可随时调整。

---

## 各阶段目标与完成定义

### 阶段 A：原子与离子补完（D22–D27，已完成）

- 交付：元素数据 14 字段（36 元素 H–Kr、43 条离子记录）、`AtomState` 单一来源、2D 玻尔视图、3D 原子核与壳层、
  NaCl 离子晶体、电子跃迁示意（能级图点击激发 + 2D 跳层 + 3D 闪光）、`app/window.*` 抽离、`main.cpp` 412→246 行、
  `tests/` 首次进 CTest（2 组 915 断言）。
- 版本：`v0.3.1`（D24 提前）、`v0.3.2`（D27 收口；D25–D27 三份发布说明同填 `0.3.2`）。
- 后续补记（2026-12-19）：Emscripten 3.1.69 实际编过 wasm 并无头 Chromium 实测可运行；改动冻结未提交。

### 阶段 B：化学规则引擎与 118 元素数据（D28–D33，已完成，`0.4.0`）

- **目标**：把「电子排布」从存储数据变成规则计算结果，元素数据从 36 扩到 118，旧 `orbital/element.*` 退场。
- **完成定义（实际验收）**：D33 已删除过渡命令 `--validate-elements`（由 `ctest` 3 组与 `--dump` 统一报告取代）；
  `ctest` 3/3 全绿（`element_data` 6427 + `crystal_data` 48 + `chemistry_data` 27211 checks）；
  `--dump O` 显示新报告（`1s2 2s2 2p4` + 电负性/共价与范德华半径/氧化态/`subshells` 条带图/离子详情）；
  30 条既有 `--dump*` 命令回归（退出码全一致、非预期格式差异 0）；`main.cpp` 仍 246 行；构建 0 warning。
- **关键交付**：`src/chemistry/{orbital_state.h, element_database.*, aufbau_order.*, electron_config.*, transition.*}`、
  `assets/data/elements.json`（v2 schema，118 条 + `exceptions`）、`docs/data-sources.md`、`.dev/build_elements.py`、
  `tests/test_chemistry.cpp`；旧 `orbital/element.*`、`elements.v2.json`、4 个过渡命令已清理。
- **收口版本**：`0.4.0`（D28–D33 六篇发布说明同填 `0.4.0`）。
- **文档目录**（devlog 分支）：阶段总览 `principles/day28-33-化学引擎.md` + 逐日 `principles/day28-*.md` ~ `day33-*.md`；`releasenotes/day28-*.md` ~ `day33-*.md` 全填 `0.4.0`；截图放 `screenshots/`。

### 阶段 C：周期表补全与元素详情 / 离子（D34–D38，收口 `0.5.0`）

- **目标**：118 格完整周期表（含镧系 / 锕系两行）、元素详情、离子排布、配置缓存。
- **完成定义**：能点中 1–118 任意元素；选 O 看到完整静态属性与 `1s2 2s2 2p4`；Fe²⁺ / Fe³⁺ / O²⁻ 排布正确；
  热路径不再每帧重算（缓存命中、指针稳定）。
- **关键交付**：`ui/periodic_table.*` 118 格布局 + 详情 + 氧化态按钮（由 `common_oxidation_states` 生成）、
  `chemistry/electron_config.*` 离子排布与 `getCachedByZ`、`--dump-table` 新基线。
- **文档目录**（devlog 分支）：阶段总览 `principles/day34-38-周期表补全.md` + 逐日 `principles/day34-*.md` ~ `day38-*.md`；`releasenotes/day34-*.md` ~ `day38-*.md`。

### 阶段 D：能级图与轨道面板接入新引擎（D39–D42，收口 `0.6.0`）

- **目标**：删除能级图自己的电子填充 / 洪特逻辑，轨道面板的可选亚层来自引擎；所有元素都能画。
- **完成定义**：Fe / Cr / U 的能级图箭头与排布式一致，能级图可滚动；轨道下拉随元素与电荷变化；
  全仓库只有一份洪特实现。
- **关键交付**：`ui/energy_diagram.*` 改读 `chemistry::SubshellResult` 与 `rank` 排序、滚动定位 HOMO；
  `ui/orbital_panel.*` 亚层列表由引擎生成（选择状态在 `ui::OrbitalState`，不进 `AtomState`）。
- **文档目录**（devlog 分支）：阶段总览 `principles/day39-42-能级图与轨道接入.md` + 逐日 `principles/day39-*.md` ~ `day42-*.md`；`releasenotes/day39-*.md` ~ `day42-*.md`。

### 阶段 E：Vim 式 Shell（D43–D49，收口 `1.0.0`）

- **目标**：按 `atomotheca-ui-plans/vim-ui/plan-vim-ui.md` 把当前「按 1100×700 摆的多个浮动 ImGui 面板」重做成 **Vim 式 Shell**：
  无顶栏、无侧栏；3D 视口占满窗口；底部只有 32 px 状态栏 + 30 px 命令行；启动页（`~` 列 + 大标题 + 5 项菜单）；
  模式状态机 `Startup / Normal / Command / Edit`（Edit 仅骨架）；`: ` 命令解析 / 补全 / 历史；Panels & Views 选择器（Normal 下 `Esc`）；
  Output 浮层与 `:dump*`；现有面板套统一壳并默认关闭；`hjkl` 旋转等 Vim 键位；Help；基础 `:set`；三档响应式（1440×900 / 800×600 / 640×480）。
- **约束**：
  - 仍用 Dear ImGui `v1.90.9` 非 docking 分支，**不引入 docking 分支 / 新第三方库 / 中文字体包**；字体按 Q2 待确认（默认 JetBrains Mono，单文件 OFL）。
  - UI 文案英文 ASCII；`:dump*` 英文标签，`--dump*` CLI 保持中文并逐字回归。
  - **有意变更**：Normal 下 `Esc` 不开程序退出，按优先级取消选中 / 关闭浮层 / 打开选择器；退出用 `:q` / `:qa`；`/` 打开选择器过滤，`?` 开 Help。
  - 旧快捷键 `Tab P L O C A V I N E Space +/- Ctrl+O` 全部保留；面板默认关闭；功能保全清单每项可达。
  - 所有位置由 `io.DisplaySize` 推导；`main.cpp` ≤ 220；`grep glad` 恰好 3 行；`ctest` 含新增 `command` / `mode` 两组。
- **完成定义**：7 张视觉稿对应画面与功能逐项通过（预期结果 + 用户自查）；`ctest` 5 组全绿；`--dump*` 回归逐字一致；版本 `1.0.0`。
- **关键交付**：`app/{mode,command,command_table,keymap}`、`ui/{theme,shell,startup,panel_registry,panel_switcher,output_view,molecules_panel,settings_panel,help_panel}`、`app/cli` 的 `Lang` 格式化、`tests/test_command.cpp` / `test_mode.cpp`、现有面板套壳。
- **文档目录**（devlog 分支）：阶段总览 `principles/day43-49-Vim式UI.md` + 逐日 `principles/day43-*.md` ~ `day49-*.md`；`releasenotes/day43-*.md` ~ `day49-*.md`。

### 阶段 F：原子浏览增强（D50–D56，收口 `1.1.0`）

- **目标**：按用户 2026-12-25 要求，在 Vim 式 Shell 与 GT 周期表之间补足原子浏览体验：
  1. **3D 核外电子运动**：3D 原子模型里每个电子沿确定性轨道平面绕核运动（内层快外层慢），可开关 / 调速 / 暂停保持相位；
  2. **能层距离可调**：整体外层距离缩放 `shellGapScale` + 逐层间距倍率 `shellGaps[2..7]`（默认 1.0 与 D24 等距公式逐字一致），
     并支持**聚焦某层**（高亮该层、隐藏 / 淡化内层）以看清 18 / 32 电子的外层；
  3. **2D 原子结构示意图重做**：改为课本式（核圆内 `+Z`，右侧同心弧线，弧线间隙标注每层电子数，参考用户截图），
     支持 1–7 层、离子、0 电子（H⁺）与 D26 跃迁高亮；默认 `paper` 白底黑线，可 `:set schematic=theme`。
- **约束**：
  - `AtomState` 仍只存 `z / charge / view / showAtom3D`；视图选项放 `app::AtomViewOptions g_atomView`（`app_state.h`），不进 `AtomState`。
  - 新增纯逻辑：`scene/atom_motion.{h,cpp}`（层半径公式 + 电子位姿）、`ui/schematic_layout.{h,cpp}`（2D 几何），不 include glad / ImGui / GLFW。
  - 默认参数不破坏现状：`--dump-atom3d` / `--dump-shells` 等既有 30 条 `--dump*` 逐字不变；动画只更新电子实例（≤ 118 个），不重建 VAO / 网格 / 着色器；
  - UI 文案英文 ASCII（U6）；新命令进 `CommandSpec` 单一表并自动进 `:help`；响应式三档（1440×900 / 800×600 / 640×480）不溢出。
- **完成定义**：Fe / U 3D 电子持续运动可暂停 / 调速；层距 / 逐层缩放 / 聚焦可调可复原且默认输出不变；O / O²⁻ / Fe³⁺ / U / H⁺ 的 2D 示意图与 `--dump-schematic` 一致；
  `ctest` 6 组全绿（新增 `atom_view`）；旧 30 条 `--dump*` 逐字一致；版本 `1.1.0`。
- **关键交付**：`app/atom_view_state.h`、`scene/atom_motion.{h,cpp}`、`ui/schematic_layout.{h,cpp}`、改 `scene/atom_scene.*` / `render/renderer.cpp` / `ui/atom_view_2d.cpp` / `ui/control_panel.cpp` / `app/command*`、`--dump-schematic`、`tests/test_atom_view.cpp`。
- **文档目录**（devlog 分支）：阶段总览 `principles/day50-56-原子浏览增强.md` + 逐日 `principles/day50-*.md` ~ `day56-*.md`；`releasenotes/day50-*.md` ~ `day56-*.md`。

### 阶段 P：GT 周期表专项（D57–D61，收口 `1.2.0`）

- **目标**：按 `atomotheca-ui-plans/gt-periodic-table/plan-gt-periodic-table-ui.md`，在 Vim Shell 的 Periodic Table 面板上增加：
  Textbook（现有 10 类分类色）默认 + GregTech 模式（深色格 `#141A22`、元素色 1 px 边框、16×16 逻辑网格 `ImDrawList` 矢量材料图标、底部符号）；
  多形态切换（按元素记忆 `ingot / dust / cell / plasma / gem` 与 GTM `gas / liquid / fluid / plasma`，`f`/`F` 或 `:form`）；
  `cell` / `droplet` 两套流体图标（默认 `cell`，`:set fluidicon=droplet`）；`:palette`、`:table [panel|full]`、`:form`；
  全屏周期表视图（60×56 大格 + 260 px 侧栏）；GT5（GTNH 2.9.0，76 个）优先 + GTM（GTCEu 1.20.1，42 个补齐）合并数据，保留 `gt5` / `gtm` 子源。
- **约束**：不动 `assets/data/elements.json`；只新增 `assets/data/gt_elements.json`（由 references 的 `gt-merged-elements.json` 派生）；
  `chemistry/GtMaterialTable` 无 ImGui / glad；`ui/color_util`、`ui/material_icon` 无 glad；不搬 GTNH/GTCEu LGPL 贴图；3D 球体仍 CPK；详情 / tooltip 只用 `name_en`（英文 ASCII）。
- **完成定义**：数据单测 + 颜色对拍通过；图标 / 双配色 / 多形态 / 子源 / 全屏视图可用；1440×900 / 1280×720 / 800×600 / 640×480 不溢出；`--dump*` 回归通过；版本 `1.2.0`。
- **关键交付**：`assets/data/gt_elements.json`、`chemistry/GtMaterialTable.*`、`ui/{color_util,material_icon,periodic_full_view}.*`、`ui/periodic_table.*` GT 分支、`tests/test_gt_palette.cpp`。
- **文档目录**（devlog 分支）：阶段总览 `principles/day57-61-GT周期表.md` + 逐日 `principles/day57-*.md` ~ `day61-*.md`；`releasenotes/day57-*.md` ~ `day61-*.md`。

### 阶段 G：Vim 式分子编辑器（D62–D68，收口 `1.3.0`）

- **目标**：按 Vim 计划 §4.6 / §10.1，新增 `editor/` 数据层（`MoleculeEditor`：原子 / 键 / 选中 / 撤销栈，纯逻辑）与完整 Edit 模式：
  `:edit` / `:new` 进入，EDITOR 面板（`ADD ATOM: C N O H S`、`Now selecting: C1`、`BONDS`、`KEYS`）；放置（过原点垂直相机的平面）、选择 / 删除 / 移动；
  建键 / 删键 / 键级（1/2/3）；撤销 / 重做；`molfile_writer` 导出 `.mol`（V2000）并回读校验；3D 标签 `C1` / `C2` 与选中红圈。
- **完成定义**：编辑全流程（`a x c u r`）可用；导出后 `:open` 回读原子数 / 键数 / 坐标一致；编辑器单测全绿；`ctest` 全绿；版本 `1.3.0`。
- **文档目录**（devlog 分支）：阶段总览 `principles/day62-68-分子编辑器.md` + 逐日 `principles/day62-*.md` ~ `day68-*.md`；`releasenotes/day62-*.md` ~ `day68-*.md`。

### 阶段 H：晶体 / 晶胞与离子化合物创建（D69–D74，收口 `1.4.0`）

- **目标**：按 Vim 计划 §10.2，晶体 JSON 扩展（晶格矢量、分数坐标、电荷、多晶体索引）；晶胞线框与坐标轴（`GL_LINES`）；
  位点渲染 / 周期边界 / 离子半径比例；多晶胞 `cell 1..3` 与实例化；内置 5 种晶体（NaCl / CsCl / 金刚石 / 石墨 / 干冰）与切换；
  `:new crystal` / `:add ion` 创建晶胞。世界比例仍只由位点包围半径决定；周期近邻 `t ∈ {-1,0,1}³` 按距离分壳层。
- **完成定义**：5 种晶体可切换；NaCl 最近 Na–Cl 282 pm；3×3×3 NaCl 216 离子 ≥ 60 fps；空白晶胞可添加 2 个离子；`--dump-crystal` 覆盖 5 种；版本 `1.4.0`。
- **文档目录**（devlog 分支）：阶段总览 `principles/day69-74-晶体创建.md` + 逐日 `principles/day69-*.md` ~ `day74-*.md`；`releasenotes/day69-*.md` ~ `day74-*.md`。

### 阶段 I 与顺延项（D75+，待排期）

| 项 | 原位置 | 现状与说明 |
|---|---|---|
| Web / WebAssembly 网页版 | 旧 plan2 阶段 F（原 D50–D56，`web-v1.2.0`） | 现为**阶段 I（D75+，`web-v1.5.0`）**：D27 已本地编过 + 无头 Chromium 实测 + `web.yml` / `shell.html`（工作树冻结）；按 Vim Shell 重写触控 / 小屏 / 文件导入导出，并覆盖阶段 F 的可视化；细节见 [backlog.md](backlog.md) |
| 晶体与晶胞迭代 | 旧 plan2 阶段 B | **已提前为阶段 H（D69–D74）**；旧草案见 git 历史与 backlog 摘要 |
| 分子编辑器 | 旧 plan2 阶段 C | **已提前为阶段 G（D62–D68）**；新计划见 Vim 计划 §4.6 / §10.1 |
| f 轨道形状（7 个） | 旧计划未排 | 阶段 A–H 只做 f 数据与能级 / 轨道列表（形状 s/p/d 9 种）；需要时另排 |
| `2.0.0` 最终收口 | 原 `1.0.0` 最终收口 | `1.0.0` 已提前给阶段 E（UI 完成即 1.0）；等阶段 I 与顺延项完成后作为最终收口（默认 `2.0.0`） |

---

## 阶段收口门槛（每个阶段的最后一天都逐条过）

1. **功能与验收**：阶段完成定义逐条达到；新 GUI 视觉项把「预期结果」写进当日原理文档，由用户自查（**不自动启动 GUI 截图**）；
   既有能力底线不回归（2D 原子结构视图 / 3D 原子核 / NaCl / D26 跃迁 / CPK / 所有 `--dump*`）。
2. **构建与测试**：`cmake --build build -j$(nproc)` 零告警；`ctest --test-dir build --output-on-failure` 全绿；
   `grep -rnE "^[[:space:]]*#[[:space:]]*include[[:space:]]*<glad" src/` 恰好 3 行；
   `chemistry/`、`data/`、`scene/`、`orbital/` 不 include glad / ImGui，`chemistry/` 不 include glm；`ui/schematic_layout` 不 include glad / ImGui。
3. **回归与清理**：既有 `--dump*` 命令逐字回归（功能日格式变化须在文档写明）；源码字符串字面量非 ASCII 扫描为 0（D26 规则）；
   `--dump-schematic`（阶段 F 起）与既有基线一并回归；阶段 §清理清单逐项通过（见 [generalplan.md](generalplan.md)「迁移与清理清单」）。
4. **版本与文档**：`CMakeLists.txt` 升到阶段收口版本；本阶段所有天的 `releasenotes/dayNN-主题.md` 回填同一版本号；
   阶段总览 + 逐日原理写完；更新 [milestone.md](milestone.md) 进度快照与 `AGENTS.md` 当前进度；
   README 每天随用户可见功能 / 操作 / 命令 / 结构变化同步更新并提交（2026-12-20 起，不再只给建议）。
5. **提交与 CI**：发布说明 `releasenotes/dayNN-主题.md` 必须在打 tag 之前提交；push 后 CI（Linux + Windows MSVC 两平台）绿；
   tag 仍由用户打，授权开发期内 AI 按天 commit / push。
6. **行数预算**：`main.cpp` 246 行（D27 基线）——D33 不明显增长，D38 ≤ 246，D49 ≤ 220，阶段 E 收口后保持 ≤ 220（F/P/G/H 不回流调度逻辑）。

---

## 版本节奏（Tag 表）

| tag | 时间 | 内容 | 状态 |
|---|---|---|---|
| `v0.1.0` | Day 13 收尾 | 球棍/填充模型、文件解析、ImGui 面板、原子拾取（当时无发布说明，正文自动生成） | 已发 |
| `v0.2.0` | Day 18 收尾 + CI 修好 | 元素数据库、周期表、能级图、s/p 轨道 | 已发 |
| `v0.2.1` | Day 19 收尾后 | 五个 d 轨道、逐瓣索引区间、体积自检 | 已发 |
| `v0.2.2` | Day 20 收尾后 | 电子云点云、径向函数、相位染色、统计自检 | 已发 |
| `v0.3.0` | Day 21 收尾后 | 架构拆分：四层目录、`main.cpp` 2200→368 行、行为不变 | 已发 |
| `v0.3.1` | Day 24 收尾后（2026-12-13） | 原子视觉补完 D22–D24 三天合一 | 已发 |
| `v0.3.2` | Day 27 收尾后（2026-12-19） | 阶段 A 收口：离子化合物、电子跃迁、原子场景抽离 + CTest（含 D27 补记 wasm） | 已发 |
| `v0.4.0` | D33 收尾后（2026-12-19） | 阶段 B 化学规则引擎：v2 数据、Aufbau / ElectronConfig、118 元素、旧模块切换 | 已收口，已打 tag `v0.4.0`（`9e6a25f`） |
| `v0.5.0` | D38 收尾后（2026-12-20） | 阶段 C 周期表补全：118 格 + 镧系/锕系、元素详情、离子排布、缓存 | 已收口，已打 tag `v0.5.0`（`932c4bb`） |
| `v0.6.0` | D42 收尾后（2026-12-25） | 阶段 D 能级图与轨道面板接入新引擎：能级图全元素 / f 区 7 框 / 滚动定位 HOMO、轨道面板亚层列表读引擎 | 已收口，已打 tag `v0.6.0`（`d49983b`） |
| `v0.7.0-alpha1` | D43 收尾后（2026-12-26） | 阶段 E 预览：主题与 Shell 骨架（底部 32 px 状态栏 / 30 px 命令行、`#0D1118` 背景；旧面板 D47 接回） | 预览，已打 tag `v0.7.0-alpha1`（`f5851d8`） |
| `v0.7.0-alpha2` | D44 收尾后（2026-12-26） | 阶段 E 预览：启动页与 Startup 模式、Molecules 示例浮层、前景 DrawList 底部两行、最小 Command 态；Release 正文含 D43 + D44 | 预览，已打 tag `v0.7.0-alpha2`（`eca04c4`） |
| `v0.7.0-alpha3` | D45 收尾后（2026-12-26） | 阶段 E 预览：模式状态机与 `Esc` 7 级优先级、Command 命令行输入框（Tab 补全 / 历史 / Ctrl+U/W）、27 条命令表与动作落地、启动页复用命令表；Release 正文含 D43 + D44 + D45 | 预览，待用户打 tag |
| `v1.0.0` | D49 收尾后 | 阶段 E Vim 式 Shell：启动页、模式、命令、选择器、面板套壳、响应式 | 计划 |
| `v1.1.0` | D56 收尾后 | 阶段 F 原子浏览增强：3D 核外电子运动、能层间距缩放与聚焦、2D 课本式结构示意图、`--dump-schematic` | 计划 |
| `v1.2.0` | D61 收尾后 | 阶段 P GT 周期表：Textbook/GregTech 双配色、矢量材料图标、多形态、全屏视图 | 计划 |
| `v1.3.0` | D68 收尾后 | 阶段 G Vim 式分子编辑器：Edit 模式、放置 / 建键 / 撤销 / `molfile_writer` 导出 | 计划 |
| `v1.4.0` | D74 收尾后 | 阶段 H 晶体 / 晶胞与离子化合物创建：5 种内置晶体、多晶胞、创建 | 计划 |
| `web-v1.5.0` | 阶段 I（D75+，待排期） | Web / WebAssembly 网页版（独立 workflow，不进桌面发布线） | 顺延 |
| `v2.0.0` | 顺延（待定） | 最终收口（原 `1.0.0` 已提前给阶段 E：UI 完成即 1.0） | 顺延 |

> 版本号怎么数（A–D 为 `0.3`–`0.6`；阶段 E 收口即 `1.0.0`（UI 完成即 1.0）；之后 F 1.1 / P 1.2 / G 1.3 / H 1.4，第三位 = 阶段内第几次发布、已发过的号不复用）见
> [generalplan.md](generalplan.md)「版本号规则」。发版前跑 `git tag --sort=-v:refname | head -5` 核对下一个未用号。
> 自 2026-12-19 起桌面 CI 只保留 Linux + Windows MSVC 两平台（`windows-mingw` job 已从 `build.yml` 移除）。
> 预发布 tag（如 `v0.7.0-alpha1`）：`project(VERSION)` 写数字 `0.7.0`，后缀放 `MV_VERSION_SUFFIX`；CI 按截掉后缀的 `0.7.0` 匹配 `releasenotes` 的 `version`；`build.yml` 只认 `-beta` / `-rc` 自动标 prerelease，`-alpha` 需在 Release 页手动勾选，且不占用 `1.0.0` 收口号。

---

## 进度快照（每次阶段收口更新）

| 日期 | 节点 | 状态 / 证据 |
|---|---|---|
| 2026-12-19 | 阶段 A 完成 | `main` 提交 `f9222f8`，tag `v0.3.2`；`CMakeLists` 版本 `0.3.2`；`main.cpp` 246 行；`elements.json` 36 元素；`tests/` CTest 2 组 915 断言；glad include 恰好 3 行 |
| 2026-12-19 | 计划改为 v3.0（化学方向） | 按用户新方向重排 D28–D49 为 B/C/D/E 四阶段；Web、晶体迭代、分子编辑器顺延 D50+ |
| 2026-12-19 | 计划文档整理 | 弃用 `plan1/2/3.md`，拆为 `generalplan.md` / `dailyplan.md` / `milestone.md` / `backlog.md`；`build.yml` 移除 MinGW job |
| 2026-12-19 | 工作树冻结项 | 未提交：`README.md` 既有改动；Web 改动（`web/`、`web.yml`、`CMakeLists.txt` / `AGENTS.md` / `src/app/input.cpp` 的 Web 段落）。D28–D49 只 add 当天文件，禁止 `git add -A` |
| 2026-12-19 | devlog 分支拆分 | 每日日志/截图/`releasenote.md` 迁到 `devlog` 分支（`git subtree split` 保留 20 条历史）；四份计划文档留在 main 的 `devlog/`；`build.yml` release job 额外检出 `devlog` 分支读取发布说明（`devlog-src`）；打 tag 前先 `git push origin devlog` |
| 2026-12-19 | devlog 目录整理 | `devlog` 分支根目录只留 `README.md` + `principles/` + `screenshots/` + `releasenotes/`；删除全部「使用说明」与旧 README 建议版；wasm 原理收进 `principles/day27-wasm编译实现原理.md`；main 清理旧 `devlog/dayNN-*`；`build.yml` 改扫 `devlog-src/releasenotes/*.md` |
| 2026-12-19 | 阶段 B 完成（D28–D33） | `CMakeLists` 版本 `0.4.0`（后由用户打 tag `v0.4.0`，指向 `9e6a25f`）；`assets/data/elements.json` 为 schema v2（118 元素 + 20 例外）；`src/chemistry/` 五组文件；旧 `orbital/element.*` 与 4 个过渡命令已删除；`main.cpp` 246 行；`tests/` CTest 3 组（6427 + 48 + 27211 断言）；glad include 恰好 3 行；devlog 分支 `principles/day28-33-化学引擎.md` + `day33-旧模块切换与阶段B收口.md` |
| 2026-12-20 | 发版与文档同步约定 | 用户提交 README 重写（`9e6a25f`）并打 tag `v0.4.0`；约定后续开发每天同步修改并提交 `README.md`、main 的 `devlog/{milestone,dailyplan,generalplan}.md` 与 devlog 分支 `principles/releasenotes/README.md`；README 移出冻结清单（仅 Web 改动继续冻结） |
| 2026-12-20 | 阶段 C 完成（D34–D38） | `CMakeLists` 版本 `0.5.0`（用户已打 tag `v0.5.0`）；`ui/periodic_table_layout.h` 新布局函数；118 格周期表 + 元素详情；离子排布并入引擎（D36）；119 格中性缓存 + `--dump-cache-stats`（D37）；`main.cpp` 246 行；`tests/` CTest 3 组（6457 + 48 + 28170 断言）；30 条 `--dump*` 逐字节回归 + `--dump-cache-stats`；devlog 分支 `principles/day34-38-周期表补全.md` + `day38-阶段C收口.md` |
| 2026-12-25 | 阶段 D 进行中（D39） | `ui/energy_diagram.{h,cpp}`（72 / 676 行）改读 `chemistry::SubshellResult` / `OrbitalState`，删除 `splitElectrons` 与 `paired` / `single`；30 条回归逐字一致；`main.cpp` 246 行 |
| 2026-12-25 | 阶段 D 进行中（D40） | `ui/energy_diagram.{h,cpp}`（78 / 718 行）：按 `rank` 稳定排序、f 区 7 框（`kWidestL = 3`）、`BeginChild` 滚动 + 自动定位 HOMO；`--dump-levels U` 19 行对齐、Pd 5s 占位回到 4d 前；118 元素行序检查 0 违例；30 条回归逐字一致 |
| 2026-12-25 | 阶段 D 进行中（D41） | `ui/orbital_panel.{h,cpp}`（65 / 284 行）：亚层下拉读引擎 `subshells`（价层默认 + `All subshells`、`3d (6 e-)` 标签、切换回退、形状按 l 过滤、f 提示 `f shape not implemented yet`）；`(n,l)` 存 `ui::OrbitalState`；30 条回归与 D40 逐字一致 |
| 2026-12-25 | 阶段 D 完成（D42，`0.6.0`） | `CMakeLists` 版本 `0.6.0`；`docs/data-sources.md` 第 8 节；清理清单全部通过；118 元素 `--dump` / `--dump-levels` 遍历 0 失败；30 条回归与 D40 逐字一致 + `--dump-cache-stats` exit 0；`ctest` 3/3（6457 + 48 + 28170）；`main.cpp` 246 行；glad 3 行；ASCII 0；devlog 阶段总览 `principles/day39-42-能级图与轨道接入.md` + D42 收尾 |
| 2026-12-25 | 后续 UI 计划更新（第一次，未改代码） | 按 `devlog/atomotheca-ui-plans/` 同步四份计划：阶段 E（D43–D49，`1.0.0`）改为 Vim 式 Shell；新增阶段 P GT 周期表；F/G 顺延；Web 后移；`main` 代码基线仍为 D42 `0.6.0`，下一步 D43 |
| 2026-12-25 / 12-26 | 原子浏览增强与 1.x 版本线（第二次；12-26 用户确认 UI 完成即 1.0.0） | 新增阶段 **F 原子浏览增强**（D50–D56，`1.1.0`）；版本线：E `1.0.0`（D49，UI 完成即 1.0）→ F `1.1.0` → P `1.2.0`（D57–D61）→ G `1.3.0`（D62–D68）→ H `1.4.0`（D69–D74）→ I Web（D75+，`web-v1.5.0`）→ 最终 `2.0.0`；Web 冻结延长到阶段 I；代码基线仍为 D42 `0.6.0` |
| 2026-12-26 | 阶段 E 进行中（D43） | `ui/theme.{h,cpp}`（73 / 103 行：色板、方角细边框 `applyTheme`、`drawModeBlock`）；`ui/shell.{h,cpp}`（22 / 208 行：全屏 `NoInputs` 壳窗口 + `ImDrawList` 自绘 32 px 状态栏 / 30 px 命令行、文件名·原子数·键数、`3D/2D + 缩放% + 1,1`、窄屏截断）；`app_state.h` 新增 `ShellState g_shell`、默认 `bgColor` 改 `#0D1118`；`main.cpp` 246→230 行只调 `ui::drawShell()`；`CMakeLists` 加两源并升 `0.7.0` + `MV_VERSION_SUFFIX "-alpha1"`（`--version` → `v0.7.0-alpha1`，预览 tag `v0.7.0-alpha1` 用户已打 `f5851d8`）；0 warning、ctest 3/3、30 条 `--dump*` 逐字一致、glad 3 行、ASCII 0；devlog `principles/day43-主题与Shell骨架.md` + `releasenotes/day43-主题与Shell骨架.md`（`version: 0.7.0`，补记 §10 版本后缀） |
| 2026-12-26 | 阶段 E 进行中（D44） | `ui/startup.{h,cpp}`（32 / 290 行：启动页，`j/k`、`Enter`、`1–5`、`;`、鼠标，`WantCapture*` 挡旧输入）；`ui/molecules_panel.{h,cpp}`（24 / 131 行：示例列表 / Open / New 占位）；`shell.{h,cpp}`（22 / 319 行：前景 DrawList、`ShellMode` / `ShellState` / `g_molecules`、最小 Command 态、`applyStartupAction` 过渡接线）；`theme.h` 加 `kWave`；`periodic_table.h` 默认 `visible=false`；`cli.h/.cpp` 默认路径清空与帮助文案；`main.cpp` 239 行（无参数 Startup、带文件 Normal）；`CMakeLists` 加两源、`MV_VERSION_SUFFIX "-alpha2"`（`--version` → `v0.7.0-alpha2`，预览 tag 待用户打）；0 warning、ctest 3/3、30 条 `--dump*` 逐字一致、glad 3 行、ASCII 0；devlog `principles/day44-启动页与Startup模式.md` + `releasenotes/day44-启动页与Startup模式.md`（`version: 0.7.0`） |
| 2026-12-26 | 阶段 E 进行中（D45） | `app/mode.{h,cpp}`（60 / 49 行：`Mode` / `EscAction` / `decideEsc` 7 级优先级 / `modeName`）；`app/command.{h,cpp}`（122 / 352 行：`CommandRegistry`、`parseLine`、`resolveCommand`、`complete`、`helpText`）；`app/command_table.cpp`（445 行，27 条命令与 `E:` 占位）；`ui/command_line.{h,cpp}`（51 / 326 行：Tab 补全、Up/Down 历史、Ctrl+U/W、块光标、候选弹窗）；`ui/shell_actions.{h,cpp}`（39 / 417 行：`panelOrder`、`applyCommandAction`）；`shell.{h,cpp}`（24 / 508 行：`app::Mode`、`WantCapture*`、`:q` 退出、旧面板接回）；`app_state.h` 269 行；`main.cpp` 239 行；`tests/test_mode.cpp`（104 行，18 checks）、`tests/test_command.cpp`（451 行，675 checks）挂 CTest；`CMakeLists` 加五源、`MV_VERSION_SUFFIX "-alpha3"`（`--version` → `v0.7.0-alpha3`，预览 tag 待用户打）；0 warning、ctest 5/5（6457 + 48 + 28170 + 675 + 18）、30 条 `--dump*` 逐字一致、glad 3 行、ASCII 0；devlog `principles/day45-模式状态机与命令表.md` + `releasenotes/day45-模式状态机与命令表.md`（`version: 0.7.0`） |
| 计划中 | E（D43–D49，`1.0.0`）→ F（D50–D56，`1.1.0`）→ P（D57–D61，`1.2.0`）→ G（D62–D68，`1.3.0`）→ H（D69–D74，`1.4.0`）→ I（D75+，`web-v1.5.0`） | D43–D45 完成；行数超预算（`shell.cpp` 508 > 420、`command.cpp` 352 > 300、`command_table.cpp` 445 > 260）顺延 D46/D47 拆分；待用户确认待定项（字体 Q2、P-Q2 按钮文案、阶段 F 默认值等），下一开发日 D46 |

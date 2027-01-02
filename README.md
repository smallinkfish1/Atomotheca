# devlog · 开发日志

这个分支存**每一天的实现原理与发布记录**：`principles/`（原理文档）、`screenshots/`（截图）、`releasenotes/`（发布说明）。
代码在 `main` 分支的 `src/`，开发计划与规则在 `main` 的 `devlog/`（`generalplan.md` / `milestone.md` / `dailyplan.md` / `backlog.md`），本分支根目录只保留这三个文件夹 + `README.md`（索引）+ `.gitignore`。

> 早期的「使用说明」文档已在 2026-12-19 的整理中移除：原理归入 `principles/`、发布说明归入 `releasenotes/`；需要查旧版可 `git log --all -- '*使用说明*'`。

## 约定

目录结构：

```
.                                  ← 本分支根目录
├── .gitignore                     忽略 *.zip
├── README.md                      ← 本文，索引与约定
├── principles/                    实现原理（面向零基础）
│   ├── day15-元素数据库.md
│   ├── …（day15 – day45，每天一份）
│   ├── day22-27-阶段A总览.md      阶段总览 / 验收记录
│   ├── day27-wasm编译实现原理.md  D27 补记：WebAssembly 构建原理
│   ├── day28-33-化学引擎.md       阶段 B 总览 / 验收记录
│   ├── day34-38-周期表补全.md     阶段 C 总览 / 验收记录
│   └── day39-42-能级图与轨道接入.md 阶段 D 总览 / 验收记录
├── screenshots/                   界面截图，按 dayNN-描述 命名
│   └── day24-负向验证-壳层写深度.png
└── releasenotes/                  发布说明（CI 直接读它当 Release 正文）
    ├── day15-元素数据库.md
    ├── day42-阶段D收口.md
    ├── day43-主题与Shell骨架.md
    ├── day44-启动页与Startup模式.md
    └── day45-模式状态机与命令表.md
```

规则：

1. **每天至少一份原理文档** `principles/dayNN-主题.md`：面向零基础解释「为什么这么做」，
   末尾附可复制的 commit 建议（不再单独写使用说明）。
2. **每天一份发布说明** `releasenotes/dayNN-主题.md`：front matter 写 `version` / `day` / `title`，
   正文即 Release 说明（见下面「版本与发版」）。
3. **截图**放 `screenshots/`，文件名 `dayNN-描述.png`；文档引用用相对路径 `../screenshots/...`。
4. **zip 不提交**。本分支根目录的 `.gitignore` 里有 `*.zip`，打包结果随时能重建，
   塞进 git 只会让仓库变大。
5. **文档进 git，代码改动进 commit**。这个分支回答「那天为什么这么改」，
   `git log` 回答「那天改了哪些行」，两者互补，不要互相替代。
6. 文件名保留 `dayNN-` 天编号，因为 [AGENTS.md](https://github.com/smallinkfish1/Cpp-OpenGL-molecule-viewer/blob/main/AGENTS.md) 的交付约定就是按天编号；
   根目录三个文件夹 + 索引，不再按天平铺一堆子目录。
7. GUI 视觉项的「预期结果」写进原理文档或交付回复，由用户自己启动查看（不自动截屏）。

> 历史说明：Day 15 及更早的文档里提到的 `Prompt.md` 现已改名为 [AGENTS.md](https://github.com/smallinkfish1/Cpp-OpenGL-molecule-viewer/blob/main/AGENTS.md)。
> 那些文档是当天的原始记录，不做回溯修改。

## 索引

| 天 | 主题 | 原理 | 截图 | 发布说明 |
|---|---|---|---|---|
| 15 | 元素数据库（Atomotheca 模块第 1 天） | [principles/day15-元素数据库.md](principles/day15-元素数据库.md) | — | [releasenotes/day15-元素数据库.md](releasenotes/day15-元素数据库.md) |
| 16 | 元素周期表面板（模块第 2 天） | [principles/day16-元素周期表.md](principles/day16-元素周期表.md) | — | [releasenotes/day16-元素周期表.md](releasenotes/day16-元素周期表.md) |
| 17 | 2D 能级图（模块第 3 天） | [principles/day17-能级图.md](principles/day17-能级图.md) | — | [releasenotes/day17-能级图.md](releasenotes/day17-能级图.md) |
| 18 | 3D s / p 轨道形状（模块第 4 天） | [principles/day18-轨道形状.md](principles/day18-轨道形状.md) | — | [releasenotes/day18-轨道形状.md](releasenotes/day18-轨道形状.md) |
| 19 | 3D d 轨道（模块第 5 天） | [principles/day19-d轨道.md](principles/day19-d轨道.md) | — | [releasenotes/day19-d轨道.md](releasenotes/day19-d轨道.md) |
| 20 | 电子云点云（模块第 6 天） | [principles/day20-电子云.md](principles/day20-电子云.md) | — | [releasenotes/day20-电子云.md](releasenotes/day20-电子云.md) |
| 21 | 架构拆分（模块第 7 天） | [principles/day21-架构拆分.md](principles/day21-架构拆分.md) | — | [releasenotes/day21-架构拆分.md](releasenotes/day21-架构拆分.md) |
| 22 | 元素数据层对齐与补全（阶段 A 第 1 天） | [principles/day22-元素数据补全.md](principles/day22-元素数据补全.md) | — | [releasenotes/day22-元素数据补全.md](releasenotes/day22-元素数据补全.md)（`version: pending`） |
| 23 | `AtomState` 收拢 + 2D 玻尔视图（阶段 A 第 2 天） | [principles/day23-原子状态与2D视图.md](principles/day23-原子状态与2D视图.md) | [2D视图-铁](screenshots/day23-2D视图-铁.png) | [releasenotes/day23-原子状态与2D视图.md](releasenotes/day23-原子状态与2D视图.md)（`version: pending`） |
| 24 | 3D 原子核 + 电子壳层（阶段 A 第 3 天） | [principles/day24-原子核与电子壳层.md](principles/day24-原子核与电子壳层.md) | [3D模型-铁](screenshots/day24-3D原子模型-铁.png)、[按键表](screenshots/day24-按键表.png)、[负向验证-壳层写深度](screenshots/day24-负向验证-壳层写深度.png) | [releasenotes/day24-原子核与电子壳层.md](releasenotes/day24-原子核与电子壳层.md)（`version: pending`） |
| 25 | 离子晶体：NaCl 与 2×2×2（阶段 A 第 4 天） | [principles/day25-离子晶体.md](principles/day25-离子晶体.md) | [1×1×1](screenshots/day25-1x1x1-NaCl.png)、[2×2×2](screenshots/day25-2x2x2-NaCl.png)、[半径0.5](screenshots/day25-半径0.5-看清晶格.png)、[控制面板](screenshots/day25-控制面板-IONIC-CRYSTAL.png)、[负向验证-关闭深度测试](screenshots/day25-负向验证-关闭深度测试.png) | [releasenotes/day25-离子晶体.md](releasenotes/day25-离子晶体.md)（`version: pending`） |
| 26 | 电子跃迁示意：能级图点击激发 + 三处联动（阶段 A 第 5 天） | [principles/day26-电子跃迁.md](principles/day26-电子跃迁.md) | — | [releasenotes/day26-电子跃迁.md](releasenotes/day26-电子跃迁.md)（`version: pending`） |
| 27 | 阶段 A 收口：main 瘦身 + 首次 CTest + 发版（阶段 A 第 6 天） | [principles/day27-阶段A收口.md](principles/day27-阶段A收口.md) | — | [releasenotes/day27-阶段A收口.md](releasenotes/day27-阶段A收口.md)（`version: 0.3.2`，与 D25/D26 拼成一次 Release） |
| 27+ | WebAssembly 构建打通（D27 补记，并入 `0.3.2`） | [principles/day27-wasm编译实现原理.md](principles/day27-wasm编译实现原理.md) | — | 并入 [day27 发布说明](releasenotes/day27-阶段A收口.md) |
| 28 | 化学规则引擎第 1 天：schema v2 与 `ElementDatabase`（阶段 B 第 1 天） | [principles/day28-v2-schema与ElementDatabase.md](principles/day28-v2-schema与ElementDatabase.md) | — | [releasenotes/day28-v2-schema与ElementDatabase.md](releasenotes/day28-v2-schema与ElementDatabase.md)（`version: 0.4.0`） |
| 29 | 化学规则引擎第 2 天：`AufbauOrder` 与 rank | [principles/day29-AufbauOrder与rank.md](principles/day29-AufbauOrder与rank.md) | — | [releasenotes/day29-AufbauOrder与rank.md](releasenotes/day29-AufbauOrder与rank.md)（`version: 0.4.0`） |
| 30 | 化学规则引擎第 3 天：电子填充、例外补丁与壳层汇总 | [principles/day30-电子填充与例外补丁.md](principles/day30-电子填充与例外补丁.md) | — | [releasenotes/day30-电子填充与例外补丁.md](releasenotes/day30-电子填充与例外补丁.md)（`version: 0.4.0`） |
| 31 | 化学规则引擎第 4 天：轨道展开（泡利 + 洪特）与 ASCII 排布式 | [principles/day31-轨道展开与排布式.md](principles/day31-轨道展开与排布式.md) | — | [releasenotes/day31-轨道展开与排布式.md](releasenotes/day31-轨道展开与排布式.md)（`version: 0.4.0`） |
| 32 | 化学规则引擎第 5 天：完整 118 个元素数据与 20 条例外 | [principles/day32-118元素数据.md](principles/day32-118元素数据.md) | — | [releasenotes/day32-118元素数据.md](releasenotes/day32-118元素数据.md)（`version: 0.4.0`） |
| 33 | 旧模块切换与阶段 B 收口：全调用点迁移到 `chemistry/`、删除旧模块与过渡命令、`elements.json` 转正、发版 `0.4.0` | [principles/day33-旧模块切换与阶段B收口.md](principles/day33-旧模块切换与阶段B收口.md) | — | [releasenotes/day33-旧模块切换与阶段B收口.md](releasenotes/day33-旧模块切换与阶段B收口.md)（`version: 0.4.0`，与 D28–D32 拼成一次 Release） |
| 34 | 118 格周期表布局：主表 18×7 + 镧系 / 锕系两行、分类色、自适应格子宽、占位格 | [principles/day34-118格周期表布局.md](principles/day34-118格周期表布局.md) | — | [releasenotes/day34-118格周期表布局.md](releasenotes/day34-118格周期表布局.md)（`version: 0.5.0`） |
| 35 | 元素详情面板：完整静态属性（英文名 / 电负性 / 共价与范德华半径 / 氧化态，空值 `-`）、氧化态按钮、离子半径与 invalid 提示 | [principles/day35-元素详情面板.md](principles/day35-元素详情面板.md) | — | [releasenotes/day35-元素详情面板.md](releasenotes/day35-元素详情面板.md)（`version: 0.5.0`） |
| 36 | 离子的电子排布：`compute(..., charge)` 并入引擎（阳离子先失最外层 / 阴离子 Aufbau 续填、`\|charge\| > 8` invalid）、删除 D33 过渡适配、invalid 电荷界面 / CLI 行为 | [principles/day36-离子的电子排布.md](principles/day36-离子的电子排布.md) | — | [releasenotes/day36-离子的电子排布.md](releasenotes/day36-离子的电子排布.md)（`version: 0.5.0`） |
| 37 | 配置缓存与性能：`ElectronConfigEngine` 119 格固定数组缓存中性排布、`getCachedByZ` 指针稳定、`g_configEngine` 共享、`--dump-cache-stats` | [principles/day37-配置缓存与性能.md](principles/day37-配置缓存与性能.md) | — | [releasenotes/day37-配置缓存与性能.md](releasenotes/day37-配置缓存与性能.md)（`version: 0.5.0`） |
| 38 | 阶段 C 收口：`0.5.0`、`docs/data-sources.md` 展示层约定、四面板回归、阶段总览、五篇发布说明回填 `0.5.0` | [principles/day38-阶段C收口.md](principles/day38-阶段C收口.md) | — | [releasenotes/day38-阶段C收口.md](releasenotes/day38-阶段C收口.md)（`version: 0.5.0`） |
| 39 | 能级图读取 `OrbitalState`：`LevelRow` 持引擎 `SubshellResult`、方框数 = `orbitals.size()`、箭头逐轨道读 `spinUp / spinDown`，删除 UI 侧 `splitElectrons` 与 `paired / single`、吸收阶段只改显示拷贝 | [principles/day39-能级图读取OrbitalState.md](principles/day39-能级图读取OrbitalState.md) | — | [releasenotes/day39-能级图读取OrbitalState.md](releasenotes/day39-能级图读取OrbitalState.md)（`version: 0.6.0`） |
| 40 | 能级图支持全部元素与能级交错：行按 `rank` 稳定排序、f 区 7 框（`kWidestL = 3`）、`BeginChild` 滚动子窗口 + 切换元素两帧内 `SetScrollY` 居中 HOMO；`--dump-levels` 宽度按本图最宽亚层（s/p/d 不变、f 28 字符） | [principles/day40-能级图支持全部元素与能级交错.md](principles/day40-能级图支持全部元素与能级交错.md) | — | [releasenotes/day40-能级图支持全部元素与能级交错.md](releasenotes/day40-能级图支持全部元素与能级交错.md)（`version: 0.6.0`） |
| 41 | 轨道选择列表由引擎生成：亚层下拉读 `subshells`（默认价层 / `All subshells`、`3d (6 e-)` 标签）、`ui::OrbitalState` 存 `selectedN / selectedL`、切换回退、形状按 l 过滤、选到 f 提示 `f shape not implemented yet` 且不绘制 | [principles/day41-轨道选择列表由引擎生成.md](principles/day41-轨道选择列表由引擎生成.md) | — | [releasenotes/day41-轨道选择列表由引擎生成.md](releasenotes/day41-轨道选择列表由引擎生成.md)（`version: 0.6.0`） |
| 42 | 阶段 D 收口：`0.6.0`、`docs/data-sources.md` 第 8 节、118 元素遍历与 30 条回归、清理清单、阶段总览、四篇发布说明回填 `0.6.0` | [principles/day42-阶段D收口.md](principles/day42-阶段D收口.md) | — | [releasenotes/day42-阶段D收口.md](releasenotes/day42-阶段D收口.md)（`version: 0.6.0`） |
| 43 | 主题与 Shell 骨架：`ui/theme.*`（色板、方角细边框 ImGui 样式）、`ui/shell.*`（全屏 `NoInputs` 壳窗口 + `ImDrawList` 自绘 32 px 状态栏与 30 px 命令行）、`ShellState`、背景 `#0D1118`、`main.cpp` 230 行（阶段 E 第 1 天） | [principles/day43-主题与Shell骨架.md](principles/day43-主题与Shell骨架.md) | — | [releasenotes/day43-主题与Shell骨架.md](releasenotes/day43-主题与Shell骨架.md)（`version: 0.7.0`，预览 tag `v0.7.0-alpha1`） |
| 44 | 启动页与 Startup 模式：`ui/startup.*`（`~` 列 + 字距标题 + 5 项菜单 + 键位提示；`j/k`、`Enter`、`1–5`、`;`、鼠标）、`ui/molecules_panel.*`（示例列表 + Open + New 占位）、前景 DrawList 自绘底部两行、最小 Command 态（`;` 进 / `Esc` 回）、无参数进 Startup / 带文件直接 Normal（`main.cpp` 239 行，阶段 E 第 2 天） | [principles/day44-启动页与Startup模式.md](principles/day44-启动页与Startup模式.md) | — | [releasenotes/day44-启动页与Startup模式.md](releasenotes/day44-启动页与Startup模式.md)（`version: 0.7.0`，已打 tag `v0.7.0-alpha2`） |
| 45 | 模式状态机与命令表：`app/mode.*`（`Mode` 四态 + `decideEsc` 7 级 Esc 优先级，Normal Esc 不再退出）、`app/command.*` + `command_table.cpp`（单一命令表 27 条：文件 / 面板 / 视图 / 电荷 / 元素 / 轨道 / 云 / 晶体 + D46–D48 / 阶段 G 占位）、`ui/command_line.*`（自绘输入框、Tab 补全循环、Up/Down 历史、Ctrl+U/W、候选弹窗）、`ui/shell_actions.*`（动作落地 + 临时 `panelOrder`）、启动页菜单复用命令表、`WantCaptureKeyboard` 接管 Normal 快捷键、接回旧面板绘制；CTest 新增 `command`（675）+ `mode`（18）；`main.cpp` 239 行（阶段 E 第 3 天） | [principles/day45-模式状态机与命令表.md](principles/day45-模式状态机与命令表.md) | — | [releasenotes/day45-模式状态机与命令表.md](releasenotes/day45-模式状态机与命令表.md)（`version: 0.7.0`，预览 tag `v0.7.0-alpha3` 待用户打） |
| 46 | 阶段 E 预览：Blender 式新工作台（W0 + W1）：`app/layout.*`（区域树 split/close/join/ratio/rects/hitTest，`layout` 401 checks）、`ui/workspace_model.*`（Atom/Periodic/Energy 工作区 + 实例状态 + 预置布局，`workspace` 344 checks）、`ui/editor_registry.*` + `ui/theme_min.h`（固定 10 类编辑器元数据 + 6 色主题，`editor_registry` 369 checks）、`ui/workspace_host.*`（顶栏/工作区标签/区域菜单/分隔条/视口输入）、Periodic/Energy/Properties/Orbital/Cloud/Schematic2D/Library 迁移、3D 标签裁剪、Splash、默认切新工作台 + 临时 `--legacy-ui`、`main.cpp` 220 行；版本 `0.8.0-alpha1` | [principles/day46-阶段E新工作台骨架.md](principles/day46-阶段E新工作台骨架.md) | — | [releasenotes/day46-阶段E预览-新工作台骨架.md](releasenotes/day46-阶段E预览-新工作台骨架.md)（`version: 0.8.0`，预览 tag `v0.8.0-alpha1` 待用户打） |

阶段总览：[principles/day22-27-阶段A总览.md](principles/day22-27-阶段A总览.md)（阶段 A）、[principles/day28-33-化学引擎.md](principles/day28-33-化学引擎.md)（阶段 B）、[principles/day34-38-周期表补全.md](principles/day34-38-周期表补全.md)（阶段 C）、[principles/day39-42-能级图与轨道接入.md](principles/day39-42-能级图与轨道接入.md)（阶段 D）；均含目标 / 每天验收记录 / 已知限制。

## 阶段总览

| 阶段 | 天数 | 文档 | 内容 |
|---|---|---|---|
| A | D22–D27 | [principles/day22-27-阶段A总览.md](principles/day22-27-阶段A总览.md) | 元素数据补全 → 2D 玻尔视图 → 3D 原子核与壳层 → 离子晶体 → 电子跃迁 → 收口与 CTest；`v0.3.1`（D24 提前）、`v0.3.2`（D27 收口） |
| B | D28–D33 | [principles/day28-33-化学引擎.md](principles/day28-33-化学引擎.md) | 化学规则引擎与 118 元素数据 → 全调用点切换与收口；`v0.4.0`（D33 收口，已打 tag `9e6a25f`） |
| C | D34–D38 | [principles/day34-38-周期表补全.md](principles/day34-38-周期表补全.md) | 118 格周期表 → 元素详情 → 离子排布并入引擎 → 配置缓存 → 收口；`v0.5.0`（已收口，已打 tag） |
| D（完成） | D39–D42 | [principles/day39-42-能级图与轨道接入.md](principles/day39-42-能级图与轨道接入.md) | 能级图与轨道面板接入新引擎（D39 读 `OrbitalState`、D40 全元素 rank 排序与滚动定位 HOMO、D41 轨道面板亚层列表读 `subshells`）；已收口 `v0.6.0`（已打 tag `v0.6.0`，`d49983b`） |
| E（进行中） | D43–D49 | [principles/day43-主题与Shell骨架.md](principles/day43-主题与Shell骨架.md)（D43）、[principles/day44-启动页与Startup模式.md](principles/day44-启动页与Startup模式.md)（D44）、[principles/day45-模式状态机与命令表.md](principles/day45-模式状态机与命令表.md)（D45）等，收口后补阶段总览 `principles/day43-49-Vim式UI.md` | Vim 式 Shell（启动页、模式 / 命令、`Esc` 选择器、面板套壳、响应式）；D43 主题与 Shell 骨架（`v0.7.0-alpha1` 已打）、D44 启动页与 Startup 模式（`v0.7.0-alpha2` 已打）、D45 模式状态机与命令表（`v0.7.0-alpha3` 待用户打）；收口 `v1.0.0`（UI 完成即 1.0） |
| 1.x 阶段 | D50–D74 | 见 `main` 的 [dailyplan.md](https://github.com/smallinkfish1/Cpp-OpenGL-molecule-viewer/blob/main/devlog/dailyplan.md) | F 原子浏览增强（D50–D56，`v1.1.0`）→ P GT 周期表（D57–D61，`v1.2.0`）→ G 分子编辑器（D62–D68，`v1.3.0`）→ H 晶体创建（D69–D74，`v1.4.0`） |
| 顺延 | D75+ | 待排期 | 阶段 I Web / WebAssembly（`web-v1.5.0`，独立线）、最终 `2.0.0`（见 [backlog.md](https://github.com/smallinkfish1/Cpp-OpenGL-molecule-viewer/blob/main/devlog/backlog.md)） |

## 计划文档（留在 main 分支的 `devlog/`）

本分支只放每日日志；以下四份计划文档在 `main` 分支的 `devlog/` 里，方便 AI 与协作者随时查看开发计划：

| 文件 | 作用 | 状态 |
|---|---|---|
| [generalplan.md](https://github.com/smallinkfish1/Cpp-OpenGL-molecule-viewer/blob/main/devlog/generalplan.md) | **总纲与长期规则**：目标与非目标、基线、架构边界、接口契约、schema v2、验证与清理清单、版本发布、交付规范 | **当前有效**。改代码前查契约 / 数据格式 / 版本规则 |
| [milestone.md](https://github.com/smallinkfish1/Cpp-OpenGL-molecule-viewer/blob/main/devlog/milestone.md) | **里程碑**：阶段总表、各阶段目标与完成定义、阶段收口门槛、tag 表、进度快照 | **当前有效**。看「现在在哪、下一个版本是什么」 |
| [dailyplan.md](https://github.com/smallinkfish1/Cpp-OpenGL-molecule-viewer/blob/main/devlog/dailyplan.md) | **逐日计划**：D28–D49 每天的目标、涉及文件、做法、验收、预估 | **当前有效**。开工前读当天条目 |
| [backlog.md](https://github.com/smallinkfish1/Cpp-OpenGL-molecule-viewer/blob/main/devlog/backlog.md) | **顺延事项（D50+）**：Web / WebAssembly 参考与差异表、晶体与晶胞迭代、分子编辑器、f 轨道、`1.0.0` | **当前有效**。UI 重做收口后从这里重新排期 |

旧的三份计划 `plan1.md` / `plan2.md` / `plan3.md` 已于 2026-12-19 弃用，内容拆入上面四份文件；
需要查历史原文用 `git log --all -- devlog/plan2.md` 等命令。

计划文档都要跟着代码改。硬规则：计划里出现的「某文件 N 行」「某能力已完成」，
**必须用命令复核再写**。旧 plan2 v2.0 就是照抄了重构前的数字，
把 `main.cpp` 写成 2200 行（实际 368）、把根本没做的 2D 视图与 3D 原子核写成「已完成」。

## 每天收尾时我会做四件事

1. 写一份 `principles/dayNN-主题.md`（原理推导 + 改动清单 + 可复制的 commit 建议）；
2. 写一份 `releasenotes/dayNN-主题.md`（front matter 里写 `version`，正文就是这个版本的发布说明）；
3. 有截图就放进 `screenshots/dayNN-描述.png`；
4. 更新上面这张索引表。

## 版本与发版

**版本号怎么数**（规则全文见 [generalplan.md](https://github.com/smallinkfish1/Cpp-OpenGL-molecule-viewer/blob/main/devlog/generalplan.md)「版本号规则」；阶段表见 [milestone.md](https://github.com/smallinkfish1/Cpp-OpenGL-molecule-viewer/blob/main/devlog/milestone.md)）：

- 第一位 `0`：阶段 A–D 用 `0.x`；**阶段 E 收口即 `1.0.0`**（2026-12-26 用户确认「UI 做完就是 1.0.0」），
  之后延续 `1.x`，全部阶段与顺延项完成后的最终收口默认 `2.0.0`；
- 第二位 = **阶段（板块）**：A = `0.3`、B = `0.4`、C = `0.5`、D = `0.6`；`1.x` 线：E = `1.0`（D49）、
  F = `1.1`（D50–D56）、P = `1.2`（D57–D61）、G = `1.3`（D62–D68）、H = `1.4`（D69–D74）；
  Web 走独立 `web-v` 线 = `web-v1.5.0`（阶段 I，D75+）；
- 第三位 = **这个阶段的第几次发布**，从 `.0` 起只增不减、**不复用**。所以「中途提前发一次」
  会让收口号往后挪：阶段 A 在 D24 发了 `0.3.1`，收口就变成 `0.3.2`。

发版**时机**是灵活的（你说够一次就发），但阶段边界不变、门槛不降；`1.0.0` 出现在阶段 E（UI 完成）收口日，`2.0.0` 为最终收口。
发版前用 `git tag --sort=-v:refname | head -5` 核对「下一个未用号」。

发布流程由 [.github/workflows/build.yml](https://github.com/smallinkfish1/Cpp-OpenGL-molecule-viewer/blob/main/.github/workflows/build.yml) 负责：

- push 到 `main` → 两平台（Linux + Windows MSVC）编译验证，不发版；
- push `v*` tag → 两平台编译 + 创建 Release（附两个平台的包）；
- 手动触发 → 只编译。

**Release 正文现在直接取自本分支的 `releasenotes/dayNN-主题.md`**（CI 在打 tag 时额外检出 `devlog` 分支到 `devlog-src`，在 `devlog-src/releasenotes/` 下按文件名排序扫描）。打 tag 后 CI 会：

1. 拿 tag 名去掉 `v` 得到版本号（`v0.2.0` → `0.2.0`）；
2. 找出所有 `version:` 等于这个版本号的 `releasenotes/*.md`，**按 `dayNN` 文件名顺序**拼成一篇（预发布 tag 如 `v0.7.0-alpha1` 会先截掉 `-alpha1` 后缀，按 `0.7.0` 匹配）；
3. 用它当 Release 正文；一个都没找到才退回 `generate_release_notes`（按 commit 标题生成）。

所以 `releasenotes/*.md` 的 front matter 是硬要求：

```markdown
---
version: 0.2.0      ← 必须和 tag 一致，否则这篇不会被引用
day: 18
title: 第 18 天 · 3D s / p 轨道形状   ← 在 Release 里作为这一段的小标题
---
```

正文用 `##` 写小标题（新增 / 改进 / 修复 / 已知限制），CI 会把它们降成 `###`
挂到「第 N 天」下面。一个版本跨多天时（`v0.2.0` 含 Day 15–18），
四篇会依次排进同一个 Release，中间用 `---` 分隔。
`v0.3.1` 是最新的例子：D22–D24 三篇同填 `version: 0.3.1`，正文就是三节。

为什么不用 `generate_release_notes` 单独顶着：它只能按 commit 标题聚类，
回答不了「这一天多了什么能力、什么行为变了、哪里还不能用」。commit 标题给机器看，
发布说明（`releasenotes/*.md`）给人看。

| tag | 指向 | 覆盖范围 |
|---|---|---|
| `v0.1.0` | Day 13 收尾（`85fba71`） | 球棍/填充模型、文件解析、ImGui 面板、原子拾取（当时还没有发布说明文件，正文是自动生成的） |
| `v0.2.0` | Day 18 收尾 + CI 修好（`dad288b`） | 元素数据库、周期表、能级图、s/p 轨道；MinGW job 改用 checkout 拉依赖 |
| `v0.2.1` | Day 19 收尾后 | 五个 d 轨道、逐瓣索引区间、体积自检 |
| `v0.2.2` | Day 20 收尾后 | 电子云点云、径向函数、相位染色、四类统计自检 |
| `v0.3.0` | Day 21 收尾后（`3e652e4`，**已发**） | 架构拆分：四层目录、`main.cpp` 2200→368 行、行为不变 |
| `v0.3.1` | Day 24 收尾后（2026-12-13，**已发**） | 原子视觉补完：元素数据补全（D22）、`AtomState` + 2D 玻尔视图（D23）、3D 核与电子壳层（D24）——三天合成一篇 Release |
| `v0.3.2` | Day 27 收尾后（**已发**） | 阶段 A 收口：离子化合物、电子跃迁、原子场景抽离 + CTest |
| `v0.4.0` | Day 33 收尾后（已发，`9e6a25f`） | 阶段 B 化学规则引擎：v2 数据、Aufbau/ElectronConfig、118 元素、旧模块切换 |
| `v0.5.0` | Day 38 收尾后（已发，`932c4bb`） | 阶段 C 周期表补全：118 格 + 镧系/锕系、元素详情、离子排布、缓存 |
| `v0.6.0` | Day 42 收尾后（2026-12-25，已打 tag `v0.6.0`，`d49983b`） | 阶段 D 能级图与轨道面板接入新引擎：全元素 / f 区 7 框 / 滚动定位 HOMO、轨道面板亚层列表读 `subshells` |
| `v0.7.0-alpha1` | Day 43 收尾后（2026-12-26，已打 tag `f5851d8`） | 阶段 E 预览：主题与 Shell 骨架（底部 32 px 状态栏 / 30 px 命令行、`#0D1118` 背景；旧面板 D47 接回） |
| `v0.7.0-alpha2` | Day 44 收尾后（2026-12-26，已打 tag `eca04c4`） | 阶段 E 预览：启动页 + Startup 模式、Molecules 示例浮层、前景 DrawList 底部两行、最小 Command 态（`;` / `Esc`） |
| `v0.7.0-alpha3` | Day 45 收尾后（2026-12-26，待用户打 tag） | 阶段 E 预览：模式状态机与 Esc 优先级、Command 输入框 / Tab 补全 / Up-Down 历史、单一命令表第一批 27 条、动作落地与旧面板接回；Release 正文含 D43 + D44 + D45 |
| `v1.0.0` | Day 49 收尾后（计划） | 阶段 E Vim 式 Shell：启动页、模式 / 命令、`Esc` 选择器、面板套壳、响应式（**UI 完成即 1.0.0**） |
| `v1.1.0` | Day 56 收尾后（计划） | 阶段 F 原子浏览增强：3D 核外电子运动、能层间距缩放与聚焦、2D 课本式结构示意图、`--dump-schematic` |
| `v1.2.0` | Day 61 收尾后（计划） | 阶段 P GT 周期表：Textbook / GregTech 双配色、矢量材料图标、多形态、全屏视图 |
| `v1.3.0` | Day 68 收尾后（计划） | 阶段 G Vim 式分子编辑器：Edit 模式、放置 / 建键 / 撤销 / `molfile_writer` 导出 |
| `v1.4.0` | Day 74 收尾后（计划） | 阶段 H 晶体 / 晶胞与离子化合物创建：5 种内置晶体、多晶胞、创建 |
| `web-v1.5.0` | 阶段 I（D75+，待排期） | **Web / WebAssembly 网页版**（独立 workflow，不进桌面发布线）：等阶段 H 收口后启动 |
| `v2.0.0` | 顺延（待定） | 最终收口（原 `1.0.0` 已提前给阶段 E：UI 完成即 1.0） |

> 上表从 `v0.3.1` 起按阶段收口发版，不再按「一天一个 tag」；`v0.4.0` 起按 [milestone.md](https://github.com/smallinkfish1/Cpp-OpenGL-molecule-viewer/blob/main/devlog/milestone.md) 与 [dailyplan.md](https://github.com/smallinkfish1/Cpp-OpenGL-molecule-viewer/blob/main/devlog/dailyplan.md) 排。
> 阶段制的收口日才打 tag，中间的功能日**照写 `releasenotes/dayNN-主题.md` 但 `version` 填 `pending`**，
> 这样 CI 不会把它们误拼进 Release 正文（详见 [generalplan.md](https://github.com/smallinkfish1/Cpp-OpenGL-molecule-viewer/blob/main/devlog/generalplan.md)「每天固定交付物」）。


打 tag 的时机：当天文档写完、编译零告警、用户确认功能没问题之后。
**`releasenotes/dayNN-主题.md` 要在打 tag 之前提交并 `git push origin devlog`**，否则 tag 指向时 CI 读不到它，
只能退回自动生成的说明。

版本号的唯一来源是 `CMakeLists.txt` 里的 `project(... VERSION x.y.z)`；预发布时另设同文件的
`MV_VERSION_SUFFIX`（如 `-alpha1`，正常发布留空），两者拼成 `MV_VERSION_STRING` 经 `APP_VERSION` 编译进程序，
`--version` 与窗口启动日志都会打印。

> 预发布注意：`build.yml` 只把 tag 名含 `-beta` / `-rc` 的 Release 标为 prerelease；`-alpha` 不匹配，
> 发布后需在 GitHub Release 页面手动勾选 "Set as a pre-release"。
**tag 名必须和这个数字一致**，否则用户下载的包跑起来会自报另一个版本：

- 之前 `project(VERSION 0.14.0)`（按天数写的）配 `v0.2.0` 的 tag，
  包里跑起来打印 `v0.14.0`，属于自相矛盾；打完 tag 之后已改成 `0.2.0`。
- 从此只按语义化版本走：`0.2.0` → 下一个功能版本 `0.3.0`，
  不再用天数当版本号（天数在本分支的目录名里已经表达了）。
- 发版顺序：改 `project(VERSION)` → 编译 → 提交 → 打 tag → push。
  `main.cpp` 里 `#ifndef APP_VERSION` 的后备值只是给非 CMake 构建兜底，
  也要跟着改，但以 CMake 为准。



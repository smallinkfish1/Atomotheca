# devlog · 开发日志

这个分支存**每一天的开发记录与说明文档**（使用说明、实现原理、`releasenote.md` 与截图）。
代码在 `main` 分支的 `src/`，开发计划与规则在 `main` 的 `devlog/`（`generalplan.md` / `milestone.md` / `dailyplan.md` / `backlog.md`），日志在本分支根目录平铺。

## 约定

每个开发日一个子目录，命名 `dayNN-主题`：

```
.                                  ← 本分支根目录
├── .gitignore                     忽略 *.zip
├── README.md                      ← 本文，索引
├── day15-元素数据库/
│   ├── 使用说明-第15天-元素数据库.md   六段式交付说明 + 改动内容 + commit 建议
│   ├── 第15天实现功能原理.md           面向零基础的原理推导
│   ├── releasenote.md                 这个版本的发布说明（CI 直接读它当 Release 正文）
│   └── README-建议修改版.md           只给建议，不直接覆盖根目录的 README
├── molecule-viewer-day15.zip      打包结果（已被 .gitignore 忽略）
└── molecule-viewer-win64-mingw.zip 历史 Windows 包（已被 .gitignore 忽略）
```

规则：

1. **每个子目录至少两份文档**：`使用说明-第N天-xxx.md`（怎么用、改了什么）和
   `第N天实现功能原理.md`（为什么这么做）。
2. **zip 不提交**。本分支根目录的 `.gitignore` 里有 `*.zip`，打包结果随时能重建，
   塞进 git 只会让仓库变大。
3. **文档进 git，代码改动进 commit**。这个分支回答「那天为什么这么改」，
   `git log` 回答「那天改了哪些行」，两者互补，不要互相替代。
4. 文件名保留 `第N天`，因为 [AGENTS.md](https://github.com/smallinkfish1/Cpp-OpenGL-molecule-viewer/blob/main/AGENTS.md) 的交付约定就是按天编号；
   目录名用 `dayNN`，排序整齐。
5. **`使用说明` 的最后一节固定是「今日功能的变化与修改」**，且必须附一段
   可直接粘贴的 Release 正文。原因见下面「版本与发版」。

> 历史说明：Day 15 及更早的文档里提到的 `Prompt.md` 现已改名为 [AGENTS.md](https://github.com/smallinkfish1/Cpp-OpenGL-molecule-viewer/blob/main/AGENTS.md)。
> 那些文档是当天的原始记录，不做回溯修改。

## 索引

| 天 | 主题 | 目录 | 主要产出 | 发布说明 |
|---|---|---|---|---|
| 15 | 元素数据库（Atomotheca 模块第 1 天） | [day15-元素数据库](day15-元素数据库/) | `src/orbital/element.{h,cpp}`、`assets/data/elements.json`、`--dump` | [releasenote](day15-元素数据库/releasenote.md) |
| 16 | 元素周期表面板（模块第 2 天） | [day16-元素周期表](day16-元素周期表/) | `src/ui/periodic_table.{h,cpp}`、族号表头、P 键开关、`--dump-table`、元素库补到 36 个 | [releasenote](day16-元素周期表/releasenote.md) |
| 17 | 2D 能级图（模块第 3 天） | [day17-能级图](day17-能级图/) | `src/ui/energy_diagram.{h,cpp}`、洪特规则箭头、`energySequence()`、`--dump-levels` | [releasenote](day17-能级图/releasenote.md) |
| 18 | 3D s / p 轨道形状（模块第 4 天） | [day18-轨道形状](day18-轨道形状/) | `src/orbital/shape.{h,cpp}`、`orbital.vert/.frag`、不透明/透明两阶段、`--dump-orbital` | [releasenote](day18-轨道形状/releasenote.md) |
| 19 | 3D d 轨道（模块第 5 天） | [day19-d轨道](day19-d轨道/) | `ShapeKind` 扩到 9 个、`buildHarmonicShape()`、逐瓣索引区间、体积自检、下拉框、`--dump-orbital` 九种 | [releasenote](day19-d轨道/releasenote.md) |
| 20 | 电子云点云（模块第 6 天） | [day20-电子云](day20-电子云/) | `orbital/cloud.{h,cpp}`、径向 CDF 反演 + 球面拒绝采样、相位两色、`GL_POINTS` 点云阶段、`--dump-cloud` | [releasenote](day20-电子云/releasenote.md) |
| 21 | 架构拆分（模块第 7 天） | [day21-架构拆分](day21-架构拆分/) | `app/`（状态/相机/场景/输入/命令行）、`render/`（全部 GL）、`ui/control_panel`、`main.cpp` 2200→368 行、`inline` 全局状态、四处去重 | [releasenote](day21-架构拆分/releasenote.md) |
| 22 | 元素数据层对齐与补全（阶段 A 第 1 天） | [day22-元素数据补全](day22-元素数据补全/) | `elements.json` 11→14 字段（`neutronCount` / `block` / 离子半径 + 中文名，43 条离子记录）、`IonInfo`、`massNumber()`、5 条新校验、`--dump` 增 3 类信息 | [releasenote](day22-元素数据补全/releasenote.md)（`version: pending`） |
| 23 | `AtomState` 收拢 + 2D 玻尔视图（阶段 A 第 2 天） | [day23-原子状态与2D视图](day23-原子状态与2D视图/) | `app/atom_state.h`（z/charge/view 唯一来源）、`app/view_mode.h`、`ui/atom_view_2d.*`（ImDrawList 画核与壳层）、`electronsByShell()` 统一聚合、`V` / `+` / `-` 快捷键、`--dump-shells` | [releasenote](day23-原子状态与2D视图/releasenote.md)（`version: pending`） |
| 24 | 3D 原子核 + 电子壳层（阶段 A 第 3 天） | [day24-原子核与电子壳层](day24-原子核与电子壳层/) | `data/nucleus_layout.*`（六方层堆 + 哈希分质子）、`scene/atom_scene.*`（实例化几何）、`shaders/atom.*`（实例化球）、壳层两趟透明排序、`A` / `N` / `E` 快捷键、键位表、`--dump-atom3d` | [releasenote](day24-原子核与电子壳层/releasenote.md)（`version: pending`） |
| 25 | 离子晶体：NaCl 与 2×2×2（阶段 A 第 4 天） | [day25-离子晶体](day25-离子晶体/) | `data/crystal.*`（分数坐标 / 周期近邻 / 复制）、`data/crystal_loader.*`（14 类校验）、`scene/ionic_scene.*`、`assets/data/crystals/{index,nacl}.json`、`I` 键与晶体/原子模型互斥、`--dump-crystal` | [releasenote](day25-离子晶体/releasenote.md)（`version: pending`） |
| 26 | 电子跃迁示意：能级图点击激发 + 三处联动（阶段 A 第 5 天） | [day26-电子跃迁](day26-电子跃迁/) | `orbital/element.*`（Rydberg / 查表跃迁、色带、`excitationTargets`）、`app/excitation.*`（三相位 500 ms 状态机）、`assets/data/transitions.json`、能级图可点击虚拟目标行与箭头、2D 跳层、3D 回落闪光、`--dump-transition`；**全部控制台输出改英文 ASCII** | [releasenote](day26-电子跃迁/releasenote.md)（`version: pending`） |
| 27 | 阶段 A 收口：main 瘦身 + 首次 CTest + 发版（阶段 A 第 6 天） | [day27-阶段A收口](day27-阶段A收口/) | `src/app/window.*`、`render::printContextInfo/drawScene`、`scene::printMoleculeSummary`、`tests/`（CTest 2 组 915 断言）、`main.cpp` 412→244 行、版本 `0.3.2` | [releasenote](day27-阶段A收口/releasenote.md)（`version: 0.3.2`，与 D25/D26 拼成一次 Release） |
| 27+ | WebAssembly 构建打通（D27 补记，并入 `0.3.2`） | `wasm-编译支持/`（未提交，见 main 工作树本地目录） | `emcmake` 实际编过（Emscripten 3.1.69，0 告警）、`web/shell.html`、`.github/workflows/web.yml`、无头 Chromium 实测可运行；`build.yml` 未改 | 并入 [day27 releasenote](day27-阶段A收口/releasenote.md) |


## 阶段总览

| 阶段 | 天数 | 目录 | 内容 |
|---|---|---|---|
| A | D22–D27 | [day22-27-原子与离子](day22-27-原子与离子/) | 元素数据补全 → 2D 玻尔视图 → 3D 原子核与壳层 → 离子晶体 → 电子跃迁 → 收口与 CTest；`v0.3.1`（D24 提前）、`v0.3.2`（D27 收口） |
| B（计划） | D28–D33 | `day28-*` ~ `day33-*` | 化学规则引擎与 118 元素数据；收口 `v0.4.0` |
| C（计划） | D34–D38 | `day34-*` ~ `day38-*` | 周期表补全（118 格 + 镧系/锕系）与元素详情 / 离子；收口 `v0.5.0` |
| D（计划） | D39–D42 | `day39-*` ~ `day42-*` | 能级图与轨道面板接入新引擎；收口 `v0.6.0` |
| E（计划） | D43–D49 | `day43-*` ~ `day49-*` | UI 重做（App Shell / 检查器 / 浮层 / 响应式）；收口 `v0.7.0` |
| 顺延 | D50+ | 待排期 | Web / WebAssembly、晶体与晶胞迭代、分子编辑器、`1.0.0`（见 [backlog.md](https://github.com/smallinkfish1/Cpp-OpenGL-molecule-viewer/blob/main/devlog/backlog.md)） |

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

1. 在对应 `dayNN-xxx/` 下写两份 md；
2. 再写一份 `releasenote.md`（front matter 里写 `version`，正文就是这个版本的发布说明）；
3. 在 `使用说明` 的最后一节写「今日功能的变化与修改」，给你可直接复制的 `git commit` 建议；
4. 更新上面这张索引表。

## 版本与发版

**版本号怎么数**（规则全文见 [generalplan.md](https://github.com/smallinkfish1/Cpp-OpenGL-molecule-viewer/blob/main/devlog/generalplan.md)「版本号规则」；阶段表见 [milestone.md](https://github.com/smallinkfish1/Cpp-OpenGL-molecule-viewer/blob/main/devlog/milestone.md)）：

- 第一位 `0`：整个 0.x 阶段都不动，直到**最终收口日**才进 `1.0.0`（原 D49 节点已随 plan3 顺延）；
- 第二位 = **阶段（板块）**，由计划的阶段表定死：A = `0.3`、B = `0.4`、C = `0.5`、D = `0.6`、
  E = `0.7`、Web = `1.1`（走 `web-v` 线）；D50+ 的顺延阶段号待重新排期时再定；
- 第三位 = **这个阶段的第几次发布**，从 `.0` 起只增不减、**不复用**。所以「中途提前发一次」
  会让收口号往后挪：阶段 A 在 D24 发了 `0.3.1`，收口就变成 `0.3.2`。

发版**时机**是灵活的（你说够一次就发），但阶段边界不变、门槛不降；`1.0.0` 只出现在最终收口日。
发版前用 `git tag --sort=-v:refname | head -5` 核对「下一个未用号」。

发布流程由 [.github/workflows/build.yml](https://github.com/smallinkfish1/Cpp-OpenGL-molecule-viewer/blob/main/.github/workflows/build.yml) 负责：

- push 到 `main` → 两平台（Linux + Windows MSVC）编译验证，不发版；
- push `v*` tag → 两平台编译 + 创建 Release（附两个平台的包）；
- 手动触发 → 只编译。

**Release 正文现在直接取自本分支根目录的 `dayNN-*/releasenote.md`**（CI 在打 tag 时额外检出 `devlog` 分支到 `devlog-src`）。打 tag 后 CI 会：

1. 拿 tag 名去掉 `v` 得到版本号（`v0.2.0` → `0.2.0`）；
2. 找出所有 `version:` 等于这个版本号的 `releasenote.md`，**按天顺序**拼成一篇；
3. 用它当 Release 正文；一个都没找到才退回 `generate_release_notes`（按 commit 标题生成）。

所以 `releasenote.md` 的 front matter 是硬要求：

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
`releasenote.md` 给人看。

| tag | 指向 | 覆盖范围 |
|---|---|---|
| `v0.1.0` | Day 13 收尾（`85fba71`） | 球棍/填充模型、文件解析、ImGui 面板、原子拾取（当时还没有 `releasenote.md`，正文是自动生成的） |
| `v0.2.0` | Day 18 收尾 + CI 修好（`dad288b`） | 元素数据库、周期表、能级图、s/p 轨道；MinGW job 改用 checkout 拉依赖 |
| `v0.2.1` | Day 19 收尾后 | 五个 d 轨道、逐瓣索引区间、体积自检 |
| `v0.2.2` | Day 20 收尾后 | 电子云点云、径向函数、相位染色、四类统计自检 |
| `v0.3.0` | Day 21 收尾后（`3e652e4`，**已发**） | 架构拆分：四层目录、`main.cpp` 2200→368 行、行为不变 |
| `v0.3.1` | Day 24 收尾后（2026-12-13，**已发**） | 原子视觉补完：元素数据补全（D22）、`AtomState` + 2D 玻尔视图（D23）、3D 核与电子壳层（D24）——三天合成一篇 Release |
| `v0.3.2` | Day 27 收尾后（**已发**） | 阶段 A 收口：离子化合物、电子跃迁、原子场景抽离 + CTest |
| `v0.4.0` | Day 33 收尾后（计划） | 阶段 B 化学规则引擎：v2 数据、Aufbau/ElectronConfig、118 元素、旧模块切换 |
| `v0.5.0` | Day 38 收尾后（计划） | 阶段 C 周期表补全：118 格 + 镧系/锕系、元素详情、离子排布、缓存 |
| `v0.6.0` | Day 42 收尾后（计划） | 阶段 D 能级图与轨道面板接入新引擎（全部元素、能级交错、滚动） |
| `v0.7.0` | Day 49 收尾后（计划） | 阶段 E UI 重做：App Shell、检查器、周期表/能级图浮层、响应式与 HiDPI |
| `web-v1.1.0` | 顺延（D50+，待排期） | **Web / WebAssembly 网页版**（独立 workflow，不进桌面发布线）：等 UI 重做完成后再启动 |
| `v1.0.0` | 顺延（待定） | 最终收口；原 D49 节点随新计划顺延 |

> 上表从 `v0.3.1` 起按阶段收口发版，不再按「一天一个 tag」；`v0.4.0` 起按 [milestone.md](https://github.com/smallinkfish1/Cpp-OpenGL-molecule-viewer/blob/main/devlog/milestone.md) 与 [dailyplan.md](https://github.com/smallinkfish1/Cpp-OpenGL-molecule-viewer/blob/main/devlog/dailyplan.md) 排。
> 阶段制的收口日才打 tag，中间的功能日**只写 `releasenote.md` 但 `version` 填 `pending`**，
> 这样 CI 不会把它们误拼进 Release 正文（详见 [generalplan.md](https://github.com/smallinkfish1/Cpp-OpenGL-molecule-viewer/blob/main/devlog/generalplan.md)「每天固定交付物」）。


打 tag 的时机：当天文档写完、编译零告警、用户确认功能没问题之后。
**`releasenote.md` 要在打 tag 之前提交并 `git push origin devlog`**，否则 tag 指向时 CI 读不到它，
只能退回自动生成的说明。

版本号的唯一来源是 `CMakeLists.txt` 里的 `project(... VERSION x.y.z)`，
它经 `APP_VERSION` 编译进程序，`--version` 与窗口启动日志都会打印。
**tag 名必须和这个数字一致**，否则用户下载的包跑起来会自报另一个版本：

- 之前 `project(VERSION 0.14.0)`（按天数写的）配 `v0.2.0` 的 tag，
  包里跑起来打印 `v0.14.0`，属于自相矛盾；打完 tag 之后已改成 `0.2.0`。
- 从此只按语义化版本走：`0.2.0` → 下一个功能版本 `0.3.0`，
  不再用天数当版本号（天数在本分支的目录名里已经表达了）。
- 发版顺序：改 `project(VERSION)` → 编译 → 提交 → 打 tag → push。
  `main.cpp` 里 `#ifndef APP_VERSION` 的后备值只是给非 CMake 构建兜底，
  也要跟着改，但以 CMake 为准。



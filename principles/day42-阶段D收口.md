# 第 42 天实现原理：阶段 D 收口（v0.6.0）

阶段 D（D39–D42）第 4 天，也是收口日：**不新增功能**，只做全流程验收、清理清单扫描、
文档补全、版本号与发版准备。前三天交付了能级图改读引擎 `OrbitalState`（D39）、
能级图支持全部 118 元素 / f 区 7 框 / 滚动定位 HOMO（D40）、轨道面板亚层列表由引擎 `subshells` 生成（D41）；
今天把阶段 D 散落的说明收拢成一份可发布的版本。

---

## 1. 今天改了什么

| 项 | 内容 | 原因 |
|---|---|---|
| `CMakeLists.txt` | `project(MoleculeViewer VERSION 0.5.0 ...)` → `0.6.0` | 版本唯一来源；`--version` 与启动日志读它；tag `v0.6.0` 必须与它一致 |
| `docs/data-sources.md` | 新增第 8 节「阶段 D 展示层约定与不确定性（D39–D42）」 | 写清能级图 / 轨道面板哪些是引擎结果、哪些是展示规则（`rank` 排序、f 7 框、滚动、价层判据、形状按 `l` 过滤、f 提示），以及本阶段不改数据与 `--dump*` |
| `README.md` | 版本段改 `0.6.0`、devlog 段补阶段 D 总览与 Day 15–42 归档、Release 拼接示例补 `v0.6.0` 由 Day 39–42 四篇组成；能级图特性补 118 元素 / 7 框 / 滚动 | 用户约定：README 随功能 / 版本同步更新并提交 |
| `AGENTS.md`、`devlog/{dailyplan,milestone,generalplan}.md` | D42 / 阶段 D 完成、阶段总表与 tag 表、进度快照、清理清单 D42 结果、下一开发日 D43 | 计划文档跟着代码改 |
| devlog 分支 | 新增 `principles/day39-42-能级图与轨道接入.md`（阶段总览）、`principles/day42-阶段D收口.md`（本文）、`releasenotes/day42-阶段D收口.md`；`releasenotes/day39–41-*.md` 的 `version: pending` 回填 `0.6.0`；`README.md` 索引 / 树 / 阶段总览 / tag 表同步 | `build.yml` 在打 tag 时按 `version` 从 devlog 分支拼 Release 正文；打 tag 前必须先 push |

本日**没有**改 C++ 源代码（除 `CMakeLists.txt` 版本行），已有测试与 `--dump*` 输出与 D41 逐字节一致。

---

## 2. 阶段 D 验收全流程（GUI 预期，由用户自查）

数据层已由 `ctest`、118 元素遍历与 30 条 `--dump*` 全覆盖；以下是启动 GUI 后的预期结果，
对应 `devlog/dailyplan.md` D42「周期表点 U → 详情 → 能级图 → 轨道 → 2D/3D → 离子切换」：

### 2.1 周期表点 U（Z=92）

- 周期表窗口点 `U`：详情区切到 Uranium，Z=92，`block f`，`config 1s2 2s2 2p6 3s2 3p6 3d10 4s2 4p6 4d10 5s2 5p6 4f14 5d10 6s2 6p6 5f3 6d1 7s2`，
  `shells 2 8 18 32 21 9 2`，`energy order … 7s2 5f3 6d1`（4f 在 5d 之前、5f 在 6d 之前）。
- 氧化态按钮 / `+` `-` 切换：点 `U3+` 后详情排布式、能级图、2D 玻尔视图、3D 壳层同步变化；
  按 `-` 回中性恢复 `5f3 6d1 7s2`。

### 2.2 能级图（D39 + D40）

- 按 `L` 打开 `Energy Levels`：U 窗口约 312 px 宽、位于 `(360, 60)`，画布在滚动子窗口内（800×600 时可见约 9 行）；
  初始滚动在顶部附近，可见 `7p (excitation target)`、`6d 1/10`、`5f 3/14`（7 个框，前三个 ↑）、`7s 2/2` …；
  滚轮向下可一直看到 `1s 2/2`，无裁切；**5f 在 6d 下方、4f 在 5d 下方**。
- 切到 Fe：能级图自动滚到 HOMO 附近（`3d ↑↓ ↑ ↑ ↑ ↑ 6/10`、`4s ↑↓ 2/2`），4s 在 3d 下方；
  切到 Cr：`3d 五个 ↑`、`4s 一个 ↑`（与 `1s2 2s2 2p6 3s2 3p6 3d5 4s1` 一致）；
  点 Fe 的 `Fe3+`：4s 行保留为 `[  ] 0/2`，3d 为 `5/10`；
  点 Cr `Cr3+`：3d3；点 O `O2-`：2p6；
  点能级图顶部 `excitation target` 空框：吸收 / 回落箭头与光子行照常（D26 行为不变）。
- 切到 Pd（Z=46）：5s 占位 `(next to fill)` 在 4d 与 4p 之间（D40 rank 排序修正）。

### 2.3 轨道面板（D41）

- 默认 O：`ORBITAL SHAPE → Subshell` 显示 `2s (2 e-)`，下拉为 `2s (2 e-)`、`2p (4 e-)`；
  选 `2p` 后 `Shape` 只剩 `p_x / p_y / p_z`，当前 `p_z`，3D 中画 p 哑铃。
- 点 Fe：`Subshell` 下拉为 `3d (6 e-)`、`4s (2 e-)`（默认 `3d`），`Shape` 只剩 5 个 d，当前 `d_z2`；
  勾 `All subshells` 后列表出现 `1s (2 e-)`、`2s`、`2p`、`3s`、`3p`、`4s`、`3d`。
- 点 Cr：`3d (5 e-)` 与 `4s (1 e-)`；点回 H：`Subshell` 回退到 `1s (1 e-)`、`Shape` 只剩 `s`，不崩。
- 点 U：`Subshell` 为 `5f (3 e-)`、`6d (1 e-)`、`7s (2 e-)`，默认回退到可画的 `6d (1 e-)`（`d_z2`）；
  手动选 `5f (3 e-)`：形状区显示 `f shape not implemented yet` 与
  `choose an s / p / d subshell to view its shape`，3D 中不画轨道且不隐藏分子；选回 `6d` / `7s` 恢复。
- `Show in 3D view` / `O` 键、`Opacity`、`Hide molecule` 照常；`--dump-orbital` 九种形状输出不变。

### 2.4 2D / 3D 视图与离子切换

- 按 `V` 在 2D 玻尔视图 / 3D 视图间切换：U 的 2D 壳层 `2 8 18 32 21 9 2` 与能级图 / 详情一致；
  3D 原子模型（`A`）、离子晶体（`I`）互斥关系不变。
- 按 `+` / `-` 切电荷（如 Fe → Fe²⁺ → Fe³⁺ → Fe → O²⁻）：周期表详情、能级图（含滚动定位）、
  轨道面板（亚层列表 / 形状过滤 / 回退）三处同步更新，无残留旧选择。

---

## 3. 收口验证

### 3.1 构建与测试

```bash
cmake --build build --clean-first -j 4     # 全量重编：0 warning
ctest --test-dir build --output-on-failure
#   3/3 passed：element_data 6457、crystal_data 48、chemistry_data 28170 checks
./build/molecule_viewer --version          # Molecule Viewer v0.6.0
```

### 3.2 118 元素遍历

对 `assets/data/elements.json` 中全部 118 个元素逐个运行：

- `--dump <symbol>`：退出码 0，包含 `atomic number : Z` 与 `config        :`；
- `--dump-levels <symbol>`：退出码 0，包含 `Z=Z` 与 `energy ^`。

结果：`elements: 118  bad_count: 0`。D40 另曾逐段检查 `--dump-levels` 的 rank 单调性（0 违例），
本日回归输出与 D40 基线逐字节一致。

### 3.3 全量 `--dump*` 回归与缓存自检

30 条命令（`--dump O/Au/Og/Xx`、`--dump-levels H/Na/Fe/Fe 3`、`--dump-shells Fe/Fe 2/Fe 3/Fe 27/Fe -4/O -2/H 1`、
`--dump-atom3d Fe/Fe 2/O -2`、`--dump-crystal nacl/nacl 0/nacl 2`、`--dump-transition Fe/H/H 0 2p 3s/Na 1`、
`--dump-orbital p_z`、`--dump-cloud 3dz2`、`--dump-table`、`--dump C/H`）与 D40 基线（`build/regress/d40`）比较：

- 输出 **30/30 逐字节一致**（`DIFFS: []`）；
- 非零退出仅 3 条预期错误：`--dump Xx`（#4）、`--dump-shells Fe 27`（#11）、`--dump-crystal nacl 0`（#19），均为 255；
- `--dump-cache-stats` 退出码 0（实测 `hits 11682 / misses 118 / pointers stable / all valid`，耗时随机器浮动）；
- `--dump-orbital`（省略形状）退出码 0，九种 s / p / d 形状自检不变。

### 3.4 清理清单扫描（D42 一遍）

| 检查项 | 命令 | 结果 |
|---|---|---|
| 旧模块 | `grep -rn "orbital/element" src tests` | 空 |
| JSON 访问 | `grep -rnE "include.*nlohmann" src/` | 仅 `chemistry/element_database.cpp`、`chemistry/transition.cpp`、`data/crystal_loader.cpp`（3 个文件） |
| UI 解析 | `grep -rn "json::" src/ui src/scene` | 空 |
| 第二份洪特实现 | `grep -rn "splitElectrons" src tests`；`grep -n "paired\|single" src/ui/energy_diagram.cpp` | 仅注释 2 行；`energy_diagram.cpp` 仅图例 / 注释文本，无实现 |
| 字符串拼接 | `grep -rn "configText\|configAscii" src/` | `configText = buildConfigText(...)` 只在 `chemistry/electron_config.cpp`，其余只读 |
| 旧字段 | `elements.json` 查 `subshells` / `electronConfiguration` / `ions` / `category` | 无匹配 |
| 控制台 ASCII | `python3 ~/.cache/mv-scripts/scan_zh.py` | `TOTAL 0` |
| 分层 | 低层 include 检查；glad 行数 | `chemistry/ data/ scene/ orbital/` 不 include glad / GLFW / ImGui（仅注释提及）；`chemistry/` 无 glm；glad 恰好 3 行 |
| 测试 | `tests/CMakeLists.txt` 链接 | 3 个测试均只链 `mv_data`，不链 GL / GLFW / ImGui；`ctest` 3/3 |
| 遗留临时文件 | `ls assets/data/elements.v2.json`；`grep -rn "dump-element" src/` | 文件与命令均不存在 |

### 3.5 规范 / 行数

- `main.cpp`：246 行（≤ 246 收口上限）。
- `energy_diagram.h / .cpp`：78 / 718 行；`orbital_panel.h / .cpp`：65 / 284 行；`control_panel.cpp` 549 行；
  `scene.cpp` 239 行；`renderer.cpp` 1222 行；`chemistry/` 无改动。
- WebAssembly：本轮仍按冻结约定未提交 `CMakeLists.txt` 的两条 Web 修正；阶段 D 无 Web 改动，
  wasm 回归沿用 D38 的验证结果（临时套用冻结修正后 0 warning 编过并已还原）。

---

## 4. 改动文件与提交

| 文件 | 改动 |
|---|---|
| `CMakeLists.txt` | `project(VERSION 0.6.0)` |
| `docs/data-sources.md` | 新增第 8 节（阶段 D 展示层约定：能级图 / 轨道面板 / 数据命令不变） |
| `README.md` | 版本段 `0.6.0`、能级图特性补全、devlog 阶段 D 总览与归档范围、Release 拼接示例 |
| `AGENTS.md`、`devlog/{dailyplan,milestone,generalplan}.md` | D42 完成、阶段 D 收口、tag 表与进度快照、清理清单 D42 结果、下一开发日 D43 |
| devlog 分支：`principles/day39-42-能级图与轨道接入.md`、`principles/day42-阶段D收口.md`、`releasenotes/day42-阶段D收口.md`、`releasenotes/day39–41-*.md`、`README.md` | 阶段总览、收口原理、四篇发布说明同填 `0.6.0`、索引与 tag 表 |

提交建议（已按此提交）：

```bash
# main
git add CMakeLists.txt docs/data-sources.md README.md AGENTS.md \
        devlog/dailyplan.md devlog/milestone.md devlog/generalplan.md
git commit -m "chore(release): 阶段 D 收口（0.6.0）与展示层文档更新"
# devlog 分支（worktree ../molecule-viewer-devlog）
git add principles/day39-42-能级图与轨道接入.md principles/day42-阶段D收口.md \
        releasenotes/day39-能级图读取OrbitalState.md \
        releasenotes/day40-能级图支持全部元素与能级交错.md \
        releasenotes/day41-轨道选择列表由引擎生成.md \
        releasenotes/day42-阶段D收口.md README.md
git commit -m "docs(day42): 阶段 D 收口总览、原理与 0.6.0 发布说明"
```

---

## 5. 已知限制

- **f 轨道形状未实现**：`ShapeKind` 仍只有 s / p / d 九种；选到 f 亚层只提示
  `f shape not implemented yet` 并不绘制。7 个 f 形状网格在 `devlog/backlog.md` 等 D50+ 排期。
- **价层判据是教学简化**：最大占据 n 壳层（有 d/f 占据时只列 d/f）+ 部分填充 d/f + 邻外层 d/f；
  Hg 的 `4f14` 默认不列、Cu / Zn / Au 包含满 d10，需看全部时勾 `All subshells`。
- **轨道仍画在分子中心**、`m` 量子数与电子占用不映射到 3D 形状（既有技术债，未在本阶段处理）。
- **能级图最多 19 行、仅纵向滚动**；窗口宽度固定，HiDPI / 大字体拥挤留给阶段 E（D43–D49）统一处理。
- **GUI 验收项**：本环境无显示服务器，未截 GUI 截图；界面预期见 §2，由用户自查。
- **Web / wasm**：`CMakeLists.txt` 两条 Web 修正与 `web/`、`web.yml`、`src/app/input.cpp` 的 Web 段落
  继续冻结未提交，等 UI 重做收口后（D50+）处理。
- 下一阶段 **E：UI 重做（D43–D49，收口 `0.7.0`）**，从 D43「主题与 App Shell 骨架」开始。

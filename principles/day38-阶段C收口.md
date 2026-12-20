# 第 38 天实现原理：阶段 C 收口（v0.5.0）

阶段 C（D34–D38）第 5 天，也是收口日：不新增功能，只做**全量回归、文档补全、版本号与发版准备**。
前四天交付了 118 格周期表布局（D34）、元素详情面板（D35）、离子排布并入引擎（D36）、
中性排布缓存与 `--dump-cache-stats`（D37）；今天把本阶段散落在各天的说明收拢成一份可发布的版本。

---

## 1. 今天改了什么

| 项 | 内容 | 原因 |
|---|---|---|
| `CMakeLists.txt` | `project(MoleculeViewer VERSION 0.4.0 ...)` → `0.5.0` | 版本唯一来源；`--version` 与启动日志都读它；tag `v0.5.0` 必须与它一致 |
| `docs/data-sources.md` | 新增「7. 阶段 C 展示层约定与不确定性（D34–D38）」；修正 §3 缺失值显示说明（UI 用 ASCII `-`） | 把布局 / 分类 / 详情空值 / 氧化态按钮 / 离子半径 / 离子排布规则 / 缓存的来源与「哪些不是数据」写清楚，避免把展示约定或规则计算结果误当实测数据 |
| `README.md` | 版本段改为 `0.5.0`（阶段 C「周期表补全与元素详情 / 离子」收口）；devlog 段补阶段 C 总览与 Day 15–38 归档；Release 拼接示例补 `v0.5.0` 由 Day 34–38 五篇组成 | 用户约定：README 随功能 / 版本同步更新并提交 |
| `AGENTS.md`、`devlog/{dailyplan,milestone,generalplan}.md` | D38 完成、阶段 C 完成、下一开发日 D39；技术债与基线同步 | 计划文档跟着代码改 |
| devlog 分支 | 新增 `principles/day34-38-周期表补全.md`（阶段总览）、`principles/day38-阶段C收口.md`（本文）、`releasenotes/day38-阶段C收口.md`；`releasenotes/day34-*.md` ~ `day37-*.md` 的 `version: pending` 回填 `0.5.0`；`README.md` 索引 / 树 / 阶段总览 / tag 表同步 | `build.yml` 在打 tag 时按 `version` 从 devlog 分支拼接 Release 正文；必须打 tag 前 push |

本日**没有**改动任何 C++ 源代码（除 `CMakeLists.txt` 版本号），所以已有测试与 `--dump*` 输出应逐字节不变。

## 2. `docs/data-sources.md` 新增第 7 节要点

1. **布局与分类（D34，纯展示）**：`tableSlotOf()` 推导位置（主表 18×7；f 区两行从第 3 列起 15 格；
   `(6,3)` / `(7,3)` 是 `57-71` / `89-103` 占位格）；`categoryOf()` 的分类规则（镧系 / 锕系、d 区整块
   过渡金属、p 区类金属与非金属名单、其余后过渡金属）；明确「分类边界是教科书常见划分，只用于配色，
   不声称 IUPAC 唯一分类」；分类色与 `cpk_color` 是两套。
2. **详情面板（D35）**：缺失值显示 ASCII `-`（不是 0、不伪造）；氧化态按钮来自 `common_oxidation_states`，
   选中态反查 `atom.charge`，非列表电荷没有按钮亮；`ionic radius` 只在 `common_ions` 有登记且
   `radius_pm > 0` 时显示（37–118 无登记；Cr⁶⁺ 有按钮无半径）；氧化态与登记离子来源不同、不完全重合是有意保留。
3. **离子排布（D36，规则计算而非数据）**：阳离子先失最外层（`n` 大先、同 `n` 时 `l` 大先，剥空可动内层），
   阴离子按 Aufbau 续填；`|charge| <= 8` 且不超过总电子数；属于教学示意，不覆盖复杂配位化学 / 高价态真实结构。
4. **缓存（D37，纯运行时优化）**：固定 119 格只存 `charge == 0`，指针稳定、不改数值；
   `--dump-cache-stats` 的固定预期（`hits 11682 / misses 118`）；缓存不落盘、不进 JSON；
   热重载元素库需重建引擎。

## 3. 收口验证

### 3.1 构建与测试

```bash
cmake --build build -j 4 --clean-first   # 全量重编：0 warning
ctest --test-dir build --output-on-failure
#   3/3 passed：element_data 6457、crystal_data 48、chemistry_data 28170 checks
./build/molecule_viewer --version        # Molecule Viewer v0.5.0
```

### 3.2 全量 `--dump*` 回归（30 条 + 缓存自检）

用与 D37 相同的 30 条命令（覆盖 `--dump O/Au/Og/C/H/Xx`、`--dump-levels H/Na/Fe/Fe 3`、
`--dump-shells Fe/Fe 2/Fe 3/Fe 27/Fe -4/O -2/H 1`、`--dump-atom3d Fe/Fe 2/O -2`、
`--dump-crystal nacl/nacl 0/nacl 2`、`--dump-transition Fe/H/H 0 2p 3s/Na 1`、
`--dump-orbital p_z`、`--dump-cloud 3dz2`、`--dump-table`）逐条对比 D37 基线：

- **输出 30/30 逐字节一致**（0 差异）；
- 退出码：`--dump Xx`、`--dump-shells Fe 27`、`--dump-crystal nacl 0` 均为 255（预期错误），其余 0；
- `--dump-cache-stats`：退出码 0，输出 `hits 11682 / misses 118 / pointers stable / all valid`，
  耗时随机器浮动（本次约 0.2–0.3 ms，单遍约 0.002–0.003 ms）。

### 3.3 架构与规范扫描

| 检查 | 命令 | 结果 |
|---|---|---|
| glad 只在 3 处 | `grep -rnE "^[[:space:]]*#[[:space:]]*include[[:space:]]*<glad" src/ \| wc -l` | 3（`main.cpp` / `shader.h` / `render/renderer.cpp`） |
| nlohmann 只在 3 文件 | `grep -rln "nlohmann/json" src/` | `chemistry/element_database.cpp`、`chemistry/transition.cpp`、`data/crystal_loader.cpp` |
| 源码字符串字面量无非 ASCII | `python3 ~/.cache/mv-scripts/scan_zh.py` | `TOTAL 0` |
| `main.cpp` 行数上限 | `wc -l src/main.cpp` | 246（D38 上限 ≤ 246，达标） |
| 测试断言数 | 直接运行 `build/tests/test_{element,crystal,chemistry}` | 6457 / 48 / 28170，0 failures |

### 3.4 WebAssembly 回归（每阶段收口一次）

按 `AGENTS.md` 约定，阶段收口日要跑一次 `emcmake` + build。本工作树按冻结约定**不含**已记录的
两条 Web CMake 修正（备份在 `~/.cache/mv-scripts/web-backup-20261219/CMakeLists.txt`）：
`--preload-file=` 必须写成单个 token（否则 CMake 去重吞掉第二个选项），以及 `-sMINIFY_HTML=0`
（Debian 包缺少 `html-minifier-terser`）。本次收口验证时临时套用这两条修正后构建：

```bash
bash ~/.cache/mv-scripts/with_em.sh emcmake cmake -S . -B build-web -DCMAKE_BUILD_TYPE=Release -DMV_BUILD_WEB=ON
bash ~/.cache/mv-scripts/with_em.sh cmake --build build-web -j 4
#   0 warning；生成 build-web/molecule_viewer.{html,js,wasm,data}
```

随后立即还原 `CMakeLists.txt`，确认 `git diff CMakeLists.txt` 只剩 `project(VERSION 0.5.0)` 一行。
未提交任何 Web / wasm 改动（保持冻结到 UI 重做收口后）。

## 4. 四个面板回归预期（本环境无显示服务器，未截屏，由用户自查）

数据层已由 `--dump*` 与 `ctest` 全覆盖；以下是启动 GUI 后应看到的结果：

### 4.1 周期表（118 格）

- **1280×720 默认窗口**：周期表窗口宽 652 px（18 列 × 32 px 格子 + 24 px 周期号列 + 边距），
  贴着屏幕右侧（约 x=612, y=60），不压住左侧控制面板；9 行（1–7 周期 + 镧系 / 锕系两行）全部可见；
  第 6 / 7 周期第 3 列是灰底占位格 `57-71` / `89-103`，La–Lu 在下方第 8 行第 3 列起 15 格、Ac–Lr 在第 9 行；
  18 格 × 9 行无重叠、无越界；主表空位（第 1 周期第 2–17 列、第 2/3 周期第 3–12 列）为空。
- **800×600 默认窗口**：窗口宽仍 652 px（格子仍 32 px、18 列，不重叠），但 `800 − 652 − 16 = 132 < 360`，
  窗口退到左上角 (10, 60)，会**盖住左侧控制面板**（既有布局限制，可拖动窗口）；内容高于 600 时窗口出现竖向滚动条，
  不裁切元素格；格子缩到 < 20 px 时只画符号、出现横向滚动条。
- 点击任意 1–118 号元素（如 57 La、71 Lu、89 Ac、103 Lr、118 Og）：详情区切换为该元素；
  分类底色与族列正确（s 区 / d 区 / p 区 / f 区颜色成块）；点 H 显示 `electronegativity 2.20` 等，选区无重叠。
- 选 O：英文名 Oxygen、Z=8、period 2、group 16、block p、category nonmetal、电负性 3.44、共价半径 0.66 A、
  范德华半径 1.52 A、氧化态 `-2, -1`、排布式 `1s2 2s2 2p4`、`shells 2 6`、`electrons 8    charge +0`；
  `Common oxidation states (ionic schematic)` 行出现 `O2-`、`O-` 两个按钮（按 `common_oxidation_states`），
  点 `O2-` 后该按钮高亮、`1s2 2s2 2p6`、`shells 2 8`、`ionic radius  140 pm   (Shannon 1976, CN=6)`。
- 选 He 或 118 Og：无氧化态列表时显示 `(none listed)`，电负性 / 共价半径 / 范德华半径缺失处显示 `-`。

### 4.2 能级图

- 选 Cr（`Z=24`，例外元素）：能级图 4s 为 1 个电子（`[↑]`）、3d 为 5 个电子（5 个单占方框），
  与排布式 `…3d5 4s1` 一致；选 Fe：3d⁶、4s²，4s 行画在 3d 行之后（上方能量更高）。
- 选 Fe 点 `Fe3+`：4s 行保留且为 `[  ] 0/2`，3d 行 `5/10`；点回 `Atom` 恢复 3d⁶、4s²。
- 选 Fe 连按 9 次 `+`（charge +9）：能级图窗口的行全部消失（不残留旧图），周期表详情红字
  `invalid: charge 9 is out of supported range [-8, 8]`；窗口不崩，按 `-` 回到合法电荷立即恢复。
- 点击能级图上的空轨道仍能触发 D26 的跃迁示意（虚拟目标行、吸收 / 回落箭头与光子颜色），行为与 D26 相同。

### 4.3 轨道（3D 形状）

- 轨道形状下拉框仍可选 s / px / py / pz / dxy / dyz / dxz / dx2y2 / dz2；图形、颜色与法线正常（D18–D19 不变）；
  参数面板与轨道渲染无变化，无 Z-fighting 或整片色块。

### 4.4 电子云

- 选 `3d_z2`：3 瓣分布、`<r>` / 采样统计与 `--dump-cloud 3dz2` 一致；相位两色正常；
  切换 n / 角向 / 点数 / 点径 / 不透明度后点云重新采样；控制面板摘要行与 `--dump-atom3d` 一致。
- 3D 原子核与壳层（`A`）、离子晶体（`I`）、2D 玻尔视图（`V`）按键切换正常，互斥关系不变。

## 5. 改动文件与提交

| 文件 | 改动 |
|---|---|
| `CMakeLists.txt` | `project(VERSION 0.5.0)` |
| `docs/data-sources.md` | 新增第 7 节（阶段 C 展示层约定与不确定性）；修正缺失值显示说明 |
| `README.md` | 版本段 `0.5.0`、阶段 C 总览与归档、Release 拼接示例 |
| `AGENTS.md`、`devlog/{dailyplan,milestone,generalplan}.md` | D38 完成、阶段 C 收口、下一开发日 D39、基线与 tag 表 |
| devlog 分支：`principles/day34-38-周期表补全.md`、`principles/day38-阶段C收口.md`、`releasenotes/day38-阶段C收口.md`、`releasenotes/day34–37-*.md`、`README.md` | 阶段总览、收口原理、五篇发布说明同填 `0.5.0`、索引与 tag 表更新 |

提交建议（已按此提交）：

```bash
# main
git add CMakeLists.txt docs/data-sources.md README.md AGENTS.md \
        devlog/dailyplan.md devlog/milestone.md devlog/generalplan.md
git commit -m "chore(release): 阶段 C 收口（0.5.0）与数据来源/文档更新"
# devlog 分支（worktree ../molecule-viewer-devlog；必须先 push 再打 tag）
git add principles/day34-38-周期表补全.md principles/day38-阶段C收口.md \
        releasenotes/day34-118格周期表布局.md releasenotes/day35-元素详情面板.md \
        releasenotes/day36-离子的电子排布.md releasenotes/day37-配置缓存与性能.md \
        releasenotes/day38-阶段C收口.md README.md
git commit -m "docs(day38): 阶段 C 总览、收口说明与 0.5.0 发布说明"
```

## 6. 已知限制与后续

- 本环境无显示服务器，没有截 GUI 截图；上面 §4 的预期结果由用户在带显示器的机器上核对。
- wasm 验证依赖的两条冻结 CMake 修正未提交（见 §3.4），解冻前 `build-web` 需要临时套用或等阶段 F 统一处理。
- 阶段 D（D39–D42）接续：删除能级图自带的洪特分配（`splitElectrons`），改读 `chemistry::SubshellResult` /
  `OrbitalState`，滚动定位 HOMO，轨道面板亚层列表由引擎生成；阶段收口版本 `0.6.0`。

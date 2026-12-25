# 第 40 天实现原理：能级图支持全部元素与能级交错

阶段 D（能级图与轨道面板接入新引擎）第 2 天。

D39 已经把能级图的箭头改成逐轨道读引擎 `OrbitalState`，但**布局**还是按早期
「前 36 个元素、s/p/d、一屏放得下」的假设写的：

| D39 结束时的布局假设 | 118 元素下会发生什么 |
|---|---|
| 最宽是 d 层 5 个框（`kWidestL = 2`、`kMaxBoxes = 5`） | f 区 7 个框会伸进右侧计数列 / 窗口外 |
| 行按「引擎结果 + 末尾追加占位 / 目标行」 | 追加的行不一定在 rank 末尾：Pd 例外 `4d10 5s0`，引擎结果没有 5s，占位 5s（rank 8）被追加到 4d（rank 9）之后，画出来能量顺序反了 |
| 窗口高度一次性定死（`ImGuiCond_FirstUseEver`） | 切到 f 区元素 19 行，窗口装不下、最高 / 最低能级被截断 |
| 没有滚动容器 | 800×600 下 19 行 × 30 px = 570 px 的能级画布必然超出窗口 |

D40 只改 `src/ui/energy_diagram.{h,cpp}`，把这三件事补齐：**行序严格按 `rank`、
f 区 7 框、画布可滚动并在切换元素后自动落到 HOMO**。

---

## 1. 行序：按 `rank` 稳定排序一次

`refresh()` 建行的顺序原来是：

1. 引擎 `ion.subshells`（已经按 rank 升序）；
2. 若所有已占据亚层都满了，找 `aufbauSubshells()` 里第一个不在结果里的亚层，追加在**末尾**当占位行；
3. `chemistry::excitationTargets(ion, 3)` 给出 HOMO 之上的前 3 个空亚层，不存在于 rows 的追加在**末尾**。

第 2 步的注释原来写着「填充是连续的，第一个空缺的层一定比现有层能量都高，直接追加到末尾」——
这在「没有例外补丁」时成立，但例外元素会打破它：Pd 的基态是 `4d10`（5s 空，5s 没进
`subshells`），于是「第一个空缺」是 5s，它的 rank 是 8，而现有最后一层 4d 的 rank 是 9，
追加到末尾后画面上 5s 跑到 4d **上面**去了。同样的风险也存在于目标行。

修正很直接：所有行都建完后，按 `key.rank` 做一次稳定排序：

```cpp
// D40：纵向位置严格按 rank 升序（低能量在下、高能量在上）。
// 占位行 / 虚拟目标行是按规则补进来的，可能落在已有亚层之间
// （例如 Pd 例外 5s 空、4d 满时，5s 占位（rank 8）在 4d（rank 9）之前），
// 不能假设它们追加在末尾，统一按 rank 稳定排序。
std::stable_sort(rows.begin(), rows.end(),
                 [](const LevelRow& a, const LevelRow& b)
                 { return a.subshell.key.rank < b.subshell.key.rank; });
```

- 引擎结果本身已经是 rank 升序，排序不会改变 U / Fe / Cr 这类元素的顺序（稳定排序保序）；
- 补出来的行（占位 / 激发目标）回到它应在的能量位次；
- 之后所有逻辑（HOMO 扫描、fromRow / toRow、点击目标判断、ASCII 打印）都只依赖
  「rows 下标越大能量越高」，不再假设「补的行在末尾」。

实测 `--dump-levels Pd`（从上到下 = 高能到低能）：

```text
  4f     [  ][  ][  ][  ][  ][  ][  ]  0/14   (excitation target)
  6s     [  ]                          0/2   (excitation target)
  5p     [  ][  ][  ]                  0/6   (excitation target)
  4d     [^v][^v][^v][^v][^v]          10/10
  5s     [  ]                          0/2   (next to fill)
  4p     [^v][^v][^v]                  6/6
  ...
```

5s 占位现在正确地位于 4d 与 4p 之间（rank 8），而不是跑到最顶上。

### 1.1 118 元素行序检查

写了一段临时脚本（不进仓库），对 118 个元素逐个跑 `--dump-levels <symbol>`
（包含中性与常见氧化态各段），把每个 `energy ^` 区间里的行名取出，检查
「从上到下 rank 单调不增」。结果：

```text
order_bad_count: 0
```

包括所有例外元素（Cr / Cu / Pd / Ag / Au / Pt / La / Ce / Gd / Ac / Th / Pa / U / Np / Cm / Lr 等）
与所有离子段，没有一行违反 Madelung 顺序。

---

## 2. f 区 7 个框：宽度与 ASCII 对齐

### 2.1 窗口里的格子宽度

```cpp
constexpr int   kWidestL  = 3;   // D40：f 层 7 个框是最宽的（s1 / p3 / d5 / f7）
constexpr int   kMaxBoxes = 2 * kWidestL + 1;   // 7
```

- `gridW = kMaxBoxes * (kBoxW + kBoxGap) = 7 × 20 = 140 px`；
- 左侧标签 38 px + 网格 140 px + 右侧计数 / 箭头 80 px → `contentW = 258 px`；
- 方框的循环本来就是 `row.subshell.orbitals.size()`（D39 已做），所以 f 行现在自动画出
  7 个框（`ml = -3..+3`），不再越界；
- 鼠标命中仍按 `relX / (kBoxW + kBoxGap)` 反算列号，并检查 `col < orbitals.size()`，
  7 列与 5 列走同一份代码。

### 2.2 窗口宽度与子窗口预留

滚动条和子窗口内边距会吃掉宽度，所以子窗口 / 主窗口宽度按样式实时算：

```cpp
const ImGuiStyle& style = ImGui::GetStyle();
const float childW = contentW + style.ScrollbarSize + style.WindowPadding.x * 2.0f + 4.0f;
const float winW   = childW + style.WindowPadding.x * 2.0f + 4.0f;
```

默认样式下约 `childW = 292 px`、`winW = 312 px`；窗口默认位置 `(360, 60)`，
800×600 下右边缘约 `360 + 312 = 672 < 800`，不会出屏。

### 2.3 ASCII 补齐宽度按「本图最宽亚层」算

`--dump-levels` 原来把每行补到 `kMaxBoxes * 4`（D40 前 = 20 字符）。
如果直接把 `kMaxBoxes` 改成 7，所有 s/p/d 元素的输出会平白多 8 个空格，
30 条回归基准就不再逐字节一致。所以改成**每个图单独算补齐宽度**：

```cpp
// D40：补齐宽度按本图最宽的亚层算（无 f 时仍是 5 个框 = 20 字符，输出与 D39 逐字一致；
// 有 f 时 7 个框 = 28 字符，所有行对齐）。不能写死 kMaxBoxes：那样 s/p/d 元素会多出空格。
int padBoxes = 5;
for (const LevelRow& row : state.rows)
    padBoxes = std::max(padBoxes, static_cast<int>(row.subshell.orbitals.size()));
```

- H / Na / Fe / Fe³⁺ 等没有 f 行的图：`padBoxes == 5`，输出与 D39 **逐字节相同**；
- U / Pd / lanthanide 等有 f 行的图：`padBoxes == 7`，所有 19 行（含 s/p/d 行）都补到 28 字符，
  右侧 `3/14`、`6/6` 等计数列整齐对齐（`--dump-levels U` 见 §4）。

---

## 3. 滚动子窗口与「切元素后自动落到 HOMO」

### 3.1 可见高度

```cpp
const float canvasH  = rowCount * kRowH;                       // kRowH = 30
const float maxViewH = std::clamp(ImGui::GetIO().DisplaySize.y * 0.45f, 160.0f, 420.0f);
const float viewH    = std::min(canvasH, maxViewH);
```

- 行数最多 19（一共只有 19 个可能的亚层；Og 占满 19 行，U 是 18 个有电子的亚层 + 7p 目标行）；
- 800×600 时 `maxViewH = 600 × 0.45 = 270 px`，可见 9 行，剩余 10 行靠滚动；
- 1080p 时 `maxViewH = 486 → 封顶 420 px`，可见 14 行；
- 行少时（如 H 4 行 = 120 px）`viewH = canvasH`，不出现滚动条。

### 3.2 画布放进 `BeginChild`

```cpp
ImGui::BeginChild("##levels", ImVec2(childW, viewH), ImGuiChildFlags_Border);
...
const ImVec2 canvasPos = ImGui::GetCursorScreenPos();
ImGui::InvisibleButton("##canvas", ImVec2(contentW, canvasH));
...  // 悬停 / 点击 / 绘制行 / 跃迁箭头 / tooltip
ImGui::EndChild();
```

- 子窗口有一个 ScrollBar（内容高度 `canvasH > viewH` 时自动出现），鼠标滚轮 / 拖滚动条都由 ImGui 处理；
- 行仍用整块 `InvisibleButton` 取 hover 与点击；`canvasPos` 是**屏幕坐标**（已含滚动偏移），
  所以「鼠标 y → 行号」「鼠标 x → 轨道列」的反算在滚动后依然正确；
- 绘制用的 `ImDrawList` 是当前子窗口的，自动被裁剪到子窗口可见区域，滚出视野的行不会画到窗口外；
- 标题、电荷、光子信息、图例、提示都留在子窗口外面，滚动时始终可见。

### 3.3 自动滚动到 HOMO（两帧）

切换元素或电荷后 `refresh()` 重建 `rows`，并置 `scrollToHomoFrames = 2`。
绘制时（子窗口内、创建内容之前）：

```cpp
if (state.scrollToHomoFrames > 0)
{
    // 把 HOMO 行居中显示（夹在 [0, 最大滚动] 内）；没有电子（如 H+）则回到顶部。
    const int homoIdx = std::max(homoRow, 0);
    const float centered = (rowCount - 1 - homoIdx) * kRowH + kRowH * 0.5f - viewH * 0.5f;
    const float targetY  = std::clamp(centered, 0.0f, std::max(0.0f, canvasH - viewH));
    ImGui::SetScrollY(targetY);
    --state.scrollToHomoFrames;
}
```

两个细节：

1. **`canvasPos` 的 y 映射**：行按 rank 升序存在 `rows`，绘制时 i 越大越靠上，
   所以第 i 行在内容坐标系里的顶部是 `(rowCount - 1 - i) * kRowH`；HOMO 行居中即
   `(rowCount - 1 - homoIdx) * kRowH + kRowH/2 - viewH/2`，再夹到 `[0, canvasH - viewH]`。
   没有电子（H⁺ 等 `homoRow == -1`）时按第 0 行算，目标为 0（顶部）。
2. **为什么保持两帧**：`SetScrollY` 只是把目标写进 `window->ScrollTarget`，ImGui 在**下一帧**
   `Begin` 时按那一刻的 `ScrollMax` 夹紧。刚切换元素的那一帧，子窗口的 `ScrollMax` 还是按上一元素
   内容算的（例如从只有 4 行的 H 切到 19 行的 U，旧的 `ScrollMax` 是 0）；如果只设一帧，目标会被
   旧 `ScrollMax` 夹成 0 并立刻清掉状态，就再也滚不过去了。保留两帧后，第二帧用的已经是新内容算出的
   `ScrollMax`，目标能正确生效。
3. 窗口高度：`ImGui::SetNextWindowSize(ImVec2(winW, 0.0f), ImGuiCond_Always)`，
   高度轴传 0 让 ImGui 每帧按内容（子窗口固定 `viewH` + 标题 / 光子 / 图例）自动适配，
   从 4 行切到 19 行不会截断；宽度固定为 `winW`。

---

## 4. 实测输出

`--dump-levels U`（D40 之前 f 行 7 框会越过计数列，其它行只补到 20 字符）：

```text
U  Uranium   Z=92

  energy ^
         |
  7p     [  ][  ][  ]                  0/6   (excitation target)
  6d     [^ ][  ][  ][  ][  ]          1/10
  5f     [^ ][^ ][^ ][  ][  ][  ][  ]  3/14
  7s     [^v]                          2/2
  6p     [^v][^v][^v]                  6/6
  5d     [^v][^v][^v][^v][^v]          10/10
  4f     [^v][^v][^v][^v][^v][^v][^v]  14/14
  6s     [^v]                          2/2
  5p     [^v][^v][^v]                  6/6
  4d     [^v][^v][^v][^v][^v]          10/10
  5s     [^v]                          2/2
  4p     [^v][^v][^v]                  6/6
  3d     [^v][^v][^v][^v][^v]          10/10
  4s     [^v]                          2/2
  3p     [^v][^v][^v]                  6/6
  3s     [^v]                          2/2
  2p     [^v][^v][^v]                  6/6
  2s     [^v]                          2/2
  1s     [^v]                          2/2
         |
```

- 共 19 行：18 个有电子的亚层 + 7p 激发目标（rank 18 最高，在最上面）；
- 5f（rank 16）在 6d（rank 17）**下方**，4f（rank 12）在 5d（rank 13）下方；
- 所有行的计数列对齐在 28 字符之后。

---

## 5. 测试与验证

| 项 | 结果 |
|---|---|
| 构建（`cmake --build build -j 4`） | 0 warning |
| `ctest` | 3/3 passed：`element_data` 6457、`crystal_data` 48、`chemistry_data` 28170 |
| 30 条 `--dump*` 与 D39 基线（`build/regress/d39`） | 逐字节一致，非预期差异 0（`--dump-levels H/Na/Fe/Fe 3` 因 `padBoxes = 5` 路径未变） |
| 118 元素 `--dump-levels` 行序检查 | 每段内 rank 单调不增，0 违例 |
| `--dump-levels U` | 19 行，f 行 7 个框，全部按 7 框宽对齐 |
| `--dump-levels Pd` | 5s 占位 `(next to fill)` 位于 4d 与 4p 之间 |
| 非 ASCII 字面量扫描 | `TOTAL 0` |
| glad include | 恰好 3 行 |
| `main.cpp` 行数 | 246（不变） |
| 新增数据层单测 | 无（纯 UI 布局改动；`chemistry_data` 已覆盖规则与轨道展开） |

---

## 6. GUI 预期结果（本环境无显示服务器，未截屏）

在带显示器的机器上启动 `./build/molecule_viewer`，按 `L` 打开 `Energy Levels`：

- **U（点周期表 U）**：窗口约 312 px 宽、位于 `(360, 60)`，右侧不超出 800 px 屏幕；
  能级区高 270 px（800×600 时可见 9 行），右侧出现纵向滚动条；
  初始滚动在顶部附近，可见 `7p (excitation target)` 一行、`6d 1/10`、`5f 3/14`（7 个框，前三个是 ↑）、
  `7s 2/2`、`6p 6/6`、`5d 10/10`、`4f 14/14`、`6s 2/2`、`5p 6/6`；
  滚轮向下可看到 `4d ... 1s` 一直到最底部的 `1s 2/2`，没有任何行被窗口裁掉；
  所有行的计数列（`x/14`、`x/10`、`x/6`、`x/2`）在同一竖线上。
- **切换元素**：在 U 的图里滚到最底看 1s，点周期表 Fe：滚动位置自动回到 Fe 的 HOMO 附近（顶部可见
  `4d target`、`5s target`、`4p target`、`3d ↑↓ ↑ ↑ ↑ ↑ 6/10`、`4s ↑↓ 2/2` …）；
  点回 U 又回到顶部；点 H 时行只有 4 行，没有滚动条。
- **800×600 滚动不截断**：U 的 7p 行（最高能级）在顶部一开始就能看到，1s（最低）滚到底可见；
  滚动条可拖动 / 鼠标滚轮可滚；窗口高度不会随切换元素把底部图例挤掉。
- **f 与 d 的交错**：U 的 `5f` 在 `6d` 下方；`4f` 在 `5d` 下方；La 的 `4f` 空目标行（7 个空框）
  在 `5d` 上方附近按 rank 排序（4f rank 12 < 5d rank 13 → 4f 在 5d **下方**；
  若出现 `(excitation target)` 的 4f 行则在 5d 下方）。
- **滚动后交互**：在 U 滚到中部时，把鼠标移到某一行：整行高亮与鼠标位置对应（不会错位一行）；
  悬停 `5f` 行 tooltip 显示 `5f   3 / 14 electrons` / `7 orbital(s)`；
  滚回顶部点 `7p` 的任意空框：吸收 / 回落动画、纵向虚线 / 实线箭头、光子行照常出现（点击命中仍按可见屏幕坐标计算）。
- **Pd（Z=46）**：能级图从上到下顶部是 `4f target`、`6s target`、`5p target`、`4d ↑↓×5 10/10`、
  `5s [  ] 0/2 (next to fill)`、`4p ...` —— 5s 占位在 4d 下方而不是最顶上。
- **窄屏 / 窗口移动**：窗口可拖动改变位置，子窗口滚动区域跟随；已知限制见 §8。

---

## 7. 改动文件

| 文件 | 改动 |
|---|---|
| `src/ui/energy_diagram.h` | `EnergyDiagramState` 新增 `scrollToHomoFrames`（重建后两帧内滚动定位 HOMO）；头注释补 D40 说明 |
| `src/ui/energy_diagram.cpp` | `kWidestL = 3`（f 7 框）；`refresh` 置 `scrollToHomoFrames = 2`、末尾按 `key.rank` `std::stable_sort`；窗口宽度按 `childW / winW` 计算并 `SetNextWindowSize(..., ImGuiCond_Always)` 自动高度；画布包进 `ImGui::BeginChild("##levels", ..., ImGuiChildFlags_Border)`，`viewH = min(canvasH, clamp(DisplaySize.y*0.45, 160, 420))`，两帧 `SetScrollY` 居中 HOMO；`EndChild` 后画光子 / 提示 / 图例；ASCII `padBoxes` 按本图最宽亚层（至少 5） |
| `README.md` | 能级图特性补「全部 118 元素 / rank 排序 / f 7 框 / 可滚动与自动定位 HOMO」、技术要点补 rank 排序与 `BeginChild` 滚动、树注释 |
| `AGENTS.md` | 进度概览、Day 40 进度行、当前推进提示（下一开发日 D41）、目录树 `energy_diagram.h 78 / .cpp 718` |
| `devlog/dailyplan.md` | D40 状态改「完成」 |
| `devlog/milestone.md` | 当前位置 D40 完成、阶段进度、阶段总表 D 行、进度快照加 D40 |
| `devlog/generalplan.md` | 基线标题（第 40 天）、Git 行、能级图基线行（78 / 718 行，D40 排序 / 滚动语义） |

devlog 分支新增：`principles/day40-能级图支持全部元素与能级交错.md`、`releasenotes/day40-能级图支持全部元素与能级交错.md`；更新 `README.md` 索引。

---

## 8. 已知限制

- **行数上限 19**：Aufbau 列表只有 19 个亚层；占位 / 激发目标行也都是从这 19 个里选，
  所以最多 19 行（Og 全满；U 18 个有电子亚层 + 7p 目标），不会无限增长。
- **只在纵向滚动**：f 区 7 框已放进固定宽度（312 px），默认样式下不需要横向滚动；
  若系统 / 未来 HiDPI 缩放放大字体与间距，宽度可能不够（D48 响应式 / HiDPI 统一处理）。
- **自动滚动只保持两帧**：切换元素后若用户在这两帧内立刻手动滚动，会被自动定位覆盖（可忽略）；
  窗口高度每帧自动适配（`ImGuiCond_Always`），用户不能手动拖拽改窗口高度，只能拖动位置。
- **非常矮的窗口**（屏高 < 356 px）：`maxViewH` 触底 160 px，能级区至少仍可滚；
  其它面板重叠属既有布局限制（D45 App Shell / 浮层重排）。
- **`--dump-levels` 的 f 元素输出列宽有变化**：含 f 的图统一按 7 框（28 字符）对齐；
  不含 f 的图逐字节不变（30 条回归基线保持一致）。Pd 等例外元素的占位行位置是**修正**（按 rank 排回原位）。
- 无新增数据层单测；界面滚动 / 悬停 / 点击观感需用户按 §6 自查。

---

## 9. 提交建议（已按此提交）

```bash
# main
git add src/ui/energy_diagram.h src/ui/energy_diagram.cpp \
        README.md AGENTS.md \
        devlog/dailyplan.md devlog/milestone.md devlog/generalplan.md
git commit -m "feat(ui): 能级图支持全部 118 元素（rank 排序、f 区 7 框、滚动并定位 HOMO）"
# devlog 分支（worktree ../molecule-viewer-devlog）
git add principles/day40-能级图支持全部元素与能级交错.md \
        releasenotes/day40-能级图支持全部元素与能级交错.md README.md
git commit -m "docs(day40): 全部元素能级图与滚动定位原理、发布说明与索引"
```

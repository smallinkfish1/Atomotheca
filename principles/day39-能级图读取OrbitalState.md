# 第 39 天实现原理：能级图读取 `OrbitalState`

阶段 D（能级图与轨道面板接入新引擎）第 1 天。

D31 起，化学规则引擎在算完排布后会把每个亚层展开成逐轨道的
`OrbitalState{ml, spinUp, spinDown}`：

```cpp
// src/chemistry/electron_config.cpp
void fillOrbitals(int l, int electrons, std::vector<OrbitalState>* orbitals)
{
    orbitals->clear();
    const int m = 2 * l + 1;
    orbitals->resize(static_cast<std::size_t>(m));
    const int single = std::min(electrons, m);   // 先单占：前 single 个轨道 spinUp
    const int pairs  = electrons - single;       // 剩下的电子：前 pairs 个轨道补 spinDown
    for (int k = 0; k < m; ++k)
    {
        OrbitalState& o = (*orbitals)[static_cast<std::size_t>(k)];
        o.ml       = k - l;                      // ml 从 -l 递增到 +l
        o.spinUp   = (k < single);
        o.spinDown = (k < pairs);
    }
}
```

但能级图（`src/ui/energy_diagram.cpp`）从第 17 天起还保留着自己那一份洪特分配：
`splitElectrons(electrons, orbitals, &paired, &single)` 用两个整数反推每个框画
`↑↓` / `↑` / 空。D33 换数据源、D36 加离子、D37 加缓存时都只是把「喂给它的电子数」
换了来源，**配对算法还是 UI 自己的第二份实现**。D39 要做的就是把它删掉：
每行直接携带引擎的 `SubshellResult`，每个方框的箭头逐轨道读 `OrbitalState`。

---

## 1. 为什么必须删掉 UI 的洪特分配

旧代码在 UI 里做了和引擎同一件事，只是更省内存（两个整数代替 2l+1 个结构）：

```cpp
// D39 之前（已删除）
void splitElectrons(int electrons, int orbitals, int* paired, int* single)
{
    *paired = std::max(0, electrons - orbitals);
    *single = electrons - 2 * (*paired);
}
```

只要两边都严格按「先单占、后配对」推，画出来确实一样（3d6 → 3 对）。
问题在于这是一份**独立实现**：将来如果用上了引擎的新字段（例如自旋状态、ml 顺序），
或者某个电荷分支给出的 `OrbitalState` 与两个整数不再等价，UI 不会跟着改、也不会报错，
只会安静地画出一张和 `--dump-shells` / `--dump-levels` 不一致的图。
「全仓库只有一份洪特实现」才是阶段 D 的完成定义，办法不是让两份永远同步，而是删到只剩一份。

D39 之后的职责边界：

| 层 | 负责 | 不再负责 |
|---|---|---|
| `chemistry/electron_config.cpp` | 填充、电荷修正、逐轨道展开为 `OrbitalState`（唯一一份洪特） | — |
| `ui/energy_diagram.cpp` | 排版：哪一行放什么、方框坐标、箭头怎么画、点击命中、跃迁箭头 | 电子如何配对、一行有几个框（改为读 `orbitals.size()`） |

验收用的 grep：

```bash
grep -rn "splitElectrons" src/ tests/    # 只剩注释里提到历史的说明
grep -n  "paired\|single" src/ui/energy_diagram.cpp
# 只剩：图例文本 "one arrow = unpaired electron" / "[^ ]=single electron"
#       以及注释里「原 paired / single」的历史说明，没有任何实现
```

---

## 2. `LevelRow` 改为持有引擎的 `SubshellResult`

`src/ui/energy_diagram.h` 里旧结构体有 8 个字段，其中 `orbitals / capacity / paired / single`
全是 UI 自己算出来的；新结构体只留引擎结果和两个 UI 标记：

```cpp
struct LevelRow
{
    chemistry::SubshellResult subshell;  // key(n/l/rank) + electrons + orbitals(2l+1 个 OrbitalState)
    bool placeholder   = false;          // 数据里没有，只为显示「下一个填这里」而补的空层
    bool virtualTarget = false;          // D26：HOMO 之上补的空层，点它能激发电子
};
```

### 2.1 为什么存值而不是存指针

D37 给 `ElectronConfigEngine` 加了 119 格中性缓存，`getCachedByZ` 返回的指针在中性路径上
确实稳定，但 `EnergyDiagramState::refresh` 里离子（如 Fe³⁺）的结果是一份**局部临时
`ElectronConfigResult`**，函数返回就失效；另外状态要能在引擎外部长期保存，存指针就得
额外约定生命周期。`LevelRow` 在 `refresh()` 里拷贝一份 `SubshellResult` 只会发生在
「元素或电荷变化」的那一帧（其余帧直接命中缓存返回），代价可以忽略，换来生命周期自包含。

`refresh()` 里三处构造：

```cpp
// 引擎已有的亚层（含阳离子被剥空的 0 电子亚层，例如 Fe2+ 的 4s）
LevelRow r;
r.subshell = item;
rows.push_back(std::move(r));

// 占位行（next to fill）与虚拟目标行（excitation target）：没有引擎结果，
// 由 emptySubshell(key) 造 2l+1 个空轨道（ml = -l..+l，与 fillOrbitals 的顺序一致）
LevelRow r;
r.subshell    = emptySubshell(nl);
r.placeholder = true;
```

`emptySubshell()` 的意义是**统一结构**：有了它，所有行（真实 / 占位 / 虚拟目标）
都有 `orbitals.size() == 2l + 1`，画框循环、鼠标命中、ASCII 打印都只读 `orbitals`，
不再需要另外维护一个 `orbitals` 整数——少一个可能和引擎不同步的字段。

---

## 3. 方框与箭头的画法

画框循环从 `for (k = 0; k < row.orbitals; ++k)` 改成
`for (k = 0; k < row.subshell.orbitals.size(); ++k)`：

- **框数** = `orbitals.size()`：s 1、p 3、d 5、f 7，全部由引擎结果决定；
- **第 k 个框**就是 `orbitals[k]`，`ml = k - l` 与引擎 `fillOrbitals` 的顺序一致（从 `-l` 到 `+l`）；
- 箭头只看两个布尔量：

```cpp
if (orbital.spinUp && orbital.spinDown)      // 一对：↑ 左、↓ 右
else if (orbital.spinUp)                     // 单占：↑
else if (orbital.spinDown)                   // 契约上不会出现（单测已拦），照实画 ↓，不悄悄丢
```

- 右侧计数 `6/10` 的容量来自 `subshell.key.capacity()`（= `2(2l+1)`），电子数来自
  `subshell.electrons`（吸收阶段临时 ±1，见下一节）；
- 悬停提示原来显示「轨道数 + 成对 / 单占数量」，那需要扫描轨道去数，属于 UI 侧电子计数。
  D39 起改成 `"%s   %d / %d electrons\n%d orbital(s)"`，只报电子数、容量与框数；
- 空层判断仍是 `placeholder || virtualTarget`（不是看 `electrons == 0`：Fe²⁺ 的 4s
  是引擎给的 0 电子真实亚层，要正常画成 `[  ] 0/2`，而不是淡色占位）。

---

## 4. 吸收阶段的瞬时画面：只改显示拷贝

D26 的跃迁演示在「吸收」阶段 500 ms 内要让画面看到：HOMO 行少一个电子、目标空行多一个电子
（右侧计数 -1 / +1）。旧代码是把 `rowE - 1` 再交给 `splitElectrons` 重算；如果照搬，
等于把刚删掉的第二份洪特又请回来。

实际画面只需要「把一条自旋箭头挪走 / 挪来」，不需要重新填电子。D39 的做法是**只拷贝需要
变化的那两行的 `orbitals`**，直接改自旋标记：

```cpp
// HOMO 行失一个电子：去掉最后一个成对轨道的 spinDown；没有成对轨道就去掉最后一个 spinUp
void removeDisplayedElectron(std::vector<chemistry::OrbitalState>& orbitals)
{
    for (auto it = orbitals.rbegin(); it != orbitals.rend(); ++it)
        if (it->spinDown) { it->spinDown = false; return; }
    for (auto it = orbitals.rbegin(); it != orbitals.rend(); ++it)
        if (it->spinUp)   { it->spinUp   = false; return; }
}

// 目标行一得电子：点击条件只允许 HOMO 之上的空层（0 电子），第一个轨道标 spinUp 即可
void addDisplayedElectron(std::vector<chemistry::OrbitalState>& orbitals)
{
    if (!orbitals.empty()) orbitals.front().spinUp = true;
}
```

为什么「去最后一个成对轨道」能保证和旧画面逐格一致：引擎的 `fillOrbitals` 把成对轨道放在
最左边（`k < pairs` 才 `spinDown`）。例如 3d7（m=5）：`↑↓ ↑↓ ↑ ↑ ↑`；去掉一个电子时，
旧 `splitElectrons(6, 5)` 得到 1 对 → `↑↓ ↑ ↑ ↑ ↑`；新逻辑去掉**最后**一个 `spinDown`
（第 2 个框），结果同样是 `↑↓ ↑ ↑ ↑ ↑`。如果去掉第一个 `spinDown`，就会变成
`↑ ↑↓ ↑ ↑ ↑`——电子数对但位置和旧版 / 引擎习惯不一致。所以要用反向扫描。

引擎结果本身（缓存里的 `ElectronConfigResult`）永远不动，只在 `std::vector<OrbitalState>
displayOrbitals` 这个显示拷贝上开关布尔量；回落阶段（Emit）显示回到基态分布，与原行为一致。
`excitationTargets()`、跃迁箭头、光子行这些 D26 逻辑都保留，类型本来就已经是 `chemistry::`。

---

## 5. `--dump-levels` ASCII 同步改读引擎

`printEnergyDiagramAscii` 与 GUI 共用 `EnergyDiagramState::refresh`，所以改完 `LevelRow`
之后 ASCII 直接读 `ss.orbitals`：

```cpp
for (const chemistry::OrbitalState& orbital : ss.orbitals)
{
    if (showElectrons && orbital.spinUp && orbital.spinDown) std::printf("[^v]");
    else if (showElectrons && orbital.spinUp)                std::printf("[^ ]");
    else                                                     std::printf("[  ]");
    printed += 4;
}
std::printf("  %d/%d", ss.electrons, ss.key.capacity());
```

行顺序（`subshells` 已按 rank 升序，从高能量往低能量打印）、`(next to fill)` /
`(excitation target)` 后缀、图例文字全部保持原样，所以 `--dump-levels` 的文本逐字不变。

实测（与 D38 输出逐字节对比）：

```text
$ ./build/molecule_viewer --dump-levels Cr
  ...
  3d     [^ ][^ ][^ ][^ ][^ ]  5/10
  4s     [^ ]                  1/2
  ...
# Cr 3d 五个单占 ↑、4s 一个 ↑，与排布式 3d5 4s1 一致

$ ./build/molecule_viewer --dump-levels Fe
  3d     [^v][^ ][^ ][^ ][^ ]  6/10
  4s     [^v]                  2/2
# 3d 一对 + 四个单占，4s 一对

$ ./build/molecule_viewer --dump-levels U
  6d     [^ ][  ][  ][  ][  ]  1/10
  5f     [^ ][^ ][^ ][  ][  ][  ][  ]  3/14
  7s     [^v]                  2/2
  ...
# f 行按 orbitals.size() = 7 画出 7 个框
```

---

## 6. 测试与验证

D39 是纯 UI 改读引擎（规则、数值、输出均未变），没有新增数据层测试；已有 `tests/` 里
D31 的轨道展开断言就是「唯一一份洪特实现」的守门测试。实际执行：

| 项 | 结果 |
|---|---|
| `cmake --build build -j 4` | 0 warning |
| `ctest --test-dir build --output-on-failure` | 3/3 passed：`element_data` 6457、`crystal_data` 48、`chemistry_data` 28170 |
| 30 条 `--dump*` 与 D38 基线（`build/regress/d38`） | 逐字节一致，非预期差异 0；退出码 255 的 3 条（`--dump Xx`、`--dump-shells Fe 27`、`--dump-crystal nacl 0`）符合预期 |
| `--dump-levels Cr` / `U` | 3d 五单占 / 4s 单占；U 含 7 格 f 行，行序按 rank |
| `--dump-cache-stats` | exit 0（`hits 11682 / misses 118 / pointers stable / all valid`） |
| 非 ASCII 字面量扫描 | `TOTAL 0` |
| glad include | 恰好 3 行（`shader.h`、`renderer.cpp`、`main.cpp`） |
| `main.cpp` 行数 | 246（不变） |
| `grep -rn "splitElectrons" src/ tests/` | 仅注释 2 行（历史说明），无调用 |
| `grep -n "paired\|single" src/ui/energy_diagram.cpp` | 仅图例字符串与注释，无变量 / 字段 |

---

## 7. GUI 预期结果（本环境无显示服务器，未截屏）

在带显示器的机器上启动 `./build/molecule_viewer`，按 `L` 打开 `Energy Levels` 窗口：

- **Fe（周期表点 Fe）**：标题 `Fe   Iron` + `Z=26   neutral atom`；
  3d 行 5 个框画 `↑↓ ↑ ↑ ↑ ↑`、右侧 `6/10`；4s 行 `↑↓`、`2/2` 且位于 3d **下方**；
  3p 行 3 个框都是 `↑↓`、`6/6`；其余满层全部成对；上方可见 4d / 5s / 4p 三个淡色
  `excitation target` 空行（4d 5 个框、5s 1 个、4p 3 个）。
- **Cr**：3d 行 5 个框各一个 `↑`（无橙色 ↓）、`5/10`；4s 行一个 `↑`、`1/2`；
  与 `--dump-levels Cr` 的 `[^ ][^ ][^ ][^ ][^ ]` / `[^ ]` 一致。
- **O**：2p 行 3 个框 `↑↓ ↑ ↑`、`4/6`；2s / 1s 各 `↑↓`。
- **He**：1s 一个框 `↑↓`、`2/2`；上方 2s / 2p / 3s 三个 `excitation target` 空行。
- **切换元素**：点周期表另一个元素，能级图立即换成新元素的箭头，不残留上一元素的框数
  （例如从 U 的 7 格 f 行切回 H，1s 仍只画 1 个框）。
- **悬停**：悬停 Fe 的 3d 行，tooltip 显示 `3d   6 / 10 electrons` 与下一行 `5 orbital(s)`
  （不再显示成对 / 单占数量）；悬停占位行提示 `this is the next subshell to fill`。
- **点击激发**：点 Fe 的 4p（或 4d）空框，吸收阶段 500 ms：3d 行（HOMO）少一个 ↓ 箭头
  （3 个成对 → 2 个成对 + 1 个单占，计数变 `5/10`），目标行第一个框出现 `↑`（计数变 `1/3` 或 `1/5`），
  右侧虚线向上箭头 + 光子色块 / 波长；500 ms 后回落：向下实线箭头，3d 恢复 `↑↓ ↑ ↑ ↑ ↑ 6/10`，
  目标行清空。切换元素或电荷后激发状态自动消失，不崩。
- **电荷切换**：选 Fe 点 `Fe2+`：3d 仍是 `↑↓ ↑ ↑ ↑ ↑ 6/10`，4s 行变 `[  ] 0/2`（空框，
  非淡色占位，因为它是引擎返回的 0 电子真实亚层）；`invalid` 电荷（Fe 连按 9 次 `+`）
  时能级图不绘制，周期表红字提示。
- **U（Z=92）**：能级图有 5f（7 个框，3 个单占 `↑`）、6d（1 个 `↑`）、7s、6p、5d、4f…
  共 19 行；当前窗口宽度仍按 5 个框预留，7 格 f 行会伸进右侧计数列 / 窗口边界，
  属于 D39 已知限制，D40 会按 f 区加宽并加滚动。

---

## 8. 改动文件

| 文件 | 改动 |
|---|---|
| `src/ui/energy_diagram.h` | `LevelRow` 改为持 `chemistry::SubshellResult` + `placeholder` / `virtualTarget`，删除 `sub/electrons/orbitals/capacity/paired/single`；更新文件头与注释 |
| `src/ui/energy_diagram.cpp` | 删除 `orbitalCount` / `splitElectrons`；新增 `emptySubshell`（占位行 2l+1 空轨道）、`removeDisplayedElectron` / `addDisplayedElectron`（吸收阶段显示拷贝）；`refresh` 直接拷贝引擎 `SubshellResult`；绘制 / 悬停命中 / tooltip / ASCII 全部改读 `subshell.key` / `subshell.electrons` / `subshell.orbitals` |
| `README.md` | 悬停提示说明、技术要点（删除「paired/single 两个整数」改为读引擎 `OrbitalState`）、目录树注释 |
| `AGENTS.md` | 项目概览进度、Day 39 进度行、当前推进提示、目录树行数（`energy_diagram.h 72 / .cpp 676`） |
| `devlog/dailyplan.md` | D39 状态改「完成」 |
| `devlog/milestone.md` | 当前位置改为阶段 D 进行中（D39 完成）、阶段总表 D 行、tag 表 `v0.5.0` 已打、进度快照加 D39 |
| `devlog/generalplan.md` | 基线日期与 Git 行、能级图基线行（72 / 676 行，D39 语义）、清理清单「第二份洪特实现」通过记录、技术债该行标记已解决（D39） |

devlog 分支新增：`principles/day39-能级图读取OrbitalState.md`、`releasenotes/day39-能级图读取OrbitalState.md`；更新 `README.md` 索引。

---

## 9. 已知限制

- **f 区布局未适配**：D39 已按 `orbitals.size()` 画出 7 个 f 框，但窗口宽度仍按最宽的 d 层
  （5 个框）预留，7 格 f 行会越过计数列 / 窗口右缘；能级图也还不能滚动。D40 负责全部元素
  的布局、f 区加宽、滚动条与默认定位 HOMO。
- **吸收阶段是示意画法**：只把 HOMO 行的一条箭头移到空目标行的第一个框，不代表真实激发态
  的电子组态 / 选择定则（与 D26 跃迁示意定位一致）。
- **tooltip 不再报成对 / 单占数量**：这两项需要 UI 再数一遍轨道，与「UI 不做电子计数」冲突，
  已换成电子数 / 容量 / 轨道数。
- **占位行也造空轨道**：`emptySubshell` 给占位 / 虚拟目标行填满 2l+1 个 `spinUp = spinDown = false`
  的 `OrbitalState`，只为统一结构，不代表引擎对它做过计算。
- **无新增数据层单测**：D39 改的是 UI 数据读取方式，规则正确性仍由 D31 起的 `chemistry_data`
  断言覆盖；界面观感需用户在有显示器的机器上按 §7 自查。
- 本日版本号仍为 `0.5.0`；阶段 D 收口（D42）时统一升 `0.6.0` 并回填 D39–D42 发布说明。

---

## 10. 提交建议（已按此提交）

```bash
# main
git add src/ui/energy_diagram.h src/ui/energy_diagram.cpp \
        README.md AGENTS.md \
        devlog/dailyplan.md devlog/milestone.md devlog/generalplan.md
git commit -m "refactor(ui): 能级图改读引擎 OrbitalState，删除 UI 洪特分配 splitElectrons"
# devlog 分支（worktree ../molecule-viewer-devlog）
git add principles/day39-能级图读取OrbitalState.md \
        releasenotes/day39-能级图读取OrbitalState.md README.md
git commit -m "docs(day39): 能级图读取 OrbitalState 原理、发布说明与索引"
```

# 第 36 天实现原理：离子的电子排布

阶段 C（周期表补全与元素详情 / 离子）第 3 天。D35 的元素详情面板已经能按氧化态切离子，
但当时引擎的 `compute(..., charge)` 仍对非零电荷返回 invalid（D30 留的显式报错），
所有离子调用点（周期表、能级图、2D / 3D 原子模型、CLI）都绕道走 D33 的过渡适配：

```cpp
// D33 临时接口
ElectronConfigResult computeIon(symbolOrZ, charge)   // 先算中性，再 applyIonCharge
ElectronConfigResult computeIonByZ(z, charge)
ElectronConfigResult computeIonConfig(symbolOrZ, charge)   // activeDatabase 便捷入口
ElectronConfigResult applyIonCharge(neutral, charge)
```

这带来三个问题：

1. **接口自相矛盾**：`compute(symbol, charge)` 是公开契约，却对 `charge != 0` 报错，调用者必须记住「离子走另一个函数」；
2. **两套路径**：中性原子走 `computeForMeta`，离子先算一遍中性再复制结果改电子数，两张结果要人工保持字段一致；
3. **契约里的上限没落地**：D23 之后电荷上限散落在 `AtomState::addCharge`（夹到 `[−4, Z]`）和 CLI 的参数校验里，
   引擎本身对 `+26`（比裸核还少电子）仍会返回「0 电子」的结果，没有统一的 invalid 语义。

D36 把电荷修正并入 `ElectronConfigEngine::compute(..., charge)` / `computeByZ(..., charge)`，
删除全部 D33 适配函数与调用点，并把「电荷边界」收进引擎。

---

## 1. 电荷契约（D36 定稿）

| 输入 | 行为 |
|---|---|
| `charge == 0` | 中性原子：Aufbau 填充 + 例外补丁，与 D30–D31 完全一致 |
| `charge > 0` | 阳离子：从最外层逐个失电子，`n` 大者先失，同 `n` 时 `l` 大者先失；外层剥空后可动内层 |
| `charge < 0` | 阴离子：按 Aufbau 顺序往第一个未满亚层续填电子 |
| `charge > 8` 或 `charge < -8` | `valid = false`，`error = "charge <k> is out of supported range [-8, 8]"` |
| 正电荷超过总电子数 | `valid = false`，`error = "cannot remove <charge> electrons from <symbol> (only <Z>)"` |

- 上限 `kMaxAbsCharge = 8` 定义在 `chemistry/electron_config.h`：常见氧化态最高到 +7（Cl / Mn 等）、
  阴离子最低到 −3 / −4，留一格余量；再大既没有教学意义，也会让阴离子一路填到 4f / 5d，
  壳层图和能级图都失去解释力。
- 结果结构语义不变：`meta` 是元素的完整值拷贝（不因电荷改变），`charge` 字段记录本次电荷，
  `totalElectrons = Z − charge`（合法时）；invalid 时 `totalElectrons` 保持 `0`、`error` 非空（全英文 ASCII）。
- 「失电子数 > 总电子」单独检查：例如 H 只有 1 个电子，`charge = 5` 在 ±8 内，但剥到第 2 个时已经没有电子，
  直接返回 `cannot remove 5 electrons from H (only 1)`，不会产生负电子数。

## 2. 一趟算完：`computeForMeta` 的新流程

旧路径把中性结果和离子结果分成两个函数；新实现只有 `computeForMeta(meta, charge)` 一个入口：

```
1. 复制 meta，记录 charge
2. 检查 |charge| <= 8（超限直接 invalid，不进入填充）
3. 按 Aufbau rank 填中性电子（exceptions 补丁同旧逻辑）
4. 校验总电子 == Z，把 electrons > 0 的亚层放进 result.subshells
5. 电荷修正：
   - 阳离子：重复 charge 次，在 subshells 中找 n 最大（同 n 取 l 最大）且 electrons > 0 的亚层减 1；
     找不到时 -> cannot remove ... invalid
   - 阴离子：重复 -charge 次，按 Aufbau 顺序找第一个未满亚层加 1（不存在则新建亚层），最后按 rank 排序
6. 对 subshells 每个亚层重新 fillOrbitals(wavefunction 轨道展开)，累加 shellElectrons 与 totalElectrons
7. 校验 totalElectrons == Z - charge（防御性校验，正常不会失败）
8. buildConfigText 生成排布式；全空时写 "(empty)"；configAscii 同值；valid = true
```

几个关键细节：

- **阳离子保留被剥空的亚层**（`electrons = 0`）：Fe²⁺ 剥掉 4s² 后，`subshells` 里仍有 `4s / 0` 这一行，
  否则 `--dump-levels` 和 UI 能级图就看不出「4s 先失去、现在是空的」。排序不变（仍是 rank 序），
  所以 Fe²⁺ 的能级图顺序仍是 `…3p、4s(0/2)、3d(6/10)`，4s 依然画在 3d 下方。
- **阴离子续填后按 `rank` 重新排序**：新加的亚层（例如 O²⁻ 不新增、Cu⁻ 可能进 4s；更重的阴离子可能进 4p）
  要插回 Madelung 顺序，保持「subshells 按 rank 升序」的旧契约。
- **轨道展开在电荷修正之后统一做一次**：亚层电子数改完后，`OrbitalState`（泡利 + 洪特）必须重算，
  例如 Fe²⁺ 的 3d⁶ 是 5 个自旋向上 + 1 个自旋向下（`up=5, down=1`），不能沿用中性 Fe 的 3d⁶ 以外的东西；
  统一在最后重算比在剥电子循环里改轨道更简单、更不容易漏。
- **排布式复用 `buildConfigText`**：它本来就会跳过 `electrons == 0` 的亚层并按 `n / l` 书写顺序排序，
  所以 Fe²⁺ 的 `configText` 自动是 `…3d6`，不会出现 `4s0`；H⁺ 全空得到 `(empty)`。

### 2.1 时序与旧适配逐字一致

迁移的验收要求是「30 条既有 `--dump*` 输出逐字不变」。旧 `applyIonCharge` 做的事和新第 5–8 步完全同构：
先删/加电子、再重算轨道与壳层、再重算字符串。实现后逐条对比 D35 基线，30 条全部逐字节一致
（包括 Fe²⁺ / Fe³⁺ / O²⁻ / H⁺ 的 `--dump-shells`、`--dump-levels`、`--dump-atom3d`、`--dump-transition`）。

## 3. 删除的适配接口与调用点迁移

`chemistry/electron_config.h` 删除了：

- `ElectronConfigEngine::computeIon` / `computeIonByZ`
- 自由函数 `applyIonCharge` / `computeIonConfig`

只保留 `compute(symbolOrZ, charge)`、`computeByZ(z, charge)`、`computeElectronConfig(symbolOrZ, charge)`、
以及工具函数 `ionLabel` / `highestShell` / `formatShells` / `formatFillOrder`。

所有调用点改为「传电荷给引擎」：

| 文件 | 旧调用 | 新调用 |
|---|---|---|
| `src/app/atom_state.h` | `computeIonConfig(e.symbol, charge)` | `computeElectronConfig(e.symbol, charge)` |
| `src/scene/atom_scene.cpp` | `computeIonConfig(el.symbol, charge)` | `computeElectronConfig(el.symbol, charge)` |
| `src/ui/energy_diagram.cpp` | `computeIonConfig(element.symbol, charge)` | `computeElectronConfig(element.symbol, charge)` |
| `src/ui/atom_view_2d.cpp` | `computeIonByZ(el->Z, atom.charge)` | `computeByZ(el->Z, atom.charge)` |
| `src/ui/control_panel.cpp` | `computeIonByZ(el->Z, g_atom.charge)` | `computeByZ(el->Z, g_atom.charge)` |
| `src/ui/periodic_table.cpp` | `computeIonByZ(sel->Z, atom.charge)` | `computeByZ(sel->Z, atom.charge)` |
| `src/app/cli.cpp` | `computeIonByZ(...)`（3 处） | `computeByZ(..., charge)` |
| `tests/test_element.cpp` | `computeIonByZ(...)`（6 处） | `computeByZ(...)` |

`AtomState` 仍只存 `z / charge / view` 与三个模型开关（D23 规则不变），不缓存引擎结果。

## 4. 非法电荷的界面与命令行行为

引擎现在会对 `|charge| > 8` 或正电荷超过电子总数返回 invalid。界面要「提示或夹紧，不改非法状态」：

- **`AtomState::addCharge` 保持原夹紧范围 `[−4, Z]`**：没有把上限收紧到 8。
  原因是验收要求「Fe 连按 9 次 `+`（charge 超过 8）得到 invalid 提示，不崩」——
  如果夹在 8，第 9 次按键会把电荷按回 8，永远不会出现 invalid 提示。
  现在连按 9 次后 `atom.charge = 9`，引擎返回 invalid，界面明确显示错误而不是假装正常。
- **周期表详情区**：invalid 时红字 `invalid: charge 9 is out of supported range [-8, 8]`，
  下面一行用 `atom.electronCount()`（= `z − charge`，Fe 时为 17）与 `charge +9` 显示当前选择；
  不画排布式 / 壳层 / 氧化态高亮（`currentOx` 反查不到 9）。不再用 `ion.totalElectrons`（invalid 时为 0，
  会把 17 显示成 0）。
- **能级图**：`EnergyDiagramState::refresh` 在计算后立即 `rows.clear()`；若 `!ion.valid` 直接返回，
  窗口不画行（`rowCount == 0` 提前返回），不会留下上一次电荷的旧能级图，也不会把「一个 1s 占位行」误当结果。
- **2D / 3D 原子模型**：读到 invalid 结果的零壳层（`shellElectrons` 全 0、`totalElectrons = 0`），
  只画核 / 空壳，不越界、不崩；这些视图不是错误提示的主入口，错误由周期表详情负责。
- **命令行**：
  - 保留原有参数范围预检 `charge > Z || charge < app::MIN_CHARGE`（`[-4, Z]`），所以 `--dump-shells Fe 27`
    的输出与退出码和 D35 完全一致（`[error] charge 27 for Fe is out of range [-4, 26]`）；
  - 通过预检但被引擎拒绝的电荷（如 `Fe 9`）由 `--dump-shells` / `--dump-atom3d` / `--dump-transition`
    检查 `ion.valid`，向 stderr 输出 `[error] charge 9 is out of supported range [-8, 8]` 并以 `-1` 退出；
  - `--dump-levels` 只遍历 `common_ions`（数据内最大 +7 / −3，均合法），`--dump` 的常见离子报告同理。

## 5. 测试

### 5.1 `tests/test_element.cpp`

- 离子断言全部改 `computeByZ(z, charge)`，并补充：
  - Fe²⁺：`charge=2`、`meta.Z=26`、24 电子、`...3d6`；
  - Fe³⁺：23 电子、`...3d5`；
  - Cu²⁺：27 电子、`...3d9`；Cr³⁺：21 电子、`...3d3`；
  - O²⁻：`charge=-2`、10 电子、`1s2 2s2 2p6`；
  - 边界：`Fe26+` / `Fe27+` / `Fe9+` / `Fe9-` 均 invalid（`totalElectrons == 0`、error 非空、`charge` / `meta` 保留）；
  - `Fe8+` 合法（18 电子、`1s2 2s2 2p6 3s2 3p6`）；
  - `AtomState::addCharge`：夹到 8 时引擎合法；夹到 26 时引擎 invalid，注释说明 UI 红字提示。
- 断言数 6427 → **6457**（+30）。

### 5.2 `tests/test_chemistry.cpp` 第 8 节（新增）

- Fe²⁺：`charge/meta/total/configText/shells`，4s 行保留且 `electrons=0`、orbitals 仍 1 个；
  3d⁶ 的轨道展开 `up=5, down=1`（泡利 + 洪特在电荷修正后重算）。
- Fe³⁺：壳层 `{2,8,13,0,...}`、3d⁵。
- Cu²⁺ / Cr³⁺ / O²⁻（字符与壳层）。
- 阴离子续填：F⁻ → `1s2 2s2 2p6`、Na⁻ → `...3s2`。
- `charge = 0` 与中性结果一致；`compute("Fe", 2)` 与 `computeByZ(26, 2)` 一致；`compute("26", 2)` 也走同一路径。
- 边界：Fe8+ 合法且 3d 行 `electrons=0`；Fe9+ / Fe9- invalid；H⁵⁺ invalid（`cannot remove`）；
  H⁺ 合法且 `configText == "(empty)"`；未知元素带合法电荷仍 invalid。
- 断言数 28066 → **28131**（+65）。

### 5.3 构建、回归与扫描

- `cmake --build build -j 4`：0 warning；
- `ctest --test-dir build --output-on-failure`：3/3 通过（`element_data` 6457、`crystal_data` 48、`chemistry_data` 28131）；
- 30 条既有 `--dump*` 命令与 D35 基线逐字节对比：**全部一致**；
- `--dump-shells Fe 2`（24e `...3d6`）、`--dump-shells Fe 3`（23e `...3d5`）、`--dump-levels Fe 3`
  （Fe³⁺ 段 3d 5/10、4s `[  ] 0/2`）、`--dump-shells O -2`（10e `1s2 2s2 2p6`）核对通过；
- `--dump-shells Fe 9` 输出 `[error] charge 9 is out of supported range [-8, 8]`、退出码非 0；
- 字符串字面量非 ASCII 扫描 0；glad include 仍恰好 3 处（`shader.h` / `renderer.cpp` / `main.cpp`）；
  `chemistry/` 仍只依赖标准库与自身；周期表 / 引擎无 `nlohmann` / `json::`；`main.cpp` 仍 246 行；
- 全仓库 `grep computeIonConfig|computeIon|applyIonCharge`（`src/`、`tests/`）为空。

### 5.4 GUI 预期结果（本环境无显示服务器，未截屏）

- 周期表选 Fe，连按 9 次 `+`：详情区显示红字
  `invalid: charge 9 is out of supported range [-8, 8]`，下一行 `electrons 17    charge +9`；
  `Atom` / `Fe2+` / `Fe3+` 按钮全部不亮；按 `-` 回到 +8 时恢复排布式（18 电子，`1s2 2s2 2p6 3s2 3p6`，
  3d / 4s 均 0 电子但排布式不写它们），回到 +3 显示 Fe³⁺ `…3d5`、`shells 2 8 13`、离子半径 64.5 pm。
- 电荷为 +9 时能级图窗口若有行会全部消失（不再显示上次电荷的旧图）；2D 玻尔视图只剩核、无电子点；
  3D 原子模型只剩核 / 空壳；恢复合法电荷后三者立即恢复，全程不崩。
- 选 O 点 `O2-`：`electrons 10    charge -2`、`1s2 2s2 2p6`、`shells 2 8`、`ionic radius  140 pm   (Shannon 1976, CN=6)`；
  能级图 2p 填满 6 个电子（3 对）、无 `excitation target` 之上额外空行异常。

## 6. 改动文件

| 文件 | 改动 |
|---|---|
| `src/chemistry/electron_config.h` | 新增 `kMaxAbsCharge = 8`；更新 `compute / computeByZ` 电荷契约注释；删除 D33 适配声明（`computeIon*` / `applyIonCharge` / `computeIonConfig`） |
| `src/chemistry/electron_config.cpp` | `computeForMeta` 内合并电荷修正（失外层→内层、阴离子续填、`|charge| > 8` / 超电子数 invalid、重算轨道 / 壳层 / 排布式）；删除 `computeIon*`、`applyIonCharge`、`computeIonConfig` |
| `src/app/atom_state.h` | `subshellsOf` 改调 `computeElectronConfig(e.symbol, charge)` |
| `src/scene/atom_scene.cpp`、`src/scene/atom_scene.h` | 改调 `computeElectronConfig`，注释同步 |
| `src/ui/atom_view_2d.cpp`、`src/ui/control_panel.cpp`、`src/ui/periodic_table.cpp` | `computeIonByZ` → `computeByZ(z, charge)`；周期表 invalid 行电子数改用 `atom.electronCount()` |
| `src/ui/energy_diagram.cpp` | 改调 `computeElectronConfig`；`!ion.valid` 时清空行并返回 |
| `src/app/cli.cpp` | 3 处改 `computeByZ`；`--dump-shells` / `--dump-atom3d` / `--dump-transition` 对 invalid 结果报 `[error] <engine error>` 并以 `-1` 退出 |
| `tests/test_element.cpp`、`tests/test_chemistry.cpp` | 迁移调用并新增 D36 离子 / 边界 / invalid 断言（+95 条） |
| `README.md`、`AGENTS.md`、`devlog/{dailyplan,milestone,generalplan}.md` | 同步电荷上限、`compute(..., charge)` 契约与进度 |

## 7. 已知限制

- 键盘 `+` 仍可把电荷加到 `Z`（如 Fe 到 +26），超过 +8 后引擎一律 invalid、界面红字提示；
  这是有意保留的「提示而非强行夹紧」，若要改成停在 +8 只需收窄 `addCharge` 上限（并同步改测试与 UI 预期）。
- 2D / 3D 原子模型在 invalid 电荷下只显示零电子状态，不单独弹错误文字（错误提示统一在周期表详情 / CLI）。
- 正电荷 `charge ≤ 8` 时仍可能因元素电子数不足（如 H⁵⁺）invalid；数据里的 `common_ions` 都在合法范围内。
- 本环境无显示服务器，未截 GUI 截图；界面预期见 §5.4。

## 8. 提交建议（已按此提交）

```bash
# main
git add src/chemistry/electron_config.h src/chemistry/electron_config.cpp \
        src/app/atom_state.h src/app/cli.cpp src/scene/atom_scene.cpp src/scene/atom_scene.h \
        src/ui/atom_view_2d.cpp src/ui/control_panel.cpp src/ui/periodic_table.cpp \
        src/ui/energy_diagram.cpp tests/test_element.cpp tests/test_chemistry.cpp \
        README.md AGENTS.md devlog/dailyplan.md devlog/milestone.md devlog/generalplan.md
git commit -m "feat(chemistry): 离子电子排布并入 ElectronConfigEngine::compute(..., charge)"
# devlog 分支
git add principles/day36-离子的电子排布.md releasenotes/day36-离子的电子排布.md README.md
git commit -m "docs(day36): 离子的电子排布原理、发布说明与索引"
```

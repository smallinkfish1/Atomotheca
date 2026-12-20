# 第 35 天实现原理：元素详情面板

阶段 C（周期表补全与元素详情 / 离子）第 2 天。D34 把 118 个元素摆进了正确格子，但点中任一格后，
下方详情区还停在 D16 的简版：只有英文名、原子量、中子数、周期 / 族 / 区块 / 分类、排布式与壳层，
schema v2（D28/D32）里已经备好的**电负性、共价半径、范德华半径、常见氧化态**都没有显示；
离子按钮也从 `common_ions` 生成（只有 31 个元素登记），和 D5 约定的 `common_oxidation_states` 不一致。

今天把详情区补成「选中元素 = 一张完整的静态属性卡 + 一个按氧化态切换的离子排布区」，
数据全部直接读 `ElementMeta` 与 `ElectronConfigResult`，面板不拼化学字符串、不另存索引。

---

## 1. 为什么详情区应该直接读 `ElementMeta`

D33 的 `--dump <符号>` 已经能打印一张完整元素报告：

```
Oxygen (O)
  atomic number : 8
  neutron count : 8   (most common isotope, mass number A = 16)
  atomic mass   : 15.999
  period / group: 2 / 16
  category      : nonmetal
  block         : p
  electronegativity : 3.44
  covalent radius   : 0.66 A
  vdw radius        : 1.52 A
  oxidation states  : -2,-1
  electrons     : 8
  config        : 1s2 2s2 2p4
  shells        : 2 6
  common ions   :
    O2-  140 pm   electrons=10  1s2 2s2 2p6  shells=2 8
```

CLI 报告和周期表详情回答的是同一个问题：「这个元素静态上是什么、现在这个电荷下电子怎么排」。
所以 D35 不新增数据结构、不往 `AppState` 里存货，只是把已有字段**全部显示出来**：

- 静态字段（英文名、Z、原子量、中子数、周期 / 族 / 区块 / 分类、电负性、共价半径、范德华半径、氧化态）
  直接读 `chemistry::ElementMeta`；
- 动态字段（当前电荷对应的电子数、排布式、壳层、离子半径）直接读 `ElectronConfigResult` 与
  `AtomState::registeredIon()`；
- 选中哪个元素仍只由 `atom.z` 决定，电荷仍只存在 `atom.charge`（D23 单一来源规则不变）。

`name_cn` 仍然只留数据层：ImGui 默认字体没有中文字形，面板标签保持全英文 ASCII。

## 2. 可空字段：`std::optional` → `-`

v2 schema 里电负性、共价半径、范德华半径都是可空数值（JSON 写 `null` → `std::optional` 为空），
常见氧化态是可为空的 `std::vector<int>`。它们不能用 `0` 表示缺失：电负性 0 和「没有电负性」是两回事。

三个小 lambda 统一处理：

```cpp
const auto optText = [](const std::optional<float>& value) -> std::string {
    if (!value.has_value() || !std::isfinite(*value)) return "-";
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%g", static_cast<double>(*value));
    return buf;
};
const auto radiusText = [&](const std::optional<float>& value) -> std::string {
    return value.has_value() ? optText(value) + " A" : std::string("-");
};
const auto oxText = [](const std::vector<int>& states) -> std::string {
    if (states.empty()) return "-";
    // 用 ", " 连接，如 "-2, -1"
};
```

- **为什么显示 `-` 而不是 `—`**：ImGui 默认字体只有 ASCII 字形，长破折号会渲染成方块；
  文档里写「`—`」时，界面实际显示的是 ASCII 的 `-`。
- `std::isfinite` 兜底 `nan` / `inf`：加载器已经拒绝这类值，但面板不再赌数据层永远不出错。
- `%g` 去掉多余的小数 0：O 的电负性显示 `3.44`、半径显示 `0.66 A`，而不是 `3.440000` / `0.660000 A`。
- 半径的 `A` 代表 Å（ASCII）；与 CLI 报告同一写法。

当前数据里：18 个元素没有电负性（He / Ne / Ar 与 Rf–Og 等，其中惰性气体是化学事实，超重元素是数据缺失）；
11 个元素没有常见氧化态（He / Ne / Ar / Mt / Ds / Rg / Nh / Mc / Lv / Ts / Og）。

## 3. 氧化态按钮：数据源换成 `common_oxidation_states`

D16 的离子按钮来自 `common_ions`（只有登记了 Shannon 半径的 31 个元素），
但 schema v2 的权威列表是 `common_oxidation_states`（升序去重）：He 等 11 个为空，其余 107 个都有。
D35 按 `common_oxidation_states` 生成按钮：

```cpp
ImGui::TextDisabled("Common oxidation states (ionic schematic)");
if (ImGui::RadioButton("Atom", currentOx == 0))
    atom.charge = 0;
for (std::size_t k = 0; k < oxStates.size(); ++k) {
    ImGui::SameLine();
    const std::string label = chemistry::ionLabel(sel->symbol, oxStates[k]);
    if (ImGui::RadioButton(label.c_str(), currentOx == static_cast<int>(k) + 1))
        atom.charge = oxStates[k];
}
```

- **按钮标签**：`chemistry::ionLabel("Fe", +2)` → `Fe2+`（`|charge| == 1` 时不写数字，如 `H+`；`O2-` 写 `2`）；
  与 D33 已有的标签函数共用，不自己拼字符串。
- **选中态不另存索引**：`currentOx` 每帧由 `atom.charge` 反查（`0` 对应 Atom，`k + 1` 对应 `oxStates[k]`）。
  这样 `+` / `-` 键把电荷改成列表外的值时（例如 Fe 调到 `+1`），所有按钮都不亮 —— 此刻看的确实不是
  列表里的某个氧化态，比强行高亮最近的 `Fe2+` 诚实。如果另存 `ionIndex`，键盘改电荷后还得同步这个索引，
  多一个可能对不上的状态。
- **没有常见氧化态的元素**：只显示 `Atom` 按钮和灰字 `(none listed)`，不会出现空行或 `null`。
- **有按钮 ≠ 有半径**：`common_oxidation_states` 与 `common_ions` 并不完全重合。
  如 Cr 的氧化态是 `2, 3, 6`，`common_ions` 只登记了 Cr3+（61.5 pm）与 Cr6+（半径 0 = 无可靠值）；
  点 `Cr6+` 按钮后电荷、排布式照常更新，但不会显示 `ionic radius`，因为 `registeredIon()` 拿到的半径是 0。
  面板只在 `registeredIon(*sel)` 非空且 `radiusPm > 0` 时打印：

  ```
  ionic radius  64.5 pm   (Shannon 1976, CN=6)
  ```

  0 不打印而不是打 `0 pm`：那会让读者以为这个离子小到没有体积。
- 按钮标题明确写 `(ionic schematic)`：氧化态只是示意切换，不代表真实配位 / 晶体环境下的稳定形态。

## 4. 排布式、壳层与 invalid 分支

详情区下半部分调用引擎取当前 `(Z, charge)` 的结果：

```cpp
const chemistry::ElectronConfigEngine engine(db);
// D33 过渡适配：电荷修正仍在 applyIonCharge（D36 并入 computeByZ 后删除）
const chemistry::ElectronConfigResult ion = engine.computeIonByZ(sel->Z, atom.charge);
```

> 实现时踩过一个坑：这里一开始写成 `engine.computeByZ(sel->Z, atom.charge)`，而 D35 时 `compute(..., charge)`
> 对非零电荷仍返回 invalid（D30 留下的显式报错，D36 才实现）。结果点离子按钮会整行变红。
> 在 D36 合并之前，所有需要离子的调用点都走 D33 的 `computeIonByZ` 适配；D36 会把电荷并入引擎并删掉适配。

显示规则：

- **valid = false**：红字 `invalid: <engine error>`，下面一行 `electrons N    charge +k`（由结果里的字段直接打印，
  不再调引擎），不会崩；这既防御异常数据，也对应 D36 的「非法电荷返回 invalid」契约。
- **中性原子**（`charge == 0`）：`electrons 8`，单行排布式 `1s2 2s2 2p4`，`shells 2 6`。
- **离子**（`charge != 0`）：`electrons 23    charge +3`，排布式照常打印，`shells 2 8 14`。
  中性的 `electrons` 行不显示 `charge +0`，免得读者以为 `+0` 是个特殊状态。
- **排布式直接用 `configText`**：引擎 D31 已经按 `n`、`l` 书写顺序生成 ASCII 串，面板只负责显示。
- **`fill order` 只在原子状态显示**：中性时若 `formatFillOrder(ion.subshells)` 与 `configText` 不同，
  多打一行灰字 `fill order  4s2 3d6`（Fe 的填充顺序和书写顺序不同）；离子状态不显示，避免把
  「先失最外层」的离子排布和中性填充顺序混在一起误读。
- **`shells` 用同一个聚合函数**：`chemistry::formatShells(ion.shellElectrons)`，与 2D 玻尔视图、3D 壳层、
  `--dump-shells` 完全同源，保证四处数字一致。

底部保留 D16 以来的键位提示 `V / A / N / E / +/-`，改成两行紧凑排布：

```
V  2D / 3D view        A  3D atom model
+/-  change charge     N / E  nucleus / shells
```

## 5. 代码位置与改动

只改了 `src/ui/periodic_table.cpp` 一个源文件：详情区从 `// ---------- 选中元素详情` 到 `ImGui::End()`
整段重写，文件头新增 `<cmath>`、`<optional>`、`<vector>` 三个标准头。没有新增数据结构，
没有往 `AppState` / `PeriodicTableState` 加字段，没有碰 GL / ImGui 之外的分层，也没有引入 `nlohmann`。
`tests/` 未新增断言（UI 绘制无法在无显示环境跑；数据与引擎已由已有 3 组 CTest 覆盖）。

## 6. 验证

### 6.1 构建与回归

- `cmake --build build -j 4`：0 warning；
- `ctest --test-dir build --output-on-failure`：3/3 通过（`element_data` 6427、`crystal_data` 48、`chemistry_data` 28066 checks）；
- 30 条既有 `--dump*` 命令与 D34 基线逐字节对比：**全部一致**（本日只改 UI 绘制，不影响 CLI）；
- 字符串字面量非 ASCII 扫描 0；glad include 仍恰好 3 处；周期表源码无 `nlohmann` / `json::`；
- 详情区用的数据与 CLI 同源，可用 `--dump` 对照：
  - `--dump O`：`electronegativity 3.44`、`covalent radius 0.66 A`、`vdw 1.52 A`、`oxidation states -2,-1`、`config 1s2 2s2 2p4`、`shells 2 6`；
  - `--dump He`：`electronegativity -`、`oxidation states -`；
  - `--dump Fe`：`oxidation states 2,3`，Fe2+ 78 pm / Fe3+ 64.5 pm；
  - `--dump Cr`：`oxidation states 2,3,6`，Cr3+ 61.5 pm、Cr6+ 半径 0。

### 6.2 GUI 预期结果（本环境无显示服务器，未截屏）

当前执行环境没有 DISPLAY / Wayland / Xvfb，无法启动窗口截图；以下为按代码推导的预期结果，供自查：

- 按 `P` 打开周期表，点 O（第 2 周期第 16 列）：详情区依次显示
  `O   Oxygen`；`Z 8    mass 15.999    neutrons 8`；`period 2    group 16    block p    nonmetal`；
  `electronegativity  3.44   (Pauling)`；`covalent radius    0.66 A`；`vdw radius         1.52 A`；
  `oxidation states   -2, -1`；按钮行 `Common oxidation states (ionic schematic)` 下为 `Atom`（选中）、`O-`、`O2-`；
  再下 `electrons 8`、`1s2 2s2 2p4`、`shells 2 6`。
- 点 He：电负性行显示 `electronegativity  -   (Pauling)`，氧化态行显示 `oxidation states   -`，
  按钮只有 `Atom`（选中）与灰字 `(none listed)`。
- 点 Fe：按钮为 `Atom`、`Fe2+`、`Fe3+`；点 `Fe3+` 后该按钮高亮，`Atom` 熄灭，显示
  `electrons 23    charge +3`、`1s2 2s2 2p6 3s2 3p6 3d5`、`ionic radius  64.5 pm   (Shannon 1976, CN=6)`、
  `shells 2 8 13`；排布式下方不再出现 `fill order`。点回 `Atom` 恢复 `electrons 26`、`1s2 2s2 2p6 3s2 3p6 3d6 4s2`（书写序）、
  `fill order  1s2 2s2 2p6 3s2 3p6 4s2 3d6` 与 `shells 2 8 14 2`。
- 点 Cr 再点 `Cr6+`：显示 `electrons 18    charge +6` 与排布式，但**没有** `ionic radius` 行（未登记可靠半径）。
- 点 Cl：按钮为 `Atom`、`Cl-`、`Cl+`、`Cl3+`、`Cl5+`、`Cl7+`（来自 `common_oxidation_states -1,1,3,5,7`）。
- 键盘 `+` / `-`：电荷同步变化，排布式、电子数、壳层与 2D / 3D 视图、能级图同步；电荷不在氧化态列表里时按钮全不亮；
  电荷非法时详情区红字 `invalid: …` 且不崩。

## 7. 已知限制

- 中文名（`name_cn`）不显示：ImGui 默认字体无中文字形。
- 氧化态按钮是示意图（`ionic schematic`），不区分高 / 低自旋、配位数或溶液环境；离子半径固定为 Shannon CN=6。
- 只有 `common_ions` 里登记且 `radius_pm > 0` 的离子显示半径；像 Cr6+ 只能切电荷，看不到半径。
- `common_oxidation_states` 为空的元素没有离子按钮，只能用键盘 `+` / `-` 改电荷。
- 窗口较窄时详情区文字可能换行（已用 `TextWrapped` 排布式），长氧化态列表（Cl 六个按钮）可能挤到下一行。
- 本环境无 GUI 截图，界面视觉以 §6.2 预期结果与数据对照为准。

## 8. 提交建议（已按此提交）

```bash
# main
git add src/ui/periodic_table.cpp README.md AGENTS.md \
        devlog/dailyplan.md devlog/milestone.md devlog/generalplan.md
git commit -m "feat(ui): 元素详情面板（完整静态属性、氧化态按钮与 invalid 提示）"
# devlog 分支
git add principles/day35-元素详情面板.md releasenotes/day35-元素详情面板.md README.md
git commit -m "docs(day35): 元素详情面板原理、发布说明与索引"
```

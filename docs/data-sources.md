# 元素数据来源与取舍（schema v2）

`assets/data/elements.json`（schema v2）由 `.dev/build_elements.py` 生成，**不要手改 JSON**；
改数据请改脚本里的数据块后重新运行 `python3 .dev/build_elements.py`。
D33 起 v2 数据已覆盖 `assets/data/elements.json`、旧 v1 与临时 `elements.v2.json` 均已删除；
1–36 的历史字段（重量/中子数/CPK/常见离子）已内联在脚本的 `LEGACY_1_36` 中，脚本可独立重跑。

**JSON 解析许可清单（D33 现状）**：`chemistry/element_database.cpp`（elements.json）、
`chemistry/transition.cpp`（transitions.json，D33 随 D26 搬入）、`data/crystal_loader.cpp`
（晶体文件）。除这三处外，`src/` 不允许 include `nlohmann/json.hpp`。

## 1. 字段与来源

| 字段 | 取值方式 | 来源 |
|---|---|---|
| `Z` / `symbol` / `name_en` / `name_cn` | 固定顺序表（Z=1..118） | IUPAC 元素名称；1–36 的拼写沿用旧 `elements.json`（如 Aluminium、Caesium） |
| `period` / `group` / `block` | **由 Z 推导**，不手写位置；f 区两行（57–71、89–103）`group=3` 仅作占位 | 周期表结构；分类由 `ElementDatabase::categoryOf()` 再推导 |
| `atomic_mass` | 1–36 从旧 `elements.json` 导入；37–118 用 IUPAC 2021 标准原子量（无标准原子量的用最长寿同位素质量数） | IUPAC/CIAAW 2021；旧仓库数据 |
| `neutron_count` | 1–36 从旧 `elements.json` 导入；37–118 取**最常见/最长寿同位素**质量数 − Z | 同位素丰度表（见下方说明） |
| `cpk_color` | 1–36 沿用旧 `elements.json`；37–118 取 Jmol 元素配色近似值（**仅显示用，非物性数据**） | 旧仓库数据；Jmol 配色表 |
| `electronegativity` | Pauling 标度；He / Ne / Ar 与 104+ 写 `null` | CRC Handbook of Chemistry and Physics / Wikipedia “Electronegativities of the elements” |
| `covalent_radius` | Cordero et al. 2008 单键共价半径（Å）；97+ 无表值写 `null` | Cordero et al., *Dalton Trans.*, 2008, 2832–2838 |
| `vdw_radius` | Bondi 1964 / Alvarez 2013 范德华半径（Å）；镧系、锕系与超重元素无公认值写 `null` | Bondi, *J. Phys. Chem.* 1964, 68, 441；Alvarez, *Dalton Trans.* 2013, 42, 8617 |
| `common_oxidation_states` | 常见非零氧化态，升序去重；超重元素证据不足的写 `[]` | CRC Handbook / Greenwood & Earnshaw, *Chemistry of the Elements* (2nd ed.) |
| `common_ions` | 1–36 从旧 `elements.json` 原样导入（`charge` / `radius_pm` / `name_zh`）；37–118 为 `[]` | 旧仓库数据（Shannon 1976 半径） |
| `exceptions` | 20 个元素的基态排布补丁（按 `(n, l)` 覆盖）；Lr 带 `note` | NIST Atomic Spectra Database / 教科书基态排布 |

## 2. `neutron_count` 的同位素选择

取**最常见同位素**（稳定元素）或**最长寿同位素**（放射性元素）的质量数减 Z，用于 3D 原子核的核子布置：

- 稳定元素例子：Rb-85、Mo-98、Cd-114、Sn-120、Te-130、Xe-132、Ba-138、Nd-142、Yb-174、Hf-180、W-184、Os-192、Pt-195、Hg-202、Pb-208；
- 无稳定同位素：Tc-98、Pm-145、Po-209、At-210、Rn-222、Fr-223、Ra-226、Ac-227、Pa-231、Np-237、Pu-244、Am-243、Cm-247、Bk-247、Cf-251、Es-252、Fm-257、Md-258、No-259；
- 超重元素用当前认可的最长寿命同位素质量数（如 Lr-266、Rf-267、Db-268、Sg-269、Bh-270、Hs-269、Mt-278、Ds-281、Rg-282、Cn-285、Nh-286、Fl-289、Mc-290、Lv-293、Ts-294、Og-294）。这些值会随新实验更新，只影响 3D 核子数与 `atomic_mass` 的展示。

## 3. 缺失值策略（`null`）

- 电负性：`He`、`Ne`、`Ar` 无 Pauling 值；104–118 未知 → `null`（解析为 `std::nullopt`，UI 显示 `-`，即 ASCII 版的「—」；ImGui 默认字体只有 ASCII）。
- 共价半径：`97`（Bk）起无 Cordero 表值 → `null`。
- 范德华半径：镧系（57–71）、锕系及超重（87–118）无广泛认可的实验/推荐值 → `null`。
- **不使用 0 代替缺失**；`0.0` 会被误读为真实测量值。

## 4. 20 个例外补丁（`exceptions`）

| Z | 元素 | 补丁 `(n,l)→电子数` | 最终价层 |
|---:|---|---|---|
| 24 | Cr | 3d=5, 4s=1 | 3d5 4s1 |
| 29 | Cu | 3d=10, 4s=1 | 3d10 4s1 |
| 41 | Nb | 4d=4, 5s=1 | 4d4 5s1 |
| 42 | Mo | 4d=5, 5s=1 | 4d5 5s1 |
| 44 | Ru | 4d=7, 5s=1 | 4d7 5s1 |
| 45 | Rh | 4d=8, 5s=1 | 4d8 5s1 |
| 46 | Pd | 4d=10, 5s=0 | 4d10 |
| 47 | Ag | 4d=10, 5s=1 | 4d10 5s1 |
| 57 | La | 4f=0, 5d=1 | 5d1 6s2 |
| 58 | Ce | 4f=1, 5d=1 | 4f1 5d1 6s2 |
| 64 | Gd | 4f=7, 5d=1 | 4f7 5d1 6s2 |
| 78 | Pt | 5d=9, 6s=1 | 4f14 5d9 6s1 |
| 79 | Au | 5d=10, 6s=1 | 4f14 5d10 6s1 |
| 89 | Ac | 5f=0, 6d=1 | 6d1 7s2 |
| 90 | Th | 5f=0, 6d=2 | 6d2 7s2 |
| 91 | Pa | 5f=2, 6d=1 | 5f2 6d1 7s2 |
| 92 | U | 5f=3, 6d=1 | 5f3 6d1 7s2 |
| 93 | Np | 5f=4, 6d=1 | 5f4 6d1 7s2 |
| 96 | Cm | 5f=7, 6d=1 | 5f7 6d1 7s2 |
| 103 | Lr | 6d=1（带 note） | 5f14 6d1 7s2 |

**Lr 的争议**：文献中既有 `5f14 6d1 7s2` 也有 `5f14 7s2 7p1` 的讨论。
本轮采用 `5f14 6d1 7s2`（与 Aufbau 顺序一致），在补丁的 `note` 里标注；
其余 19 个写进严格单测，Lr 单独一条只要求 `note` 非空、关键亚层正确，避免把有争议的排布当成「唯一正确答案」。

## 5. 已知取舍

- 37–118 的 `cpk_color` 只是显示色，没有物理含义；旧 36 元素的 CPK 配色保持不变。
- `common_oxidation_states` 是「常见价态」的教学摘要，不是全价态清单（例如 Fe 不列 +6，Cl 列 -1/+1/+3/+5/+7）。
- 109–113、115–118 的常见氧化态尚未建立，留 `[]`；114 Fl 按预测列 +2。
- 超重元素原子量/中子数会随 IUPAC 更新而变化，属于数据维护范畴。

## 6. 重新生成与校验

```bash
python3 .dev/build_elements.py
#   期望输出：wrote assets/data/elements.json: 118 elements, 20 exception entries
./build/molecule_viewer --dump O
#   期望看到：element database: 118 elements | example O: 1s2 2s2 2p4
#            config : 1s2 2s2 2p4 / shells : 2 6 等
ctest --test-dir build --output-on-failure
```

## 7. 阶段 C 展示层约定与不确定性（D34–D38）

### 7.1 周期表布局与分类着色（D34，纯展示）

- 位置由 `src/ui/periodic_table_layout.h` 的 `tableSlotOf()` 统一推导，**不写进 JSON**：
  - 主表按 `(period, group)` 放到 18 列 × 7 行；
  - f 区（`block == 'f'`，Z=57–71 / 89–103）放到主表下方的镧系 / 锕系两行，行内从第 3 列起 15 格；
  - 第 6 / 7 周期第 3 列是占位格（`57-71` / `89-103`），不放元素；
  - 主表空位（第 1 周期只有第 1 / 18 族；第 2、3 周期无 3–12 族）由 `mainCellExists()` 判断。
- 分类名来自 `ElementDatabase::categoryOf()`，只决定底色与详情文字，**不改任何物性数据**：
  - `lanthanide`（57–71）/ `actinide`（89–103）；d 区整块 `transition-metal`（含 Zn / Cd / Hg 等满 d 层元素）；
  - `noble-gas`（18 族）/ `halogen`（17 族）；1 号 H 归 `nonmetal`；1 族其余 `alkali-metal`；2 族 `alkaline-earth-metal`；
  - p 区类金属 `B Si Ge As Sb Te`（Z=5,14,32,33,51,52），非金属 `H C N O P S Se`（1,6,7,8,15,16,34），其余为 `post-transition-metal`。
- **不确定性**：类金属 / 后过渡金属 / 非金属的边界是教科书常见划分（如 Po、At 的归属有不同说法），
  这里只用于配色，不声称 IUPAC 唯一分类；`group=3` 对 f 区只是数据占位，真实位置由 Z 范围决定。
- 分类色与 `cpk_color` 是两套东西：周期表格底色用分类色，分子 / 原子视图仍用 `cpk_color`。

### 7.2 元素详情面板（D35）

- 静态属性直接读 `ElementMeta`：英文名、Z、周期 / 族 / 区、分类、电负性（Pauling）、共价半径（Å）、
  范德华半径（Å）、氧化态列表；缺失值统一显示 ASCII `-`（不显示 `0` 或伪造值）。
- 氧化态按钮由 `common_oxidation_states` 生成（不是另维护一份列表），选中态由当前 `AtomState::charge` 反查；
  键盘 `+` / `-` 键造成的非列表电荷（如 Fe⁺）时没有按钮亮起，属预期行为；
  He / Ne / Ar / Mt / Ds / Rg / Nh / Mc / Lv / Ts / Og 的 `common_oxidation_states` 为 `[]`，显示 `(none listed)`。
- `ionic radius` 只在 `common_ions` 中存在对应电荷且 `radius_pm > 0` 时显示（Shannon 1976, CN=6）；
  37–118 的 `common_ions` 为空，因此不显示离子半径；Cr⁶⁺ 之类有氧化态按钮但无登记半径的价态，
  按钮可切换排布式、但不显示半径（不编造 CN=6 半径）。
- 氧化态与登记离子的来源不同（前者 CRC / 教科书摘要，后者旧仓库 1–36 的 Shannon 表），
  **二者不完全重合是有意保留**：按钮只改「看什么电荷的排布」，半径「有才显示」。

### 7.3 离子电子排布（D36，规则计算而非数据）

- 离子排布不存 JSON，由 `ElectronConfigEngine` 按规则现算：中性结果 + 电荷修正
  （阳离子从最外层失电子：`n` 大先、同 `n` 时 `l` 大先，剥空外层后可动内层；阴离子按 Aufbau 续填），
  再按同一套泡利 / 洪特规则重算轨道与壳层。属于**教学示意**，不是光谱实验值。
- 合法范围：`|charge| <= 8`（`kMaxAbsCharge = 8`）且正电荷不超过该元素总电子数；越界返回 invalid
  （英文 error），界面红字提示、能级图清空，命令行非零退出。
- 不确定点：简单「失最外层」规则能正确给出 Fe²⁺/Fe³⁺、Cu²⁺、Cr³⁺、O²⁻ 等常见离子，但不覆盖
  复杂配位化学 / 高价态的真实电子结构；`common_oxidation_states` 中有按钮、但 `common_ions` 未登记半径的价态
  只用于示意排布，不宣称化学稳定性。

### 7.4 中性排布缓存（D37，纯运行时优化）

- `ElectronConfigEngine` 内部固定 119 格缓存只存 `charge == 0` 的结果，指针稳定、不改变任何数值；
  `--dump-cache-stats` 用于自检命中与指针稳定（`hits 11682 / misses 118` 为固定预期）。
- 缓存不落盘、不进 JSON，也不影响数据来源；若未来运行时热重载元素库需重建引擎。

## 8. 阶段 D 展示层约定与不确定性（D39–D42）

### 8.1 能级图（D39–D40，只改变「怎么画」）

- 每行直接携带引擎 `SubshellResult`（`key` / `electrons` / `orbitals`）：方框数 = `orbitals.size()`
  （s / p / d / f 分别为 1 / 3 / 5 / 7），箭头逐轨道读 `OrbitalState.spinUp / spinDown`；
  UI 不再自己数电子或套洪特规则（D39 删掉的 `splitElectrons` / `paired` / `single` 只留在注释与图例文本里）。
- 能量顺序完全由 `AufbauOrder` 的 `rank` 决定（不是按 `n` 排序）：补出来的「下一个填这里」占位行与
  激发目标行在建完后统一按 `rank` 稳定排序；所以 4s 在 3d 下方、5f 在 6d 下方，
  Pd 的 5s 占位也排在 4d 与 4p 之间。
- 占位行 / 激发目标行没有引擎结果，按 `key.l` 造 `2l+1` 个 0 电子空轨道；
  吸收阶段只改「显示用拷贝」的自旋标记，不重算排布。
- 最多 19 行（Aufbau 共 19 个亚层），画布在 `BeginChild` 里纵向滚动；`--dump-levels` 的补齐宽度按
  本图最宽亚层计算（不含 f 仍 20 字符，含 f 28 字符），这只是控制台排版，不改变化学数据。

### 8.2 轨道面板的亚层列表与形状（D41，展示层约定）

- 亚层下拉直接读当前元素 + 电荷的 `ElectronConfigResult::subshells`（`electrons > 0` 的项），
  与能级图同一份数据；**不是 JSON 里的独立清单**。选中状态 `(n, l)` 只存在 `ui::OrbitalState`，不进 `AtomState`。
- 默认「价层」是教学展示规则，不是唯一化学定义：最大占据主壳层 `n`（该层有 d/f 占据时只列该层 d/f，
  否则列该层 s/p）+ 部分填充的 d/f（任意更低 `n`）+ 紧邻外层（`n = maxN - 1`）的 d/f（即使填满）。
  因此 Cu / Zn / Au 默认包含 `3d10` / `5d10`，但 Hg 的 `4f14` 需勾选 `All subshells`；
  阳离子被剥空的 0 电子亚层不列（能级图里仍保留）。
- 切换元素 / 电荷或收起 `All subshells` 后，若选中亚层不在当前列表就回退到价层第一个可绘制亚层
  （优先 `l <= 2`），避免落在尚不能画的 f 亚层。
- 形状下拉按选中亚层的 `l` 过滤（s 1 种 / p 3 种 / d 5 种，共既有 9 种 `ShapeKind`）；
  `l = 3`（f）可选中但只提示 `f shape not implemented yet`，3D 视图不绘制（f 形状网格不在本阶段）。

### 8.3 阶段 D 不改动的数据与命令

- `assets/data/elements.json`、`assets/data/transitions.json`、`assets/data/crystals/*` 均无字段增删；
  `--dump*` 输出与阶段 C 结束时逐字节一致（`--dump-orbital` 仍只打 s / p / d 九种形状）。

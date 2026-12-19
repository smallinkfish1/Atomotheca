# 第 33 天实现原理：旧模块切换与阶段 B 收口

阶段 B 的第 6 天，也是收口日。D28–D32 把新引擎 `src/chemistry/` 造了出来，
但界面上跑的仍是旧的 `src/orbital/element.*`（36 个元素、手写排布表）。
今天做三件事：

1. **把全部调用点从 `orbital/element.*` 切到 `chemistry/`**，然后删掉旧模块与过渡命令；
2. **把 v2 数据变成正式文件 `assets/data/elements.json`**（118 个元素），删掉 `elements.v2.json`；
3. **收口发版 `0.4.0`**：版本号、测试、回归、计划文档一次对齐。

---

## 1. 为什么要「切换」而不是并存

D28–D32 期间，新旧两条链路是并存的：界面读旧 `orbital::ElementDatabase`（36 元素），
新引擎只在 `--dump-element / --dump-config / --validate-elements` 这些过渡命令里跑。
并存只是施工方便，代价是：

- 同一份「元素是什么」有两套结构体（`orbital::Element` 与 `chemistry::ElementMeta`），
  UI 要用新字段就得两边转换；
- 旧模块里写死的 `makeIon`（剥电子）与新引擎的 `computeByZ` 是两套规则，容易各算各的；
- 过渡命令 D33 之后就是重复入口，留着只会让人不知道该用哪个。

所以 D33 的目标是**只留一条链路**：`assets/data/elements.json`（schema v2）→ `chemistry::ElementDatabase`
→ `ElectronConfigEngine` → 全部 scene / ui / cli。旧模块一行不留。

## 2. 迁移对照：谁搬到了哪里

| 旧位置（`orbital/element.*`） | 新位置（`chemistry/` 或调用方） | 说明 |
|---|---|---|
| `ElementDatabase::loadFromFile` / `findByZ` / `findBySymbol` / `parseInput` / `categoryOf` | `chemistry::ElementDatabase`（D28 已有） | 加载器错误报告更细（字段 + 下标） |
| `Element`（name / Z / mass / neutrons / colors / shells / config…） | `chemistry::ElementMeta` + `ElectronConfigResult` | 静态字段在 `ElementMeta`，电子相关一律现算 |
| `Element::shellElectrons` | `ElectronConfigResult::shellElectrons`（`std::array<int,8>`，下标即 n） | 不再存 `shellCount`，改用 `highestShell()` 现算 |
| `Element::makeIon(charge)` | **D33 过渡适配** `chemistry::applyIonCharge(neutral, charge)` / `computeIonConfig` | 见 §3，D36 会并入 `compute(..., charge)` 后删除 |
| `Subshell` / `parseSubshell` / `subshellLetter` / `subshellName` | `chemistry/aufbau_order.*`（D33 迁入） | 这些是纯文字工具，和填充顺序同属「亚层」概念 |
| `IonInfo` / `commonIons` | `chemistry::IonInfo`（D28 已有） | 字段不变，加载时多校验电价不重复 |
| 跃迁：`Transition` / `TransitionDatabase` / `isHydrogenLike` / `hydrogenWavelengthNm` / `transitionWavelengthNm` / `wavelengthToRgb` / `isVisibleWavelength` / `wavelengthBandName` / `excitationTargets` / `highestOccupied` | **新建 `chemistry/transition.{h,cpp}`** | D26 的实现整段搬过来，只把 `orbital::` 换成 `chemistry::` |
| `Element` 里的跃迁能量排序 `energyKey = {n+l, n}` | 改为按 `Subshell::rank` 比较 | rank 就是 Aufbau 顺序（D29），不用再算 `n+l` |

`src/orbital/` 现在只剩 `cloud.*`（电子云）与 `shape.*`（轨道形状）两个纯数学模块，
名称与计划一致；`grep -rn "orbital/element" src tests` 结果为空。

## 3. D33 过渡适配：`applyIonCharge` 与离子显示

新引擎的 `computeByZ(z, charge)` 在 D30 起对 `charge != 0` 显式返回 invalid
（`"charge correction is not implemented yet (scheduled D36)"`），因为离子排布要按
「先中性、再失/得电子」的规则做，属于 D36 的主题。但 D33 界面就得能看离子
（2D 视图按 `+/-` 切电荷、能级图要画 Fe²⁺、`--dump-shells Fe 2`），所以今天先放一个
**明确标注为过渡**的适配层，D36 删除：

- `applyIonCharge(neutral, charge)`：
  - `charge == 0` 原样返回；
  - **阳离子**：从最外层开始逐个失电子（n 大先、同 n 时 l 大先）；
  - **阴离子**：按 `aufbauSubshells()` 顺序往第一个未满亚层塞电子；
  - **保留被剥空的亚层**（`electrons = 0`）：能级图要画出「Fe²⁺ 的 4s 空了」这一行；
  - 不修改传入的 `neutral`；`totalElectrons` 在总电子校验之前赋值，校验失败时仍保留实际总数。
- `computeIon` / `computeIonByZ` / `computeIonConfig`：便捷入口，先算中性再套 `applyIonCharge`。
- `ionLabel(symbol, charge)`：`("Fe", +2) -> "Fe2+"`、`("H", +1) -> "H+"`，取代旧 `makeIon` 的 `name`。
- `highestShell(shells)`：有电子的最高层号（全空返回 0），取代旧的 `shellCount` 字段。
- `formatShells(shells)`：`"2 8 14 2"`（跳过尾部空层）；`formatFillOrder(subshells)`：按 rank 顺序拼排布式、跳过 0 电子亚层，空排布返回 `"(empty)"`。

一个容易误解的点：`ElectronConfigResult::subshells` 是「只列 `electrons > 0`」，而
`applyIonCharge` 阳离子结果特意保留 0 电子亚层。这两个不矛盾——前者是中性引擎的约定，
后者是离子适配为了能级图多留的一行；能级图在 D39 会用新接口重写。

## 4. 数据文件：v2 转正

- `.dev/build_elements.py` 的 `OUT_PATH` 从 `assets/data/elements.v2.json` 改为
  `assets/data/elements.json`；旧 v1 的 36 条数据以内联常量 `LEGACY_1_36 = {z: {...}}` 保留在脚本里，
  所以脚本**自包含**、不依赖旧文件也能重跑，重跑输出与之前 v2 文件逐字节相同
  （`wrote assets/data/elements.json: 118 elements, 20 exception entries`）。
- 旧 v1 `assets/data/elements.json` 被新文件覆盖，`assets/data/elements.v2.json` 删除
  （`git add -u` 记录删除）。`docs/data-sources.md` 同步说明：哪个文件是正式数据、
  旧文件已删、脚本内联旧 36 条、JSON 解析许可清单（`chemistry/element_database.cpp`、
  `chemistry/transition.cpp`、`data/crystal_loader.cpp` 三处允许 `nlohmann/json`）。
- `tests/test_chemistry.cpp` 的路径与注释同步改成 `elements.json`。

## 5. 命令行：`--dump` 变成统一报告，过渡命令退场

删掉 `--dump-element`、`--dump-aufbau`、`--dump-config`、`--validate-elements`
（四个变量的解析分支、执行块与旧打印函数 `printElectronConfig` / `printAufbauTable` /
`printChemistryElement` 一并删除），帮助文本同步更新。`--dump <symbol>` 现在是新的统一报告
（`describeElement`），输出结构：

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
  subshells     :
    1s  2/2  [==]
    2s  2/2  [==]
    2p  4/6  [====..]
  common ions   :
    O2-  140 pm   electrons=10  1s2 2s2 2p6  shells=2 8
```

设计要点：

- 缺失字段（如 Og 的电负性/共价半径）显示 `-`，半径有值时带单位 `A`，无值只写 `-`（不带单位后缀）；
- 亚层按**书写顺序**（n 升序、同 n 按 l 升序）排序后打印，每行 `electrons/capacity [==..]`（`=` 成对电子、`.` 空轨道），
  与 `config` 字符串顺序一致；`energy order` 只在填充顺序与书写顺序不同时才多打一行；
- `common ions` 每个离子一行：`name`（宽 5 左对齐）`半径`（宽 9）`electrons=… config … shells=…`；
- 启动摘要行改成 `element database: 118 elements  |  example O: 1s2 2s2 2p4`（示例 O 的排布用新引擎现算）。

其余 `--dump-*` 命令迁移时**输出格式不变**：`--dump-shells`（`describeShells` 与旧输出逐字一致）、
`--dump-levels`、`--dump-atom3d`、`--dump-crystal`、`--dump-transition` 只换了数据来源。
`--dump-table` 因为数据库变成 118 个元素，第 6、7 周期开始出现（f 区按 `group = 3` 占位，
所以第 6 周期显示 `Cs Ba La Hf Ta …`、第 7 周期 `Fr Ra Ac Rf Db …`，镧系/锕系还没单列成两行，
这是 D34 的任务）。

## 6. 各层调用点的改动

- **app**：`app_state.h` 的全局库换成 `chemistry::ElementDatabase g_elements` 与
  `chemistry::TransitionDatabase g_transitions`；`atom_state.h` 的 `registeredIon` 与
  `subshellsOf` 走 `chemistry`（`subshellsOf` 调 `computeIonConfig`）；
  `scene.cpp` 的 `loadElementDatabase` 成功后 `chemistry::setActiveDatabase(&g_elements)`；
  `cli.cpp` 重写 `describeElement` / `describeShells` / `printTransitionLine` 并迁移所有 `--dump*`。
- **scene**：`atom_scene` 用 `computeIonConfig` + `highestShell` + `ionLabel` + `formatShells`；
  `ion_species`、`ionic_scene` 同步换类型与 `ionLabel`。
- **ui**：`periodic_table`、`atom_view_2d`、`control_panel` 全部换 `chemistry::` 类型与函数；
  `energy_diagram` 的 `LevelRow` 做了结构调整（见下），`refresh` 直接吃 `computeIonConfig` 的
  按 rank 升序结果（含 0 电子亚层），虚拟激发目标仍走 `chemistry::excitationTargets(ion, 3)`。
- **render / main**：`renderer.cpp` 与 `main.cpp` 的 `Element` 指针换成 `chemistry::ElementMeta`，
  跃迁取色走 `chemistry::wavelengthToRgb`；`main.cpp` 仍是 246 行（未膨胀）。

### `LevelRow` 的变化

旧的 `LevelRow` 把电子数存在 `Subshell` 里（`orbital::Subshell` 带 `electrons` 字段）。
`chemistry::Subshell` 是纯 `(n, l, rank, capacity)`，不带电子数，所以 `LevelRow` 增加一个
`int electrons = 0;` 字段，原来读 `row.sub.electrons` 的地方改读 `row.electrons`。
同一个结构体里仍留着 `paired` / `single`（D39 重写能级图时再删）。

## 7. 测试改写

`tests/test_element.cpp` 从旧模块的单元测试改成新引擎的回归测试（6427 checks）：

- 数据库 118 个元素；遍历全部元素调 `engine.computeByZ(e.Z)`，检查 `valid`、
  每亚层 `0 < electrons <= capacity`、`l < n`、`orbitals.size() == 2l+1`、亚层电子和 == Z、
  `totalElectrons == Z`、壳层和 == Z（壳层求和单独循环 `n = 1..7` 累加 `shellElectrons[n]`，
  避免在亚层循环里重复累加同一层）；
- 离子：Fe²⁺ 24 `1s2 2s2 2p6 3s2 3p6 3d6`、Fe³⁺ 23、Fe²⁶⁺ 裸核（valid，`totalElectrons == 0`）、
  Fe²⁷⁺ 无效且 `totalElectrons == 0`（逐次剥光后 break，再被总电子校验拦下）；
- `AtomState` 电荷夹紧不变；
- 跃迁部分改用 `chemistry::isHydrogenLike / hydrogenWavelengthNm / wavelengthToRgb /
  isVisibleWavelength / wavelengthBandName / transitionWavelengthNm / highestOccupied /
  excitationTargets`，类氢 H、H⁺、Na⁺ 与 Fe 的 HOMO/激发目标，以及 8 类坏 `transitions.json` 数据被拒。

`tests/CMakeLists.txt` 的 `mv_data` 去掉 `orbital/element.cpp`、加入 `chemistry/transition.cpp`，
现在测试 target 只链 `chemistry/{element_database,aufbau_order,electron_config,transition}.cpp`
与 `data/{crystal,crystal_loader}.cpp`，不链 GL / GLFW / ImGui。

## 8. 构建配置与验证

`CMakeLists.txt` 按冻结流程暂存（worktree 含 Web 段）：`project(MoleculeViewer VERSION 0.3.2 → 0.4.0)`；
`src/orbital/element.cpp` 一行替换为 `src/chemistry/transition.cpp`（注释注明「第 33 天：跃迁」）；
测试 target 注释改为「只链 chemistry/*.cpp 与 data/」。

实际验证（本机，GNU 14.2.0）：

```bash
cmake --build build -j 4                              # 0 warning
ctest --test-dir build --output-on-failure            # 3/3 passed
./build/tests/test_element                            # OK (6427 checks, 0 failures)
./build/tests/test_chemistry                          # OK (27211 checks, 0 failures)
./build/tests/test_crystal                            # OK (48 checks, 0 failures)
./build/molecule_viewer --version                     # Molecule Viewer v0.4.0
```

回归 30 条命令（`--dump`、`--dump-shells`、`--dump-levels`、`--dump-atom3d`、`--dump-crystal`、
`--dump-transition`、`--dump-orbital`、`--dump-cloud`、`--dump-table`，含错误路径）：

- 所有命令退出码与迁移前一致；
- 与迁移前逐字对比，**非预期差异为 0**；预期差异只有：
  - 首行摘要变成 `element database: 118 elements  |  example O: …`；
  - `--dump` / `--dump-shells` 走新报告格式（新增字段、subshells 条带图、离子行格式）；
  - `--dump-table` 多出第 6、7 周期（f 区占位，D34 单列）；
  - `--dump Xx` 的可用元素数从 36 变 118；`--version` 变 `0.4.0`；`--help` 删除 4 个过渡命令；
- `--dump-element O` 报 `molecule file not found`（命令已删，符合预期）。

结构检查：`grep -rn "glad/glad.h" src` 恰好 3 行有效 include（`shader.h`、`renderer.cpp`、`main.cpp`）；
`nlohmann/json` 仅出现在 `chemistry/element_database.cpp`、`chemistry/transition.cpp`、
`data/crystal_loader.cpp`（以及测试）；`src/` 新增 C++ 字符串字面量全 ASCII；`grep -rn "orbital/element" src tests` 为空。

## 9. 改动文件

| 文件 | 改动 | 为什么 |
|---|---|---|
| `CMakeLists.txt` | 版本 `0.4.0`；源列表 `orbital/element.cpp → chemistry/transition.cpp` | 阶段 B 收口版本与构建源 |
| `assets/data/elements.json` | 覆盖为 schema v2、118 元素 + 20 例外 | v2 转正 |
| `assets/data/elements.v2.json` | 删除 | 过渡文件名退场 |
| `.dev/build_elements.py` | 输出改 `elements.json`；内联 `LEGACY_1_36` | 脚本自包含、可复现 |
| `docs/data-sources.md` | 更新文件说明、脚本内联说明、JSON 解析许可清单 | 文档与代码一致 |
| `src/chemistry/aufbau_order.{h,cpp}` | 新增 `subshellLetter` / `subshellName` / `parseSubshell` | 从旧模块迁入工具 |
| `src/chemistry/electron_config.{h,cpp}` | 新增 `computeIon*` / `applyIonCharge` / `computeIonConfig` / `ionLabel` / `highestShell` / `formatShells` / `formatFillOrder`；删重复文字工具 | D33 过渡适配 |
| `src/chemistry/transition.{h,cpp}` | 新建：D26 跃迁实现迁入 `chemistry` | 去 `orbital/element` 依赖 |
| `src/orbital/element.{h,cpp}` | 删除（-1107 / -275 行）；`shape.h` 仅改注释 | 旧模块退场 |
| `src/chemistry/element_database.cpp` | 仅改注释（JSON 解析许可清单指引） | 注释去旧引用 |
| `src/app/{app_state,atom_state,scene,excitation,cli}.*` | 类型/调用点迁移；`cli.cpp` 新 `--dump` 报告、删过渡命令与旧打印函数 | 唯一链路 |
| `src/scene/{atom_scene,ion_species,ionic_scene}.*` | 迁移到 `chemistry` 与 `computeIonConfig` | 场景层 |
| `src/ui/{periodic_table,energy_diagram,atom_view_2d,control_panel}.*` | 迁移；`LevelRow.electrons`；`refresh` 吃 rank 序结果 | 界面层 |
| `src/render/renderer.cpp`、`src/main.cpp` | `ElementMeta*`、`wavelengthToRgb` | 渲染与入口 |
| `tests/CMakeLists.txt` | `mv_data` 换 `chemistry/transition.cpp` | 测试依赖 |
| `tests/test_element.cpp` | 重写为 118 元素 + 离子 + 跃迁回归（6427 checks） | 新引擎测试 |
| `tests/test_chemistry.cpp` | 数据路径改 `elements.json` | 数据转正 |

## 10. 已知限制与下一步

- **周期表仍是 18 列 × 7 行**，f 区按 `group = 3` 占位，第 6/7 周期看起来是
  `Cs Ba La Hf …`（没有单列镧系/锕系）。D34 做 118 格布局 + 两行单列。
- `computeByZ(z, charge)` 对 `charge != 0` 仍返回 invalid，离子排布暂时由
  **D33 过渡适配** `applyIonCharge` 承担；D36 把电荷修正并入引擎后删除适配函数。
- 配置缓存仍在 D37；`LevelRow.paired/single` 仍在，D39 重写能级图时删除。
- `--dump` 报告格式已变化，按旧格式解析的脚本需要更新（已在发布说明「已知限制」注明）。

## 11. 提交建议（已按此提交）

```bash
# devlog 分支
git add README.md principles/day33-旧模块切换与阶段B收口.md principles/day28-33-化学引擎.md \
        releasenotes/day33-旧模块切换与阶段B收口.md \
        releasenotes/day28-*.md releasenotes/day29-*.md releasenotes/day30-*.md \
        releasenotes/day31-*.md releasenotes/day32-*.md
git commit -m "docs(day33): 旧模块切换与阶段 B 收口原理、总览、发布说明与索引"
git push origin devlog

# main 分支（只 add 当天文件；CMakeLists.txt 已按冻结流程暂存）
git add -f .dev/build_elements.py
git add assets/data/elements.json assets/data/elements.v2.json docs/data-sources.md \
        src/chemistry src/app src/scene src/ui src/render/renderer.cpp src/main.cpp \
        src/orbital/element.h src/orbital/element.cpp src/orbital/shape.h \
        tests/CMakeLists.txt tests/test_element.cpp tests/test_chemistry.cpp \
        devlog/milestone.md devlog/dailyplan.md devlog/generalplan.md AGENTS.md
git commit -m "feat(chemistry): 切换全部调用点到 chemistry 引擎并收口阶段 B（0.4.0）"
git push origin main
```

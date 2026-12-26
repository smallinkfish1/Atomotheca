# Atomotheca 每日开发计划（D28–D74）

> 一次只推进一天。开工前看 [milestone.md](milestone.md) 的当前位置与本文件当天的条目；
> 通用规则、接口契约、schema、验证命令、版本规则都在 [generalplan.md](generalplan.md)。
> 2026-12-25 起阶段 E / P / G / H 按 [atomotheca-ui-plans/](atomotheca-ui-plans/README.md) 的新计划执行
> （Vim 式 Shell → GT 周期表 → Vim 式分子编辑器 → 晶体 / 晶胞创建）；同日按用户要求新增阶段 **F「原子浏览增强」**
> （D50–D56，3D 核外电子运动、能层间距缩放与聚焦、2D 课本式结构示意图），插在阶段 E 与阶段 P 之间；
> **UI 完成即 `1.0.0`**（2026-12-26 用户确认）：阶段 E 收口 `1.0.0`（D49）；后续 1.x 线：F `1.1.0` → P `1.2.0` → G `1.3.0` → H `1.4.0` → Web `web-v1.5.0`；
> 阶段 I（Web / WebAssembly）与最终 `2.0.0` 顺延，见 [backlog.md](backlog.md)。
> 文档目录写法：原理文档写在 `devlog` 分支 `principles/dayNN-主题.md`、发布说明 `releasenotes/dayNN-主题.md`、截图 `screenshots/dayNN-描述.png`（本地 worktree `../molecule-viewer-devlog`）；「使用说明」已取消。本目录四份计划文件留在 main。发版前先 push devlog 分支。

## 日程总览

| 天 | 阶段 | 主题 | 状态 |
|---|---|---|---|
| D28 | B | v2 schema 与 `ElementDatabase` | 完成 |
| D29 | B | `AufbauOrder` 与 rank | 完成 |
| D30 | B | 填充、例外补丁、壳层汇总 | 完成 |
| D31 | B | 轨道展开（泡利 + 洪特）与排布式字符串 | 完成 |
| D32 | B | 118 个元素数据 | 完成 |
| D33 | B | 切换旧模块与阶段 B 收口（`v0.4.0`） | 完成 |
| D34 | C | 118 格周期表布局 | 完成 |
| D35 | C | 元素详情面板 | 完成 |
| D36 | C | 离子的电子排布 | 完成 |
| D37 | C | 配置缓存与性能 | 完成 |
| D38 | C | 阶段 C 收口（`v0.5.0`） | 完成 |
| D39 | D | 能级图读取 `OrbitalState` | 完成 |
| D40 | D | 能级图支持全部元素与能级交错 | 完成 |
| D41 | D | 轨道选择列表由引擎生成 | 完成 |
| D42 | D | 阶段 D 收口（`v0.6.0`） | 完成 |
| D43 | E | 主题、Shell 骨架与底部两行 | 完成 |
| D44 | E | 启动页与 Startup 模式 | 完成 |
| D45 | E | 模式状态机、命令解析与命令表（第一批） | 完成 |
| D46 | E | 参数补全、Output 浮层与 `:dump*` | 待开始 |
| D47 | E | 面板注册表、`Esc` 选择器与现有面板套壳 | 待开始 |
| D48 | E | Vim 键位、Help、`:set` 与响应式 | 待开始 |
| D49 | E | Vim 式 Shell 收口（`v1.0.0`） | 待开始 |
| D50 | F | 视图状态、能层半径公式与电子轨道纯函数 | 待开始 |
| D51 | F | 3D 原子核外电子运动接入与开关 / 调速 | 待开始 |
| D52 | F | 能层间距缩放、逐层调节与聚焦外层浏览 | 待开始 |
| D53 | F | 2D 课本式结构示意图布局与 `--dump-schematic` | 待开始 |
| D54 | F | 2D 示意图交互、主题配色与 3D 联动 | 待开始 |
| D55 | F | 新命令 / 面板 / 键位与全量测试 | 待开始 |
| D56 | F | 阶段 F 收口（`v1.1.0`） | 待开始 |
| D57 | P | P1 GT 元素表数据层、颜色纯函数与单测 | 待开始 |
| D58 | P | P2 16×16 矢量材料图标库 | 待开始 |
| D59 | P | P3 周期表 GT 配色、`:palette` 切换、详情/tooltip/图例 | 待开始 |
| D60 | P | P4 多形态切换、`:form`、`fluidicon`、按元素记忆 | 待开始 |
| D61 | P | P5 全屏视图、`gt5`/`gtm` 子源、响应式与收口（`v1.2.0`） | 待开始 |
| D62 | G | `editor/` 数据层 `MoleculeEditor` | 待开始 |
| D63 | G | Edit 模式骨架与 EDITOR 面板 | 待开始 |
| D64 | G | 放置、选择、删除、移动 | 待开始 |
| D65 | G | 建键、删键、键级 | 待开始 |
| D66 | G | 撤销 / 重做与键盘全流程 | 待开始 |
| D67 | G | `molfile_writer` 导出 `.mol` 并回读校验 | 待开始 |
| D68 | G | 阶段 G 收口（`v1.3.0`） | 待开始 |
| D69 | H | 晶体 JSON 扩展（晶格矢量 / 分数坐标 / 电荷 / 多晶体索引） | 待开始 |
| D70 | H | 晶胞线框与坐标轴（`GL_LINES`） | 待开始 |
| D71 | H | 位点渲染、周期边界、离子半径比例 | 待开始 |
| D72 | H | 多晶胞（`cell 1..3`）与实例化 | 待开始 |
| D73 | H | 内置晶体库与切换（5 种） | 待开始 |
| D74 | H | 创建晶胞 / 添加离子与阶段 H 收口（`v1.4.0`） | 待开始 |

---

## 阶段 B：化学规则引擎与 118 元素数据（D28–D33，收口 `0.4.0`）

**阶段目标**：把「电子排布」从存储数据变成规则计算结果，元素数据从 36 扩到 118，旧 `orbital/element.*` 退场。

**阶段完成定义**：118 个元素全部由引擎算对（`ctest` 3 组全绿，`--dump O` 显示 `1s2 2s2 2p4` 新报告）；
周期表 / 能级图 / 轨道 / 电子云四个面板在 36 元素上的既有行为不变（30 条 `--dump*` 回归，非预期差异 0）。
> 实际验收（D33 收口）：过渡命令 `--validate-elements` 已在 D33 删除，改由 `ctest` 与 `--dump` 统一报告验证；详见 `devlog/milestone.md` 与 devlog 分支 `principles/day28-33-化学引擎.md`。

### D28：v2 schema 与 `ElementDatabase`

- **目标**：`src/chemistry/` 立起来，能加载 9 个代表元素的 v2 数据（新文件 `assets/data/elements.v2.json`）。
- **涉及**：`src/chemistry/orbital_state.h`、`element_database.{h,cpp}`、`assets/data/elements.v2.json`、`CMakeLists.txt`、`src/app/cli.cpp`（临时 `--dump-element`）
- **做法**：
  1. 先迁移 H、C、N、O、Fe、Cr、Cu、Na、Cl 9 条到 v2（含 `atomic_mass / neutron_count / cpk_color / common_ions` 旧值 + 新字段）。
  2. `ElementDatabase::loadFromFile` 解析并逐条校验（见 [generalplan.md](generalplan.md)「数据文件 schema」）；可空字段 `is_null()` → `nullopt`；
     类型/范围错误报出 `elements[i].字段名`。
  3. 写 [generalplan.md](generalplan.md)「接口契约」里的完整头文件签名（实现可先留空，`TODO:` 显式标注）；`activeDatabase()` 接口先就位。
  4. CLI 加过渡命令 `--dump-element <sym>`：直接读 `elements.v2.json`，输出
     `Z=8 period=2 group=16 block=p en=3.44 cov=0.66 vdw=1.52 ox=-2,-1`（缺失显示 `-`）。
  5. 旧 `elements.json` / `orbital/element.*` / 现有 UI 一律不动。
- **验收**：
  - `--dump-element O` 输出上述字段；`--dump-element He` 的电负性显示 `-`（缺失）。
  - 人为把 Z 改成重复值、group 改成 19、把 `electronegativity` 改成字符串 → 加载被拒并指出字段/下标。
  - Linux 与 MinGW 交叉编译均 0 告警；旧界面 / ctest 不受影响。
- **预估**：1 天

### D29：`AufbauOrder` 与 rank

- **目标**：19 个亚层的顺序与容量由规则生成，不手写。
- **涉及**：`src/chemistry/aufbau_order.{h,cpp}`、`src/app/cli.cpp`（`--dump-aufbau`）
- **做法**：
  1. 枚举 `n = 1..7`、`l = 0..n-1`，按 `(n+l, n, l)` 升序排序，写入 `rank`。
  2. `aufbauSubshells()` 首次调用时构建，之后返回同一份静态只读 vector（不每帧构造）。
  3. 单测断言首 10 项为 `1s 2s 2p 3s 3p 4s 3d 4p 5s 4d`、19 项容量总和 = 118、`rank(4s) < rank(3d)`。
- **验收**：
  - `--dump-aufbau` 打印 rank / n / l / 容量 / 累计电子的 19 行表。
  - 连续调用 `aufbauSubshells()` 1000 次返回同一地址（不重新分配）。
- **预估**：0.5 天

### D30：填充、例外补丁、壳层汇总

- **目标**：`computeElectronConfig` 的前 4 步跑通，O / Fe / Cr / Cu 的电子数与亚层数正确。
- **涉及**：`src/chemistry/electron_config.{h,cpp}`、`src/app/cli.cpp`
- **做法**：
  1. 输入解析复用 `ElementDatabase::parseInput`（`O` / `o` / `8`）；失败返回 `valid=false, error="unknown element: Xx"`。
  2. 按 rank 顺序填充：对每个亚层 `take = min(剩余电子, capacity)`，直到用完 Z 个。
  3. 应用 `exceptions[Z]` 补丁：按 `(n,l)` 覆盖 `electrons`；补丁指向不存在的亚层直接报错（不静默忽略）。
  4. 校验：改后总电子 == Z；每亚层 ≤ capacity；通过才置 `valid=true`。
  5. 按 n 汇总 `shellElectrons[n]`（下标 1..7）。
  6. 单测覆盖 O / Fe / Cr / Cu 的亚层与壳层。
- **验收**：
  - O/8 → 8，shell `[2,6]`；Fe/26 → `[2,8,14,2]`；Cr/24 → `[2,8,13,1]`；Cu/29 → `[2,8,18,1]`。
  - Cr 的亚层里 3d=5、4s=1；Cu 的 3d=10、4s=1。
  - `computeElectronConfig("Xx")` 返回 invalid，不崩。
  - 把例外表里 Cr 的 3d 写成 6（总数 25）→ 计算报 `total 25 != 24`（数据错误可复现）。
- **预估**：1 天

### D31：轨道展开（泡利 + 洪特）与排布式字符串

- **目标**：每个亚层展开成 `2l+1` 个 `OrbitalState`，生成 ASCII 排布式字符串。
- **涉及**：`src/chemistry/electron_config.cpp`、`orbital_state.h`
- **做法**：
  1. 亚层电子数 e、轨道数 m = 2l+1：单占数 `single = min(e, m)`，前 single 个轨道 `spinUp=true`；
     剩余 `pairs = e - single`，前 pairs 个轨道再 `spinDown=true`；`ml` 从 `-l` 递增到 `+l`。
  2. 断言：每轨道最多 1 个 up、1 个 down；`Σ(up+down) == e`；不出现 `!spinUp && spinDown`。
  3. `subshells` 按 rank 升序（能级图顺序）；字符串按「n 升序，同 n 按 l 升序」拼接，只含 `electrons > 0` 的亚层。
  4. `configText` / `configAscii` 均为 ASCII（`1s2 2s2 2p6 3d6 4s2`）。
- **验收**：
  - O：`1s2 2s2 2p4`；2p 三个轨道依次 `↑↓`、`↑`、`↑`。
  - Fe：`1s2 2s2 2p6 3s2 3p6 3d6 4s2`；3d 五个轨道 `↑↓ ↑ ↑ ↑ ↑`，4s `↑↓`。
  - Cr：`1s2 2s2 2p6 3s2 3p6 3d5 4s1`；3d 五个全 `↑`，4s 一个 `↑`。
  - Cu：`…3d10 4s1`；字符串里 3d 在 4s 前，`subshells` 里 4s 在 3d 前。
- **预估**：1 天

### D32：118 个元素数据

- **目标**：`elements.v2.json` 完整覆盖 1–118，静态字段尽量齐，例外表齐全。
- **涉及**：`assets/data/elements.v2.json`、`.dev/build_elements.py`、`docs/data-sources.md`、`--validate-elements`
- **做法**：
  1. 新建 `.dev/build_elements.py`：Z / symbol / name_en / name_cn / period / group / block 由 Z 推导，不手写位置；
     旧 36 条的 `atomic_mass / neutron_count / cpk_color / common_ions` 从旧 `elements.json` 导入。
  2. 电负性、共价半径、范德华半径、常见氧化态从公开表整理进脚本的数据块，再导出 JSON；
     **来源写进 `docs/data-sources.md`**；查不到的写 `null`，不估算、不编造。
     `neutron_count` 取最常见/最长寿同位素质量数 − Z（超重元素注明所用同位素）。
  3. 写入 20 条例外；Lr 带 `note`。
  4. `--validate-elements`：遍历 118 条，检查唯一性、范围、字段类型，并用引擎算每种元素，断言
     `valid && totalElectrons == Z && Σ shellElectrons == Z`；输出 `118 elements, 118 valid, 0 errors`。
  5. 抽查 10 个元素（H、C、O、Na、Cl、Fe、Cu、Ag、Au、U）与教科书排布一致。
- **验收**：
  - `--validate-elements` 输出 `118 elements, 118 valid, 0 errors`。
  - `--dump-element Au` 显示 `5d10 6s1`；`Pd` 显示 `4d10`（5s 不出现在 subshells）；`La` `5d1 6s2`；`Gd` `4f7 5d1 6s2`。
  - JSON 内搜索不到 `electronConfiguration` / `subshells` / `ions` / `category`。
  - 数据来源文档存在且每个表都标了来源与年份。
- **预估**：1 天（数据整理可顺延 0.5 天，不填假数据）

### D33：切换旧模块与阶段 B 收口（`v0.4.0`）

- **目标**：旧 `orbital/element.*` 退场，所有调用点改用 `chemistry/`；阶段收口发版。
- **涉及**：`src/orbital/element.{h,cpp}`（拆分/删除）、`src/chemistry/transition.{h,cpp}`（新）、
  `app/*`、`scene/*`、`ui/*`、`tests/*`、`assets/data/elements.json`、`CMakeLists.txt`、`docs/`
- **做法**：
  1. `grep -rn "orbital/element\|element\.h" src tests` 列出全部调用点，逐个改：
     - `ElementDatabase` → `chemistry::ElementDatabase`；`find(sym)` → `findBySymbol`；`findByZ` 保留；
     - `configurationForCharge` → `compute(symbol, charge)`；`makeIon(charge)` → `ElectronConfigResult`（或用 `Ion` 适配包装）；
       `electronsByShell` → `result.shellElectrons`；`energySequence()` → `aufbauSubshells()`；
     - `Element::subshells` 字段消失，UI 改读 `result.subshells`（`SubshellResult`）。
  2. D26 跃迁相关声明/实现从 `element.*` 搬到 `chemistry/transition.*`；`app_state.h` 的
     `g_transitions`、`excitation.h`、`ui/energy_diagram.*`、`cli.cpp`、`tests/test_element.cpp` 同步改 include 与命名空间。
  3. 用 `elements.v2.json` 覆盖 `assets/data/elements.json`，删除 `elements.v2.json`；
     `--dump <sym>` 改为输出新报告（含新字段 + config + shells），删除临时 `--dump-element`。
  4. `CMakeLists.txt` 加 `src/chemistry/*.cpp`；`tests/CMakeLists.txt` 的 `mv_data` 加 chemistry 源文件、
     加 `test_chemistry`（只链数据源，不链 glad）；`test_element` 保留跃迁/离子回归并按新接口改写。
  5. 阶段收口：devlog 分支阶段总览 `principles/day28-33-化学引擎.md` + 逐日 `principles/day28-*.md` ~ `day33-*.md`；`releasenotes/day28-*.md` ~ `day33-*.md` 的 D28–D33 全部回填 `version: 0.4.0`；
     `CMakeLists.txt` 升 `0.4.0`；README 如有用户可见变化只给建议（不直接覆盖）。
- **验收**：
  - `ctest` 全绿（`element_data` / `crystal_data` / `chemistry_data`，或按实际测试名）；
  - `grep -rn "orbital/element" src tests` 无输出；`grep -rnE "include.*nlohmann" src/` 只剩 `chemistry/element_database.cpp` 与 `data/crystal_loader.cpp`；
  - 旧 36 元素的 `--dump-shells` / `--dump-levels` / `--dump-atom3d` / `--dump-crystal` / `--dump-transition` 行为不变（既有全部 `--dump*` 回归命令）；
  - 周期表、能级图、2D/3D 原子、轨道、点云、NaCl、跃迁在 36 元素上仍可显示（按预期结果由用户自查，不自动截图）；
  - 版本 `0.4.0`，CI 两平台绿（Linux + Windows MSVC）。
- **预估**：1 天

---

## 阶段 C：周期表补全与元素详情 / 离子（D34–D38，收口 `0.5.0`）

**阶段目标**：118 格完整周期表（含镧系 / 锕系两行）、元素详情、离子排布、配置缓存。

**阶段完成定义**：能点中 1–118 任意元素；选 O 看到完整静态属性与 `1s2 2s2 2p4`；Fe²⁺/Fe³⁺/O²⁻ 排布正确；热路径不再每帧重算。

### D34：118 格周期表布局

- **目标**：7 周期 + 镧系 / 锕系两行，能点中每一个元素。
- **涉及**：`src/ui/periodic_table.{h,cpp}`（D43 后由新 UI 接管外观，但布局逻辑保留/迁移）
- **做法**：
  1. 坐标由 `period/group/block` 推导，不写死 118 个坐标（阶段 E D47 起套新面板壳，阶段 P D52 叠加 GT 配色）：
     - 主表 18 列 × 7 行；s 区 group 1–2，p 区 13–18，d 区 3–12；
     - **f 区元素数据里 `group=3` 只是占位**：不能按 `(period, group)` 查；按 Z 范围单独摆：
       57–71 放底部第一行（第 3 列起 15 格），89–103 放第二行；
     - 第 6、7 周期第 3 格画占位按钮「57–71」「89–103」。
  2. 格子内容：Z（小字）+ 符号；底色按 `categoryOf()` 派生分类色；选中高亮。
  3. 命中检测用矩形包含，hover 显示名称；点击写 `atom.select(Z)`。
  4. 尺寸自适应：格子宽 = 可用宽 / 18；低于 20 px 时只显示符号、不显示 Z；窗口宽度不足时允许整体缩小或横向滚动。
- **验收**：
  - 118 个格子全部可点，点击 La(57)、Lu(71)、Ac(89)、Lr(103) 选中的 Z 正确。
  - 1280×720 下格子 ≥ 26 px、符号可读；800×600 下不重叠、不越界；640×480 不崩（允许只显示符号）。
  - `--dump-table` ASCII 表现新布局（主表 + 建议附 f 区两行；更新测试基线）。
- **预估**：1 天

### D35：元素详情面板

- **目标**：选中元素后显示全部静态属性与排布式。
- **涉及**：`src/ui/periodic_table.cpp`（信息区）
- **做法**：
  1. 显示：英文名、Z、周期 / 族 / 区、分类、电负性、共价半径、范德华半径、常见氧化态、排布式（`configText` ASCII）。
     中文名（`name_cn`）只保留在数据层，**不在 UI 渲染**（ImGui 默认字体无中文字形；D10 / D26）。
  2. 空值显示 `—`；不显示 `0` / `null` / `nan`。
  3. 排布式直接取 `ElectronConfigResult.configText`，面板不做字符串拼接。
  4. 离子按钮由 `common_oxidation_states` 生成（D5），标注「Common oxidation states (ionic schematic)」；
     选中电荷写 `atom.charge`（不另存 ionIndex）；有 `common_ions.radiusPm` 时额外显示半径。
  5. 保留原有「填 electron、shells、V/A/+/− 键位提示」信息；面板源码不出现 `nlohmann` / `json::`。
- **验收**：
  - 选 O：`Oxygen / Z=8 / period 2 / group 16 / p block / en 3.44 / cov 0.66 Å / vdw 1.52 Å / oxidation -2,-1 / 1s2 2s2 2p4`。
  - 选 He：电负性显示 `—`。
  - 选 Fe：氧化态按钮数量与 `common_oxidation_states` 一致；点击 Fe³⁺ 后详情排布 `3d5`、23 electrons。
- **预估**：0.5 天

### D36：离子的电子排布

- **目标**：`charge` 参数可用，离子排布与教科书一致。
- **涉及**：`src/chemistry/electron_config.cpp`、`src/app/atom_state.h`（改用 `chemistry::ElectronConfigResult`）、`src/ui/periodic_table.cpp`
- **做法**：
  1. 阳离子从最外层失电子（`n` 大先、同 `n` 时 `l` 大先）；阴离子按 Aufbau 续填。
  2. 失完外层后允许动内层（Fe³⁺ 失 4s² 后再失 1 个 3d）。
  3. 越界（失电子数 > 总电子、`|charge| > 8`）返回 invalid；UI / `AtomState::addCharge` 提示或夹紧，不改非法状态。
  4. 结果里 `meta` 不变，新增 `int charge` 字段（契约增字段，不改语义）。
  5. `AtomState` 的派生函数（`subshellsOf` 等）改为调用 `ElectronConfigEngine` 或 `computeElectronConfig`；
     保持 `AtomState` 只存 `z / charge / view` 与三个模型开关（D23 规则）。
- **验收**：
  - Fe²⁺：`…3d6`，24 电子；Fe³⁺：`…3d5`，23 电子；Cu²⁺：`…3d9`；Cr³⁺：`…3d3`；O²⁻：`1s2 2s2 2p6`，10 电子。
  - `Fe` 连按 9 次 `+`（charge 超过 8）得到 invalid 提示，不崩。
  - `--dump-shells Fe 2` / `--dump-levels Fe 3` 与上述一致。
- **预估**：1 天

### D37：配置缓存与性能

- **目标**：118 个元素的中性排布结果只算一次；热路径不分配、不拷贝。
- **涉及**：`src/chemistry/electron_config.{h,cpp}`、`src/app/cli.cpp`（`--dump-cache-stats`）
- **做法**：
  1. `ElectronConfigEngine` 内部 `cache_`（按 Z 下标预分配 119 个 `std::optional<ElectronConfigResult>`）；
     本轮只缓存 **charge=0**，离子走 `compute` 现算（不缓存，避免无限组合）。
  2. 提供返回 `const ElectronConfigResult*` 的 `getCachedByZ(z)`；`compute` 保留返回值版本兼容测试。
  3. 缓存构建完成后不再扩容，返回指针稳定（预分配 / `reserve` + 断言容量）。
  4. 加调试计数：`--dump-cache-stats` 显示 misses / hits（可先算一遍 118 再打印）。
- **验收**：
  - 连续 100 次遍历 118 元素：`hits` 增加、`misses == 118`；返回指针在同一地址。
  - 周期表 / 能级图每帧只取引用，不触发 `compute` 的 vector 拷贝（可加计数或在代码里断言）。
  - 800×600 下周期表帧耗时 < 2 ms（用已有帧时间显示粗测或日志）。
- **预估**：0.5 天

### D38：阶段 C 收口（`v0.5.0`）

- **目标**：回归、文档、发版。
- **涉及**：devlog 分支 `principles/day34-38-周期表补全.md`（阶段总览）与逐日原理、`docs/data-sources.md`、README 建议（不直接覆盖）
- **做法**：
  1. 四个面板回归（周期表 / 能级图 / 轨道 / 电子云）；118 周期表、O 详情、Cr 能级图按预期结果写进文档，由用户自查（不自动截图）。
  2. 回归全部既有 `--dump*` 命令；补 `docs/data-sources.md` 出处与不确定性说明。
  3. 写 devlog 分支阶段总览 `principles/day34-38-周期表补全.md` + 5 天原理 `principles/day34-*.md` ~ `day38-*.md`；`releasenotes/day34-*.md` ~ `day38-*.md` 的 D34–D38 回填 `version: 0.5.0`；`CMakeLists` 升 `0.5.0`。
- **验收**：
  - `ctest` 全绿；118 周期表无重叠（800×600 与 1280×720 预期结果已写明）；
  - CI 两平台绿；版本 `0.5.0`；`main.cpp` 不增长（≤ 246 行）。
- **预估**：0.5 天

---

## 阶段 D：能级图与轨道面板接入新引擎（D39–D42，收口 `0.6.0`）

**阶段目标**：删除能级图自己的电子填充 / 洪特逻辑，轨道面板的可选亚层来自引擎；所有元素都能画。

**阶段完成定义**：Fe / Cr / U 的能级图箭头与排布式一致，能级图可滚动；轨道下拉随元素与电荷变化；代码中只有一份洪特实现。

### D39：能级图读取 `OrbitalState`

- **目标**：删掉能级图自己的填充逻辑，箭头来自引擎。
- **涉及**：`src/ui/energy_diagram.{h,cpp}`
- **做法**：
  1. 删除 `splitElectrons()` 与 `LevelRow::paired / single` 的计算逻辑；`grep -n "splitElectrons\|paired\|single" src/ui/energy_diagram.cpp` 确认无第二份洪特实现。
  2. `LevelRow` 改为持有 `chemistry::SubshellResult`（或它的引用/索引）；每个 `OrbitalState` 画一个方框：
     `spinUp` 画 ↑，`spinDown` 画 ↓，两个都有画 ↑↓；`ml` 顺序与引擎一致。
  3. 亚层电子数标签取 `subshell.electrons`；方框数 = `orbitals.size()`（s1/p3/d5/f7）。
  4. D26 的虚拟目标行（`excitationTargets`）与跃迁箭头保留，类型换到 `chemistry::`。
  5. `--dump-levels` ASCII 输出改为读引擎（行顺序 / 电子数 / 箭头不变）。
- **验收**：
  - Fe：3d 行 5 个框 `↑↓ ↑ ↑ ↑ ↑`，4s 行 `↑↓`；Cr：3d 五个 `↑`，4s 一个 `↑`。
  - 面板代码不再包含任何电子计数 / 配对算法；`--dump-levels Cr` 与 D31 的排布一致。
- **预估**：0.5 天

### D40：能级图支持全部元素与能级交错

- **目标**：118 个元素都能画，4s 在 3d 下方，f 区可滚动。
- **涉及**：`src/ui/energy_diagram.cpp`
- **做法**：
  1. 能级纵向位置按 `rank` 递增；4s（rank 5）在 3d（rank 6）下方。
  2. 内容高度随亚层数增长，窗口内加滚动条（`ImGui::BeginChild` + `ScrollToRect`），默认滚到最高占据亚层附近。
  3. 4f 与 5d、5f 与 6d 的交错同样按 rank 呈现。
- **验收**：
  - U(92)：可滚动看到 1s 到 7s/5f/6d/7p 中有电子的那些；5f 在 6d 下方。
  - 800×600 下可滚、不截断最高能级；切换元素后滚动位置自动落到当前 HOMO。
  - `--dump-levels U` 行顺序符合 rank。
- **预估**：1 天

### D41：轨道选择列表由引擎生成

- **目标**：轨道面板的可选亚层来自 `subshells`，与能级图同一份数据。
- **涉及**：`src/ui/orbital_panel.{h,cpp}`、`src/ui/cloud_panel.cpp`（若需要）、`src/ui/control_panel.cpp`（调用方传 engine/结果）、`src/orbital/shape.*`（f 轨道是否新增另议，先仅列出已支持的形状）
- **做法**：
  1. 下拉项 = 有电子的亚层（`result.subshells`）；默认只列价层（最大 n 的亚层 + 部分填充的 d/f），提供「All subshells」开关。
  2. 每项显示 `3d (6 e-)` 这样的标签。
  3. **不把 `(n,l)` 放进 `AtomState`**（D11）：在 `ui::OrbitalState` 增 `selectedN / selectedL`（或新增 `ui::SubshellSelection`），
     切换元素 / 电荷时校验该亚层是否仍存在，不存在则回退到价层第一个。
  4. 渲染层只收 `SubshellResult` 或其索引，不读 JSON。形状选择器仍只支持 ShapeKind 既有 9 种（s/p/d）；
     选到 f 时提示「f shape not implemented yet」（f 形状不在本轮，写进已知限制）。
- **验收**：
  - Fe 默认显示 3d / 4s；打开 All 可见 1s…4s。
  - Cr 价层显示 `3d (5 e-)` 与 `4s (1 e-)`。
  - 先选 Fe 的 3d 再切到 H：不崩，自动回退到 1s 或价层。
  - `--dump-orbital` 行为不变（9 种形状回归）。
- **预估**：1 天

### D42：阶段 D 收口（`v0.6.0`）

- **目标**：全链路走通、清理、文档、发版，然后交给 UI 重做。
- **做法**：
  1. 全流程验收（预期结果写文档，由用户自查）：周期表点 U → 详情 → 能级图 → 轨道 → 2D/3D → 离子切换。
  2. `grep` 清理（见 [generalplan.md](generalplan.md)「迁移与清理清单」）：`chemistry` 外无排布式字符串拼接、UI 无 JSON 解析、无旧 element 引用、无第二份洪特实现。
  3. 写 devlog 分支阶段总览 `principles/day39-42-能级图与轨道接入.md` + 逐日原理 `principles/day39-*.md` ~ `day42-*.md`；`releasenotes/day39-*.md` ~ `day42-*.md` 的 D39–D42 回填 `version: 0.6.0`；`CMakeLists` 升 `0.6.0`。
  4. 更新 `devlog/milestone.md` 进度快照与 `AGENTS.md` 的当前进度。
- **验收**：
  - `ctest` 全绿；118 元素遍历通过；CI 两平台绿；版本 `0.6.0`；
  - 下一步进入 **阶段 E：Vim 式 Shell（D43–D49）**。
- **预估**：0.5 天

---

## 阶段 E：Vim 式 Shell（D43–D49，收口 `1.0.0`）

> **进度（2026-12-26）**：D43–D45 完成。D43：`ui/theme.*` + `ui/shell.*`，底部 32 px 状态栏 + 30 px 命令行，背景 `#0D1118`，`main.cpp` 230 行（预览 tag `v0.7.0-alpha1` 已由用户打，`f5851d8`）。D44：启动页 `ui/startup.*` + `ui/molecules_panel.*` + `ShellMode`/`ShellState`（默认 Startup）+ 最小 Command 态（`;` 进 / `Esc` 回）+ 前景 DrawList，无参数进启动页、带文件进 Normal，`main.cpp` 239 行（预览 tag `v0.7.0-alpha2` 已由用户打，`eca04c4`）。D45：模式状态机 `app/mode.*`（`Mode{Startup,Normal,Command,Edit}` + `decideEsc` 7 级优先级）、命令解析与单一命令表 `app/command.*` + `command_table.cpp`（27 条命令、缩写 / 唯一前缀 / 双引号 / 报错 `E:`）、Command 命令行输入框 `ui/command_line.*`（候选补全 Tab/Shift+Tab、Up/Down 历史、Ctrl+U/W、块光标）、动作落地 `ui/shell_actions.*`、启动页菜单复用命令表、旧面板接回绘制；`Esc` 不再退出程序（`:q` 退出）；`MV_VERSION_SUFFIX "-alpha3"`（`--version` → `v0.7.0-alpha3`，预览 tag 待用户打）。D43–D45 发布说明均填 `version: 0.7.0`，故 `v0.7.0-alpha3` Release 正文含 D43 + D44 + D45 三节。阶段 E 收口日 D49 仍升 `1.0.0` 并清空后缀；下一开发日 **D46**（参数补全、Output 浮层与 `:dump*`）。

> 2026-12-25 按 [atomotheca-ui-plans/vim-ui/plan-vim-ui.md](atomotheca-ui-plans/vim-ui/plan-vim-ui.md) 替换原「App Shell（顶栏 + 侧栏）」方案；
> 视觉稿见 [atomotheca-ui-plans/vim-ui/mockups/](atomotheca-ui-plans/vim-ui/mockups/)（`01-startup.png` ~ `07-output.png`，静态设计稿，不是程序截图）。
> 完整命令表、键位表、接口草案、风险与手工验收见计划原文；本文件只列每日交付与验收摘要。

**阶段目标**：无顶栏、无侧栏；3D 视口占满窗口，底部只有两行（32 px 状态栏 + 30 px 命令行）；启动页（`~` 列 + 大标题 + 5 项菜单）、模式状态机（Startup / Normal / Command / Edit 骨架）、`:` 命令解析 / 补全 / 历史、Panels & Views 选择器（`Esc`）、Output 浮层与 `:dump*`、现有面板套统一壳并默认关闭、Vim 键位（`hjkl` 旋转等）、Help、基础 `:set`、三档响应式（1440×900 / 800×600 / 640×480）。

**约束**：
- 不换技术栈：仍是 Dear ImGui `v1.90.9` 非 docking 分支；**不引入 docking 分支 / 新第三方库 / 中文字体包**；布局靠 `io.DisplaySize` + 自算矩形 / child window。
- UI 文案保持英文 ASCII（D10 / D26）；`name_cn` 不进 UI；`:dump*` 用英文标签，`--dump*` CLI 保持中文且逐字回归。
- 字体按 Vim 计划 Q2（默认 JetBrains Mono 单文件，OFL；备选 ImGui 内置 ProggyClean，待确认）。
- 所有位置每帧由窗口尺寸推导，不写死 1100×700 坐标；`main.cpp` ≤ 220 行；`grep glad` 恰好 3 行。
- **行为变更（有意）**：Normal 下 `Esc` 不再退出程序——逐层取消选中 / 关闭浮层 / 未命中时打开选择器；退出改用 `:q` / `:qa`；`/` 改打开选择器并聚焦过滤框，原 `/` 帮助迁到 `?`。
- **旧快捷键全部保留**：`Tab`（Control Panel）、`P`（周期表）、`L`（能级图）、`O`（轨道）、`C`（电子云）、`A`（3D 原子模型）、`V`（2D 视图）、`I`（NaCl）、`N` / `E`（核 / 壳层）、`+/-`（电荷）、`Space`（球棍/填充）、`Ctrl+O`（打开文件），面板默认关闭但快捷键直达。
- **功能保全清单**（D43–D49 每项都要可达）：示例分子下拉 / 打开文件（桌面）/ 拖拽、球棍与空间填充、ballScale / vdwScale、自动旋转、光照（环境 / 高光 / 镜面 / 填充）、背景色、标签开关；周期表 118 格 + 元素详情 + 氧化态 / 离子按钮；能级图（含 D26 点击激发）；轨道形状与透明度；电子云控件；3D 原子模型（`A / N / E`）；2D 玻尔视图（`V`）；晶体（`I`）/ repeat / 离子半径；`+/-` 电荷、`?` 帮助、状态消息（成功绿 / 失败红）。
- **模式**：只有 `Startup` / `Normal` / `Command` / `Edit` 四个（`Edit` 在 E 阶段仅骨架与只读占位，完整编辑属阶段 G）；浮层不是模式，是叠层。
- **`Esc` 优先级**（高 → 低，命中即停）：
  1. Command 输入中 → 取消输入回上一模式；
  2. 选择器 / Output / Help 浮层打开 → 关闭最上层浮层；
  3. 有面板浮层打开 → 关闭最上层面板；
  4. 有原子选中 → 取消选中；
  5. Edit 模式 → 回 Normal；
  6. Normal → 打开 Panels & Views 选择器；
  7. Startup → 无操作。
- 键鼠路由：`WantCaptureKeyboard` / `WantCaptureMouse` 为真时不触发 `hjkl` / 拾取 / 旋转；命令输入期间字母只进缓冲。

### D43：主题、Shell 骨架与底部两行（完成）

- **目标**：Normal 画面变成「3D 视口 + 状态栏 + 命令行」，无顶栏、无侧栏、无面板。
- **涉及**：新增 `src/ui/theme.{h,cpp}`、`src/ui/shell.{h,cpp}`；改 `src/main.cpp`、`src/app/app_state.h`。
- **做法**：
  1. `theme`：集中色板（深色底 `#0D1118`→`#090C11` 渐变、面板底 `rgba(16,21,29,0.955)`、标题栏 `#1B2533`、边框 `#2D3A4B`、文字 `#DBE5F0` / `#9FB0C5` / `#6B7C91`、强调青 `#5FD3C0` / 琥珀 `#F2A65A` / 红 `#E06C75` / 绿 `#98C379` / 蓝 `#62A9FF`；模式块 Normal `#2D5F8F` / Command `#8A6420` / Edit `#2C6B45` / Startup `#3C4D63`）、间距与字号常量；一处 `applyTheme()` 写 ImGui style（方角、细边框）。
  2. `shell`：唯一 `Begin` 的无边框全屏壳窗口（或固定定位覆盖层）；`ImDrawList` 画底部 32 px 状态栏（模式块 + 上下文 + 右侧 `3D/2D`、缩放百分比、`1,1` 占位）与 30 px 命令行；3D 视口仍全屏；模式先固定 `Normal`。
  3. `main.cpp` 只调 `ui::shell::drawShell(...)`；状态放 `app_state.h` 的 `ShellState`（不复制已有字段）。
- **验收**：
  - 启动后画面与 `02-normal.png` 一致（无任何面板）；状态栏显示文件名 / 原子数 / 键数；1440×900 与 800×600 都不遮挡 3D；`main.cpp` 行数不增（≤ 246，目标 ≤ 220）。
  - 鼠标拖拽旋转 / 滚轮缩放 / 点击拾取仍正常；构建 0 告警。
- **预估**：1 天

### D44：启动页与 Startup 模式（完成）

- **目标**：无文件参数启动时显示 `01-startup.png`；5 项菜单可用。
- **涉及**：新增 `src/ui/startup.{h,cpp}`、`src/ui/molecules_panel.{h,cpp}`；改 `shell`、`main.cpp`（参数判断）。
- **做法**：
  1. 启动页：左侧 `~` 列（`x = 44`，`y = 58` 起每 36 px 一个，颜色 `#334154`，行数随高度 `floor((H-140)/36)` 减少）；居中大标题 `ATOMOTHECA`（字号 `clamp(H*0.115, 48, 104)`）、副标题、版本 / 许可证行（`v1.0.0 · MIT License · C++17 / OpenGL 3.3`）、5 项菜单（Periodic table / Molecules / Ionic crystals / Settings / Help，行高 46，宽 `min(660, W-80)`，窄屏 < 900 隐藏描述列）、底部键位提示。
  2. 交互：`j/k` 移动、`Enter` 打开、`1–5` 直达、鼠标悬停/点击；`:` 直接进 Command；启动页 `Esc` 无操作。
  3. 菜单目标：Periodic table → 打开周期表并进 Normal；Molecules → 打开 Molecules 面板（示例列表 + `Open .mol / .pdb` + `New molecule` 占位到 F）；Ionic crystals → 现有 NaCl；Settings / Help → 占位（D48 完成）。
  4. 无参数启动显示启动页；命令行带文件参数（`molecule_viewer assets/benzene.mol`）或拖拽文件直接进 Normal；`:startup` / `:home` 返回启动页；此时背景为空深色视口，不加载默认分子（避免闪烁）。
- **验收**：
  - 无参数启动显示启动页；`Enter` 第一项打开周期表并进入 Normal；`:startup` 能返回；带文件参数启动不显示启动页；640×480 不溢出。
  - Molecules 面板可加载示例；`New molecule` 提示阶段 G（不指向死链）。
- **预估**：1 天
- **完成记录（2026-12-26）**：完成启动页（`ui/startup.*`，32 / 290 行）、Molecules 浮层（`ui/molecules_panel.*`，24 / 131 行）、`ShellMode` + `ShellState{mode=Startup, startupIndex, commandReturn}` + `g_molecules`、前景 DrawList 底部两行、最小 Command 态（Normal `;` 进 / `Esc` 回，尚无输入框）、`cli` 默认路径清空与帮助文案、`main.cpp` 239 行。菜单动作：周期表 / Molecules / Ionic crystals 进 Normal 并打开对应内容；Settings / Help 以状态消息占位（`Settings panel is not available yet` / `Help panel is not available yet`；`:set` 未做）。**`:startup` / `:home` 与 `:` 命令解析不在本日实现（依赖 D45 命令表），故「`:startup` 能返回」验收项顺延到 D45**；启动页 `Esc` 无操作（由 `WantCaptureKeyboard` 挡住旧关窗逻辑）。`MV_VERSION_SUFFIX` 改 `"-alpha2"`（`--version` → `v0.7.0-alpha2`，预览 tag 待用户打）；周期表默认 `visible = false`。构建 0 warning、ctest 3/3、30 条 `--dump*` 逐字回归一致、`--dump-cache-stats` exit 0、glad 3 行、ASCII 0；GUI 预期见 devlog `principles/day44-启动页与Startup模式.md` §10。

### D45：模式状态机、命令解析与命令表（第一批）

- **目标**：`:` 能输入并执行命令；错误有提示；`Esc` 按优先级工作。
- **涉及**：新增 `src/app/mode.{h,cpp}`、`src/app/command.{h,cpp}`、`src/app/command_table.cpp`、`src/ui/command_line.*`（或并入 `shell`）、`tests/test_command.cpp`、`tests/test_mode.cpp`；改 `src/app/input.cpp`、`app_state.h`。
- **做法**：
  1. `Mode { Startup, Normal, Command, Edit }`；`decideEsc(state)` 纯函数；模式转移表（见阶段约束与 `Esc` 优先级）；`app/mode.*` 不 include ImGui / glad / GLFW。
  2. 命令解析：前导 `:` 可省；命令名大小写不敏感；参数空白分割、双引号含空格；先查显式缩写（`o` / `p` / `t` / `lv` / `orb` / `cl` / `cr` / `ch` / `el` / `clo` 等），再查唯一前缀；歧义报 `E: ambiguous command: pa (panel, panels)`；未知报 `E: unknown command: foo`；`!` 后缀（`:q!` / `:w!`）先接受、E 阶段忽略。
  3. 第一批命令：`:open` / `:o`、`:reload`、`:startup` / `:home`、`:q`、`:qa`、`:version`、`:help` / `:h`、`:panel` / `:p`、`:panels`、`:close` / `:clo`、`:view 3d|2d`、`:model ball|space`、`:labels all|selected|off`、`:rotate [on|off]`、`:charge` / `:ch`、`:element` / `:el`、`:table` / `:t`、`:levels` / `:lv`、`:orbital` / `:orb`、`:cloud` / `:cl`、`:crystal` / `:cr`。
  4. `CommandSpec` 单一表（name / abbrev / args / desc / category / stage / handler）+ `CommandResult { ok, message, output, action }`；`ui/shell` 执行 `CommandAction`（OpenFile / OpenPanel / SetCharge / SetView / SetModel / SetOption / Output ...）。
  5. 命令补全（命令名）+ `Up/Down` 历史（最近 100 条，进程内不落盘），`Tab` / `Shift+Tab` 循环、`Esc` 关补全不退出 Command；`Ctrl+U` 清空、`Ctrl+W` 删词。
  6. `app/input.cpp` 路由：Command 模式下字母只进输入缓冲；`Esc` 交 `mode::decideEsc`；`hjkl` 不触发相机。
- **验收**：
  - `:charge +1` 改变电荷并回显；`:open assets/water.mol` 加载；`:foo` 显示 `E: unknown command: foo`；`:pa` 报歧义并列候选；`:edit` 返回 `E: editor is available in stage G`（或阶段 G 占位）。
  - `test_command`、`test_mode` 全绿；命令输入时按 `h` 不旋转相机；`Esc` 优先级符合状态机。
- **预估**：1 天
- **完成记录（2026-12-26）**：新增 `app/mode.{h,cpp}`（60 / 49 行：`Mode{Startup,Normal,Command,Edit}`、`EscAction` 7 档、`DecideEsc` 优先级 Command→CloseCompletion/CancelCommand、overlay→CloseOverlay、panel→ClosePanel、selection→ClearSelection、Edit→ExitEdit、Normal→OpenSwitcher、Startup→None、`modeName`）；新增 `app/command.{h,cpp}`（122 / 352 行：`CommandCategory`/`Stage`/`ActionKind`/`CommandAction`/`CommandResult`/`CommandSpec`/`CommandHandler` + `CommandRegistry::{specs,execute,complete,helpText}`；`parseLine` 前导 `:` 可省、末尾 `!` 接受、双引号含空格与 `\"`/`\\`、未闭合 `E: unterminated quote`；`resolveCommand` 完整名 → 显式缩写 → 唯一前缀，歧义 `E: ambiguous command: <x> (a, b)`、未知 `E: unknown command: <x>`；`:e <file>!` 映射 `reload`；`complete` 返回命令名 / 缩写前缀去重）；新增 `app/command_table.cpp`（445 行，27 条命令：`open/reload/startup/q/qa/version/help/panel/panels/close/only/view/model/labels/rotate/charge/element/table/levels/orbital/cloud/crystal/molecules/settings/set/edit/write`，`help` / `panels` / `settings` / `set` / `edit` / `write` 为后续日或阶段 G 的 `E:` 占位，`panel` 合法值 `control/periodic/levels/orbital/cloud/molecules`，`orbital` 9 种形状，`cloud` 复用 `parseOrbitalSpec`，`crystal` 查库，`charge` 解析 `±n`/`0` 并限 `|value|≤1000`，参数数目检查 `argument required` / `too many arguments`）；新增 `ui/command_line.{h,cpp}`（51 / 326 行：`CommandLineState` 与 `handleCommandLineInput`、历史 100 条进程内不落盘相邻去重、Tab 无候选补全（唯一候选直接填入）/有候选循环（Shift+Tab 反向）、Up/Down 含 draft、Ctrl+U 清空、Ctrl+W 删词、Backspace 连发、`io.InputQueueCharacters` 取 ASCII 32..126；`drawCommandInput` 琥珀 `:` + 尾随裁切 + 1 s 周期块光标 + 最多 8 行候选弹窗）；新增 `ui/shell_actions.{h,cpp}`（39 / 417 行：`panelOrder` 栈 + `visibilityOf` 映射 4 面板（`orbital`/`cloud` → `control`，`levels` 带元素时先 `g_atom.select`）、`openPanel/togglePanel/closeTopPanel/closeOtherPanels/anyPanelOpen/syncPanelOrder`、`applyCommandAction` 落 OpenFile/OpenDialog/Reload/GoStartup/Quit/OpenPanel/CloseTop/CloseOthers/ShowSwitcher/SetCharge/SelectElement/SetView/SetModel/SetLabels/SetRotate/SetOrbital/SetCloud/SetCrystal，其余 `E: action is not available yet`）；重写 `ui/shell.{h,cpp}`（24 / 508 行：`ShellMode` 换 `app::Mode`，`drawStatusBar` 两行 / `drawCommandRow` 状态消息优先，`handleNormalKeys` 以 `WantCaptureKeyboard` + `IsKeyPressed` 复刻旧快捷键（`;` 进 Command、Space、Tab Control、P 周期表、L 能级、O/C 两组可见性、V 3D/2D、A 原子模型、I 离子、N/E 电子、`=`/`-` 电荷）、`handleCommandMode`（`WantCaptureKeyboard/Mouse`）接输入框、Submit 解析/动作/回显、`Esc` 用 `decideEsc`（`:q` 才退出）、`drawShell` 非 Startup 时接回 `drawControlPanel` / `drawPeriodicTable` / `drawEnergyDiagram` / `drawAtomView2D` / `drawMoleculesPanel`；`app_state.h`（269 行）`using ShellMode = app::Mode` + `UiState::showPanel=false`；`main.cpp` 239 行；`tests/test_mode.cpp`（104 行，18 checks）与 `tests/test_command.cpp`（451 行，675 checks）挂 CTest。行为变化：Normal `Esc` 不再关窗（无选择无面板 → 打开切换器占位，退出统一 `:q`）；启动页 Settings / Help 文案改为 `E: ... is available from day 48`。`MV_VERSION_SUFFIX` 改 `"-alpha3"`（`--version` → `v0.7.0-alpha3`，预览 tag 待用户打）。known debt：`shell.cpp` 508 > 420、`command.cpp` 352 > 300、`command_table.cpp` 445 > 260，D46/D47 拆分整理。构建 0 warning、ctest 5/5（6457 + 48 + 28170 + 675 + 18）、30 条 `--dump*` 逐字回归 30/30、`--dump-cache-stats` exit 0、glad 3 行、ASCII 0；GUI 预期见 devlog `principles/day45-模式状态机与命令表.md` §10。

### D46：参数补全、Output 浮层与 `:dump*`

- **目标**：README 的 5 个 `--dump*` 在 UI 里可用；长输出有地方看。
- **涉及**：改 `src/app/cli.{h,cpp}`（`Lang` + 字符串化 `formatElement/Table/Levels/Orbital/Cloud/Crystal`）；新增 `src/ui/output_view.{h,cpp}`；改 `app/command.*`（参数补全）；`tests/test_command.cpp` 增用例。
- **做法**：
  1. `app/cli` 抽 6 个格式化函数返回 `std::string`（支持 `Lang::Zh` / `Lang::En`）；`--dump*` 继续用 `Lang::Zh`，输出逐字不变；`:dump*` 用 `Lang::En`（英文标签，数值同源，避免中文字形缺失）。
  2. 命令：`:dump <sym|Z>`、`:dump-table`、`:dump-levels <sym>`、`:dump-orbital [shape]`、`:dump-cloud [n orbital]`、`:dump-crystal [name]`；长文本 → Output 浮层（`min(780, W-32) × min(560, H-140)`，等宽可滚动，`Esc` / `×` 关闭）。
  3. 参数补全：元素（`elements.json` 符号，大小写不敏感补成标准写法）、9 种形状、`n`+`s/p/d`、面板名、晶体名、文件路径（CWD + `assets/`，仅 `.mol` / `.pdb`）、`:set` 键与值；弹出最多 8 行，可滚动。
  4. 短消息仍走命令行行（≤ 1 行，3 秒后恢复提示，成功绿 / 失败红）；补全函数 `complete(line)` 为纯函数可单测。
- **验收**：
  - `:dump O` 输出含 `1s2 2s2 2p4`、`shells 2, 6`；`:dump-levels Fe` 与 `--dump-levels Fe` 数值一致（标签英文）。
  - `--dump*` 与 D42 基线逐字相同（脚本比对 30 条命令）；`:open benz<Tab>` 补全到 `assets/benzene.mol`；Output 可滚动、`Esc` 关闭。
- **预估**：1 天

### D47：面板注册表、`Esc` 选择器与现有面板套壳

- **目标**：面板全部默认关闭，`Esc` / `:panel` / 快捷键都能呼出；画面与 `04`、`05` 一致。
- **涉及**：新增 `src/ui/panel_registry.{h,cpp}`、`src/ui/panel_switcher.{h,cpp}`；改 `ui/control_panel.*`（拆段）、`periodic_table.*`、`energy_diagram.*`、`orbital_panel.*`、`cloud_panel.*`、`atom_view_2d.*`、`shell`。
- **做法**：
  1. `PanelSpec` 注册表（9 个：Control Panel / Periodic Table / Energy Levels / Orbital Shape / Electron Cloud / Molecules / Settings / Help / Editor 占位；3 个 View 项：Atom model 3D、Atom view 2D、Ionic crystal）；`id / name / title / shortcut / defaultPos / defaultSize / draw / kind`；`ShellState` 持每个面板 `open / pos / focused` 与 `zOrder` 栈；**默认全部关闭**；单实例，再开 = 置顶。
  2. 选择器（`04-panel-switcher.png`）：Normal + `Esc`（无浮层无选中）打开；`/` 打开并聚焦过滤框；9 项列表 + 快捷键列 + 描述；`1–9`、`j/k`、`Enter`、点击；过滤匹配名称 / 描述；底部提示 `1-9 open · j/k move · Enter open · Esc close · or type :panel <name>`；遮罩变暗但分子隐约可见。
  3. 现有面板套统一面板壳（标题栏 `30 px` + `×`、可拖动、主题色、默认关闭）：`control_panel` 拆成 **Control Panel**（MOLECULE / DISPLAY / ATOM MODEL / IONIC CRYSTAL）、**Orbital Shape**、**Electron Cloud** 三个面板（内容与控件 ID 不变）；周期表 / 能级图 / 2D 视图同壳；初始位置按计划 §5.2（1440×900 基准：Control 292 @ (30,54)、Periodic 548 @ 右上 (W−578,54)、Energy Levels 292 @ (30,492)、Orbital/Cloud 300 @ 左侧互斥占位、Settings 420 居中、Help 560 居中）；位置随窗口 clamp。
  4. 旧快捷键 `Tab P L O C A V I ?` 直达开关；`?` 打开 Help（D48）；面板上的鼠标不穿透（点击面板不旋转相机 / 不拾取）；`Esc` 逐层关闭。
- **验收**：
  - 启动后无面板；`Esc` 选择器 9 项；`1` 打开 Control Panel；`P` / `L` 打开周期表 / 能级图；三面板同开与 `05-panels.png` 一致（不重叠）；点击面板不转相机；`Esc` 逐层关闭。
  - 800×600 / 640×480 下不越界（一次只显示一个浮层或 clamp 宽度）；原面板控件功能全部仍可操作。
- **预估**：1 天

### D48：Vim 键位、Help、`:set` 与响应式

- **目标**：`hjkl` 旋转、`gg` / `G`、Help 由命令表生成、`:set` 可用、三档窗口不破。
- **涉及**：新增 `src/app/keymap.{h,cpp}`、`src/ui/help_panel.{h,cpp}`、`src/ui/settings_panel.{h,cpp}`；改 `src/app/input.cpp`、`ui/shell.*`、`ui/startup.*`。
- **做法**：
  1. `keymap::normal(key, state) -> Action`：`h/l` 水平旋转 ±5°、`j/k` 俯仰 ±5°（Shift ±15°）；`gg` 两次（500 ms 内）重置视角；`G` 适配视图；`?` Help；`:` Command；`/` 选择器；其余旧快捷键不动；Normal 下无面板聚焦时 `hjkl` 才旋转。
  2. Help 浮层由 `CommandSpec` 表生成分类列表 + 键位表 + 行为变更（`Esc` / `:q` / `/` / `?`）；`:help <topic>` 显示单条详情；命令行 `--help` 输出保持原样。
  3. `:set` 列表 / `:set key=value`：`theme`（`dark` 预留）、`model`、`labels`、`rotate`、`background` `#rrggbb`、`ambient`、`specular`、`shininess`、`fill`、`radius`（映射现有 `AppState` 字段，不新增状态）；Settings 面板为图形版（主题 / 模型 / 标签 / 旋转 / 背景 / 光照滑条），与 `:set` 双向同步；`:colorscheme default` 占位。
  4. 响应式三档：宽 ≥ 1100 完整；800–1100 隐藏次要信息 / 描述列；< 800（640×480）启动页菜单全宽、`~` 列只留 8 行、命令行提示缩短为 `: commands · Esc panels`，一次只显示一个面板；HiDPI 沿用 `DisplayFramebufferScale` 检查自绘矩形。
- **验收**：
  - Normal 下 `hjkl` 每次 5°（Shift 15°）；Command 输入时 `hjkl` 只进文本；`:help` 分类条目数与 `specs()` 一致；`:set labels=off` 立即隐藏标签；`:set model=space` 与面板复选框同步。
  - 1440×900 / 800×600 / 640×480 下启动页、选择器、面板不溢出；`--dump*` 回归通过。
- **预估**：1 天

### D49：阶段 E 收口（`v1.0.0`）

- **目标**：清掉旧窗口 Begin/End 残骸，统一状态与入口，回归、文档、发版；**不解冻 Web**（Web 属阶段 I）。
- **涉及**：`main.cpp`、`CMakeLists.txt`（版本 `1.0.0`）、`devlog`（`principles/`、`releasenotes/`、`README`）、`milestone.md`、`AGENTS.md`。
- **做法**：
  1. 删除不再使用的旧面板 `Begin/End` 残骸与重复状态；确认只有一份 `ShellState` + 既有状态（`AtomState` / `UiState` / 各面板状态）；`app/command` / `mode` / `keymap` 不 include ImGui / glad / GLFW。
  2. `main.cpp` 只调 `ui::shell::drawShell(...)`，≤ 220 行；glad include 恰好 3 行；ASCII 扫描 0；构建 0 告警。
  3. 功能保全清单逐项过；7 张视觉稿对应画面写「预期结果」进原理文档由用户自查（不自动截图）；30 条 `--dump*` 回归逐字一致；`ctest` 5 组全绿（`element_data` / `crystal_data` / `chemistry_data` / `command` / `mode`）。
  4. 写 devlog 分支阶段总览 `principles/day43-49-Vim式UI.md` + 逐日原理 `principles/day43-*.md` ~ `day49-*.md`；`releasenotes/day43-*.md` ~ `day49-*.md` 回填 `version: 1.0.0`；`CMakeLists` 升 `1.0.0`；README / `AGENTS.md` / `milestone.md` 同步。
- **验收**：
  - 7 张视觉稿逐张人工核对（启动页 / Normal / Command / 选择器 / 三面板 / Edit 骨架 / Output）；
  - `esc` 优先级、旧快捷键、命令补全/历史、`:dump*` 英文输出与 `--dump*` 中文回归通过；版本 `1.0.0`，CI 两平台绿；用户打 tag `v1.0.0`。
- **预估**：1 天

---

## 阶段 F：原子浏览增强（D50–D56，收口 `1.1.0`）

> 2026-12-25 用户新增：插在阶段 E（Vim 式 Shell）与阶段 P（GT 周期表）之间；版本线沿用 1.x（E 收口 `1.0.0`（UI 完成即 1.0）→ F 收口 **`1.1.0`**）。
> 三条主线：**3D 核外电子运动**（`:anim` / `:set electronanim` / `animspeed`）、**能层间距缩放与聚焦浏览**
> （`:set shellgap` / `:shellscale` / `:shell`）、**2D 原子结构示意图改为课本式**（核圆 `+Z` + 右侧同心弧线 + 层电子数）。
> 依赖阶段 E 的 `ShellState` / `CommandSpec` / `PanelSpec` / 主题模块；不改变 `AtomState` 只存 `z / charge / view / showAtom3D` 的 D23 / D11 约定。

**阶段目标**：3D 原子模型核外电子持续运动（可暂停、速度可调，内层快于外层，确定性相位）；
能层距离可整体缩放并逐层调节，可聚焦某层（隐藏 / 淡化内层）以便看清 18 / 32 电子的外层；
2D 原子结构示意图与教材一致（核圆内 `+Z`，右侧同心弧线间标注每层电子数，支持 1–7 层与离子，保留 D26 跃迁高亮）。

**阶段完成定义**：Fe / U 的 3D 电子明显运动且可暂停 / 调速；默认参数下既有 `--dump-atom3d` 逐字不变；
调层距 / 逐层缩放 / 聚焦外层不越界且可复原；O、O²⁻、Fe³⁺、U 的 2D 示意图与 `--dump-schematic` 一致；
640×480 / 800×600 / 1440×900 不溢出；`ctest` 6 组全绿（新增 `atom_view`）；版本 `1.1.0`。

**约束**：
- `AtomState` 仍只放 `z / charge / view / showAtom3D`；新的视图选项放 `app::AtomViewOptions g_atomView`（`app_state.h`，不碰 GL），不进 `AtomState`。
- 新纯逻辑不 include glad / ImGui：`scene/atom_motion.{h,cpp}`（层半径公式、电子轨道位姿）、`ui/schematic_layout.{h,cpp}`（2D 示意几何，只含纯数学 POD）；`renderer` 只消费它们的结果。
- 默认参数逐字复现现状：`shellGapScale = 1.0` 且 `shellGaps[2..7] = 1.0` 时层半径与 D24 等距公式完全一致；`--dump-atom3d` 既有输出逐字不变。
- 动画只在 3D 原子模型可见（`showAtom3D` 且 `view == Atom3D`，未被晶体 / 其它模式遮挡）时推进与上传；**不重建 VAO / 球网格、不改着色器**，只更新电子实例（≤ 118 个，约 4 KB/帧），无每帧堆分配。
- 2D 示意图不画电子点、不加随机数；几何完全由 `(Z, charge, 层数, 画布尺寸)` 决定；默认 `schematic=paper`（白底黑线课本卡片，接近参考截图），可 `:set schematic=theme` 切回深色主题色。
- 字体 / 语言沿用 U6：UI 文案英文 ASCII；数字与 `+8` 用数字字形；`name_cn` 不进 UI。
- 新增命令登记进阶段 E 的 `CommandSpec` 单一表并自动进 `:help`；`:set` 新键进帮助 / `Settings` 面板；既有 30 条 `--dump*` 回归不变。
- 不依赖 Web / 触控；窗口尺寸全部由 `io.DisplaySize` 与画布矩形推导，不写死 1100×700 坐标。

### D50：F1 视图状态、能层半径公式与电子轨道纯函数

- **目标**：把「能层距离 / 电子运动 / 2D 样式」的选项与纯计算先立起来并单测；默认参数与现状逐字一致。
- **涉及**：新增 `src/app/atom_view_state.h`、`src/scene/atom_motion.{h,cpp}`、`tests/test_atom_view.cpp`；改 `src/scene/atom_scene.{h,cpp}`、`src/app/app_state.h`、`tests/CMakeLists.txt`。
- **做法**：
  1. `app::AtomViewOptions`（`inline g_atomView`）：`bool animateElectrons = true`、`float animSpeed = 1.0f`（0.25..3.0）、
     `float shellGapScale = 1.0f`（0.5..2.0）、`std::array<float, 8> shellGaps` 全 1.0（下标 2..7 为第 n−1 层到第 n 层的间距倍率，0.25..4.0）、
     `int focusShell = 0`（0 = 不聚焦，1..7）、`bool schematicPaper = true`；越界值在应用层 clamp 或命令报错。
  2. `scene::atom_motion.h` 纯函数：
     - `computeShellRadii(int shellCount, float rFirst, float rOuter, const ShellSpacing&)`：
       `r(1) = rFirst`，`cum(n) = Σ_{k=2..n} gap[k]`，`r(n) = rFirst + (rOuter * gapScale − rFirst) * cum(n) / cum(N)`；
       `N ≤ 1` 时直接 `rOuter * gapScale`；默认 `gap = 1, gapScale = 1` 与 D24 公式 `rFirst + (rOuter − rFirst) * (n − 1) / (N − 1)` 逐位一致。
     - `electronPose(int shellN, int index, int count, float radius, float timeSec, float speed)`：
       每个电子的轨道平面法向与初相位由 `(shellN, index)` 的黄金角确定性生成（无 RNG、无全局状态）；
       位姿 `= radius * (cos θ · u + sin θ · v)`，`θ = phase + ω_n · t`，`ω_n = kBaseSpeed / sqrt(n)`（内层快、外层慢），
       电子始终在该层半径的球面上（`|pos| == radius`）；`t = 0` 也是可复现静态位姿。
  3. `buildAtomScene` 的层半径改走 `computeShellRadii`（默认输出与 D24 一致）；壳层与实例数量口径不变，`describeAtomScene` 不改格式。
  4. `tests/test_atom_view.cpp`（不链 glad / GLFW / ImGui）：默认半径与旧公式一致；gap / gapScale 单调与 clamp；
     电子半径恒定、过周期 `2π / ω_n` 回到原位姿、内层角速度大于外层；非法参数被拒绝或 clamp。
- **验收**：
  - `ctest` 新增 `atom_view` 组全绿；`--dump-atom3d Fe` / `--dump-atom3d Fe 2` 与 D42 基线逐字一致；
  - 构建 0 告警；glad include 3 行；ASCII `TOTAL 0`。
- **预估**：1 天

### D51：F2 3D 原子核外电子运动接入

- **目标**：3D 原子模型核外电子连续绕核运动，可暂停 / 调速，交互与拾取不卡顿。
- **涉及**：`src/app/app_state.h`（`g_atomTime`）、`src/render/renderer.cpp`、`src/scene/atom_scene.{h,cpp}`、`src/ui/control_panel.cpp`（阶段 E 套壳内的 ATOM VIEW 分组）、`src/scene/atom_motion.*`。
- **做法**：
  1. `g_atomTime`（秒）每帧只在「3D 原子模型可见且 `g_atomView.animateElectrons`」时累加 `dt * animSpeed`；
     `dt` clamp ≤ 0.1 s 防切窗口跳变；暂停保持相位、恢复继续；2D 视图或原子模型隐藏时不累加（无无效上传）。
  2. 渲染：`buildAtomScene` 仍生成核子 + 壳层 + 电子槽位（记录电子段在实例缓冲中的起点 / 数量）；动画帧只算电子位姿并
     `glBufferSubData` 写回电子子区间（≤ 118 个实例），核子段不动；不重建 VAO / VBO、不重跑 `buildAtomScene`、不在热路径 new / vector 扩容；
     关闭动画或 2D 时用 `t = 0` 静态位姿。壳层球面半径仍按 `g_atomView` 计算（D52 完整接线）。
  3. 交互：`A` 开关、`N` / `E` 核 / 壳层开关、拖拽旋转、滚轮、点击拾取照旧；拾取用最新实例位置（电子移动后点得中）；
     自身旋转 / 自动旋转与电子动画相互独立（电子相位在原子本地空间）。
  4. 面板（阶段 E 的 Control Panel 套壳）：新增 `ATOM VIEW` 分组，`Electron motion` 复选框 + `Speed` 滑条（0.25..3.0）
     与 `g_atomView` 双向；命令接入放 D55，先用状态直连。
- **验收**（预期结果写文档，用户自查）：
  - Fe / U 在 3D 原子模型（`A`）下电子持续绕核运动，内层明显快于外层，无闪烁 / 跳变 / 瞬移；
  - 取消 `Electron motion` 后静止在当前位姿、恢复后继续；`Speed` 改变速度实时生效；
  - 1440×900 与 800×600 下拖动 / 旋转仍流畅；切 2D 再回 3D 正常；30 条 `--dump*` 回归逐字一致；`ctest` 全绿。
- **预估**：1 天

### D52：F3 能层间距缩放、逐层调节与聚焦外层浏览

- **目标**：能层距离可整体缩放并逐层微调；聚焦某层时内层让位，看清 18 / 32 电子的外层。
- **涉及**：`src/app/atom_view_state.h`、`src/scene/atom_motion.*`、`src/scene/atom_scene.*`、`src/render/renderer.cpp`、`src/ui/control_panel.cpp`。
- **做法**：
  1. 层半径统一由 `computeShellRadii(shellCount, rFirst, rOuter, {shellGapScale, shellGaps})` 产生：
     `shellGapScale` 调最外层距离（相机可用 `G` 适配），`shellGaps[n]` 调第 n−1 层到第 n 层的间距倍率（外层固定，内部重排）；
     参数变化触发原子场景同步（重算壳层半径与电子半径），动画继续用新半径；默认值输出与 D24 逐字一致。
  2. 聚焦：`focusShell`（0..shellCount）。聚焦时该层壳层与电子高亮（提高 alpha / rim、电子稍大或主题强调色），
     内层壳层与电子隐藏（仅保留核），外层按原样或淡化；`focusShell = 0` 全部恢复；`N` / `E`（核 / 壳层）开关仍独立有效。
  3. 面板 `ATOM VIEW` 增：`Shell spacing` 滑条（0.5..2.0）、`Shells` 列表（按 `n` 列出每层电子数与所属亚层摘要，数据来自引擎 `shells` 与 `subshells`，不重算排布）、
     `Reset spacing` 按钮、`All shells` 复位聚焦；点列表项即聚焦该层。
  4. 为 D55 做准备：命令语义定稿——`:shell <n|off>`、`:shellscale <n> <0.25..4.0>`、`:shellscale reset`、`:set shellgap=<0.5..2.0>`；
     错误 `E: no shell 9` / `E: invalid value: 3.0`。
- **验收**：
  - `:set shellgap=1.4` 外层明显撑开，`G` 适配后完整可见；回 1.0 与初始一致；
  - 逐层 `shellscale` 改某层间距只影响该边界外（按公式），`reset` 复原；Fe 聚焦第 4 层时内层隐藏、外层电子清楚；
  - U 聚焦第 7 层可数清 2 个外层电子；切元素后越界 `focusShell` 自动回 0 或 clamp；
  - 默认参数 `--dump-atom3d` 逐字不变；640×480 面板不溢出；构建 0 告警。
- **预估**：1 天

### D53：F4 2D 课本式结构示意图（布局纯函数 + `--dump-schematic`）

- **目标**：2D 视图改画参考截图样式：核圆内 `+Z`，右侧同心弧线、弧线之间标注每层电子数；几何可单测、CLI 可核对。
- **涉及**：新增 `src/ui/schematic_layout.{h,cpp}`（纯数学、不 include ImGui / glad）、改 `src/ui/atom_view_2d.cpp`、`src/app/cli.{h,cpp}`（`--dump-schematic`）、`tests/test_atom_view.cpp`。
- **做法**：
  1. 布局纯函数 `computeSchematicLayout(width, height, shellCount)`：圆心在左侧留出右侧弧线区；核圆半径与层间距按画布 clamp（≤ 7 层都放下）；
     第 n 层弧线半径 `r(n)` 单调递增；层电子数标注在第 n − 1 条边界（核圆右缘为第 0 条）与第 n 条弧线的中间半径处、垂直居中于圆心水平线；
     弧线只画右侧约 ±55°（`ImDrawList::PathArcTo`），线宽 1.5–2 px；全部尺寸由画布盒推导，不写死像素。
  2. 绘制（`atom_view_2d.cpp`）：删除旧的同心圆 `drawShell` 与电子点 `layoutNucleus` / `drawShell` 路径；
     核圆内写 `+Z`（Z = `el->Z`，核电荷不随离子电荷变化；`+118` 自动缩字号放得下）；0 电子（H⁺ 等）只画核圆不画弧线；
     数字用 `shells[n]`；数据仍走 `displayedShells(baseShells, z, charge)`（与 `--dump-shells`、3D 同源）。
  3. 2D 示意图不画电子点；吸收阶段电子跳到目标层（D26）仍修改显示拷贝，目标层弧线与数字用光子色加粗高亮，回落恢复。
  4. CLI：`--dump-schematic <sym|Z> [charge]` 输出 ASCII 单行，例如：
     `schematic: O   nucleus +8   shells 2 6`、`schematic: O2-   nucleus +8   shells 2 8`、
     `schematic: Fe3+   nucleus +26   shells 2 8 13`；非法输入退出码 255 并列出可用符号、电荷越界同样 255。
- **验收**：
  - 2D 面板（`V`）O 显示 `+8` 与 `2`、`6`（两弧线，数字在间隙中，布局同参考截图）；U 七条弧线不越界；O²⁻ `+8` + `2 8`；Fe³⁺ `+26` + `2 8 13`；H⁺ 只有 `+1`；
  - `--dump-schematic` 四个样例与 2D 数字一致；`--dump-schematic Xx` 退出码 255；
  - 640×480 / 800×600 / 1440×900 布局不溢出；`tests/test_atom_view` 布局断言全绿；旧 30 条 `--dump*` 逐字一致。
- **预估**：1 天

### D54：F5 2D 示意图交互、主题配色与 3D 联动

- **目标**：2D 视图完整可用：随元素 / 电荷 / 跃迁实时更新，配色适配 Vim Shell 主题，白底课本风默认。
- **涉及**：`src/ui/atom_view_2d.cpp`、`src/ui/theme.*`（取色）、`src/app/atom_view_state.h`、`src/app/command_table.cpp`（`:set schematic=theme|paper`）、`docs/data-sources.md`。
- **做法**：
  1. 窗口套阶段 E 的面板壳（`V` 直达、单实例、默认关闭、可拖动、`Esc` 逐层关闭）；保留 `2D / 3D` 单选与信息行：
     离子标签 + 电子数、`Z / A (p + n)`、`shells …`、跃迁提示、`+/-` 电荷与 `A` 3D 模型提示。
  2. 两种配色：`paper`（默认）在画布内画圆角白底卡片（`#FAF7F0`）+ 深墨线 / 数字（`#1E232B`），接近课本与参考截图；
     `theme` 背景透明，核圆 / 弧线 / 数字用主题文字色，跃迁 / 聚焦用光子色或主题强调色；切换即时生效。
  3. 联动：周期表选元素、`+/-` 改电荷、`V` 切 2D/3D、D26 吸收 / 回落、阶段 F 的 `focusShell`（2D 可用同色强调该层弧线与数字）均实时更新，
     不残留旧元素 / 旧电荷数字；窗口 resize 重算布局。
  4. 文档：`docs/data-sources.md` 第 8 节补阶段 F 展示层约定（2D 示意图的 `+Z` 是核电荷、数字 = 层电子数；层半径公式与默认值；电子动画仅展示用，不代表真实轨道）。
- **验收**（预期结果写文档，用户自查）：
  - `V` 打开 2D 面板即参考截图样式（核圆 `+8` + 右侧弧线与 `2` / `6`）；`:set schematic=theme` 切深色配色后仍清晰；
  - O 按 `+` / `-` 变 O⁻ / O²⁻，弧线与数字立即变 `2 7` / `2 8`；Fe³⁺ `+26 2 8 13`；H⁺ 只有 `+1`；
  - 能级图点击激发后 2D 目标层弧线 / 数字用光子色高亮；切元素无重叠；640×480 可读；旧 30 条 `--dump*` 回归通过。
- **预估**：1 天

### D55：F6 新命令、帮助、快捷键与全量测试

- **目标**：新能力全部有命令 / 补全 / 帮助入口与测试，界面文案一致；README 同步。
- **涉及**：`src/app/command.{h,cpp}` / `command_table.cpp`、`src/app/keymap.{h,cpp}`、`src/ui/help_panel.*`、`src/ui/settings_panel.*`、`tests/test_command.cpp`、`tests/test_atom_view.cpp`、`README.md`。
- **做法**：
  1. 命令表登记（单一表，`:help` 自动生成）：
     - `:anim [on|off]`（`:animate` 全名）：开 / 关 / 翻转 3D 电子运动；
     - `:shell <n|off>`：聚焦第 n 层 / 取消；`:shellscale <n> <0.25..4.0>` 与 `:shellscale reset`：逐层间距；
     - `:set electronanim=on|off`、`:set animspeed=<0.25..3.0>`、`:set shellgap=<0.5..2.0>`、`:set schematic=paper|theme`；
     - 补全参数（层号 1..7、on/off、theme/paper、范围提示）；错误统一英文 `E:`（`E: no shell 9`、`E: invalid value: 3.0`、`E: argument required`）。
  2. 键位：Normal 下 `[` / `]` 循环聚焦上一 / 下一能层（越过两端回 0 关闭）；命令输入 / 浮层聚焦时不触发；其余旧快捷键与 `Esc` 优先级保持阶段 E 不变。
  3. 测试：`tests/test_atom_view.cpp` 覆盖层半径、电子位姿、2D 布局、O / O²⁻ / Fe³⁺ / H⁺ / U 的层数与数字；
     `tests/test_command.cpp` 覆盖新命令解析、补全与错误；`--dump-schematic` 基线（O / O²⁻ / Fe³⁺ / U）加入回归脚本。
  4. README 更新 2D 示意图、3D 电子运动、层距 / 逐层缩放 / 聚焦、快捷键与新命令表，示例输出与 `--dump-schematic` 实际输出一致。
- **验收**：
  - `:anim off` 停止、`:anim on` 恢复；`:shell 4`、`:shellscale 4 2.0`、`:set shellgap=1.4`、`:set schematic=theme` 生效且 `:help` 有条目；
  - `:foo` / 越界参数回显 `E:` 英文；`[` / `]` 聚焦层正确且命令输入时不误触；
  - `ctest` 6 组全绿（`element_data` / `crystal_data` / `chemistry_data` / `command` / `mode` / `atom_view`）；
    30 条旧 `--dump*` 逐字一致；`--dump-shells` / `--dump-atom3d` 不变；构建 0 告警；ASCII `TOTAL 0`；glad 3 行。
- **预估**：1 天

### D56：F7 阶段 F 收口（`v1.1.0`）

- **目标**：全链路验收、清理、文档与发版，发出 1.x 第一个版本 `v1.1.0`。
- **涉及**：`CMakeLists.txt`（版本 `1.1.0`）、`docs/data-sources.md`、`README.md`、`AGENTS.md`、`devlog/{dailyplan,milestone,generalplan}.md`、devlog 分支阶段文档。
- **做法**：
  1. 全流程验收（预期结果写 devlog 原理文档，由用户自查）：周期表选 Fe → 3D 模型看电子运动 / 调速 → 调层距 / 聚焦第 4 层 → 2D 示意图对照参考截图 →
     `+/-` 变 Fe²⁺ / Fe³⁺ → 能级图激发看 2D 高亮 → 切 U 看 7 层与聚焦第 7 层；三档窗口 1440×900 / 800×600 / 640×480。
  2. 清理：旧 2D 同心圆 / 电子点绘制与相关死代码已删；`scene/atom_motion.*`、`ui/schematic_layout.*` 不 include glad / ImGui；
     `main.cpp` ≤ 220 行；glad 3 行；ASCII `TOTAL 0`；渲染热路径无每帧分配；清理清单中「2D 示意图 / 动画」项通过。
  3. 回归：30 条 `--dump*` 与 D42 基线逐字一致；`--dump-schematic` 与 `--dump-atom3d` 回归通过；`ctest` 6 组全绿；干净重建 0 告警。
  4. 文档：devlog 分支阶段总览 `principles/day50-56-原子浏览增强.md` + 逐日 `principles/day50-*.md` ~ `day56-*.md`；
     `releasenotes/day50-*.md` ~ `day56-*.md` 回填 `version: 1.1.0`；`CMakeLists.txt` 升 `1.1.0`；
     README / AGENTS / `devlog/{dailyplan,milestone,generalplan}.md` 同步；devlog 根 `README.md` 索引更新。
- **验收**：
  - `./build/molecule_viewer --version` 输出 `Molecule Viewer v1.1.0`；CI Linux + Windows MSVC 两平台绿；
  - `ctest` 6 组全绿；用户打 tag **`v1.1.0`**；
  - 下一步进入 **阶段 P：GT 周期表专项（D57–D61，收口 `1.2.0`）**。
- **预估**：1 天

---

## 阶段 P：GT 周期表专项（D57–D61，收口 `1.2.0`）

> 2026-12-25 按 [atomotheca-ui-plans/gt-periodic-table/plan-gt-periodic-table-ui.md](atomotheca-ui-plans/gt-periodic-table/plan-gt-periodic-table-ui.md) 新增；
> 因新增阶段 F（原子浏览增强）整体顺延 7 天：原 D50–D54 → D57–D61，版本由原 `0.7.1` 改为 **`1.2.0`**（E `1.0.0` 之后的 1.x 线）。
> 数据与参考：`atomotheca-ui-plans/gt-periodic-table/references/`，最新数据结论见 `references/data/gtnh-2.9.0-data-report.md`（GT5 = GTNH 2.9.0 / GT5U `5.09.54.265`，76 个元素有材料；缺失 42 个由 GTM / GTCEu 1.20.1 补齐，合并 118 全覆盖）。
> 旧视觉稿（`references/mockups/01`–`06`、`periodic-mockup.html`）来自 GTCEu 1.20.1，只参考布局 / 交互，配色与统计以 `references/data/` 为准。

**阶段目标**：在 Vim Shell 的 Periodic Table 面板上增加两套配色与 GT 材料形态：Textbook（现有 10 类分类色）默认；GregTech（深色格 `#141A22` + 元素色 1 px 边框 + 16×16 逻辑网格矢量材料图标 + 底部符号）；多形态切换（`ingot / dust / cell / plasma / gem` 与 GTM `gas / liquid / fluid / plasma`，按元素记忆）；`cell` / `droplet` 两套流体图标；`:palette` / `:form` / `:table [panel|full]` / `:set fluidicon`；全屏周期表视图（60×56 大格 + 260 px 侧栏）。**不改 3D 球体配色（继续 CPK），不引入 GTNH/GTCEu LGPL 贴图。**

**约束**：
- 现有 `assets/data/elements.json` 不动；只新增 `assets/data/gt_elements.json`（由 `references/data/gt-merged-elements.json` 派生，`schema: atomotheca.element-series.v1`，118 条 Z 连续，字段 `color_hex / ui_color_hex / color_source / forms_source / forms[] / gt5 / gtm`）；`GtMaterialTable` 加载校验并缓存 `std::array<GtResolved,119>`，运行时不解析 JSON / 不分配字符串。
- 颜色：`ui_color_hex` 只作人工对照；运行时用 `ui::color_util::liftForDarkUi(color_hex)`（HSL 提亮 L ≥ 0.42）算并缓存，单测与 JSON 对拍；边框 α 由亮度阈值决定（< 0.35 → 0.78、< 0.5 → 0.62、否则 0.45）。
- 图标：`ui/material_icon.*` 用 `ImDrawList` 的 `AddRectFilled / AddCircleFilled / AddConvexPolyFilled / AddLine` 自绘 16×16 逻辑网格（锭 / 粉 / 单元 / 液滴 / 等离子单元 / 等离子液滴 / 色块 / 宝石预留），不接贴图；18 px 面板格、26 px 全屏格、38 px 详情大图；每格 ≤ 12 图元，栈数组不 new。
- 面板宽度覆盖 Vim 计划 §5.2：Periodic Table 宽 `min(720, W−24)`（1440 时 720，靠右上 `(W−720−24, 54)`），高度按内容 clamp；Textbook 格子保持现状；GT 模式选中 / 悬停 / 边框 / 图标按 GT 计划 §2.2。
- 详情 / tooltip 全英文 ASCII，只显示 `name_en`，不显示 `name_cn`；GTM 的 `gas/liquid/fluid` 永远画液滴（GTM 无单元物品）；`none` → 色块（`swatch`），不写 `none`；数据缺失 / 加载失败降级 Textbook 并在 Output 给一次警告。
- 与 Vim Shell 共用状态：`ShellState` 增 `PeriodicPalette palette = Textbook`、`GtSource gtSource = Merged`、`GtFluidIcon fluidIcon = Cell`、`std::array<GtFormKey,118> selectedForm`、`bool periodicFullView = false`；均进程内记忆、不落盘；切换配色 / 面板 / 全屏不重置选中元素与形态。

### D57：P1 GT 元素表数据层、颜色纯函数与单测

- **目标**：`gt_elements.json` 可加载、校验、按 Z / 源取色与形态；颜色纯函数有单测。
- **涉及**：`assets/data/gt_elements.json`、`src/chemistry/GtMaterialTable.{h,cpp}`、`src/ui/color_util.{h,cpp}`、`src/main.cpp`（初始化加载）、`CMakeLists.txt`、`tests/test_gt_palette.cpp`。
- **做法**：
  1. 从 `references/data/gt-merged-elements.json` 生成 `gt_elements.json`（只保留一份，不把 `gt5` / `gtm` / 合并三份都放进 `assets/`）；白名单 `ingot, dust, cell, plasma, gem, gas, liquid, fluid, none`；非法颜色 / 未知 form 报错定位并跳过或回退 `none`。
  2. `GtMaterialTable::loadFromFile` 解析为 `std::array<GtResolved,119>`；按光源取 `colorFor(Z, source)` / `formsFor(Z, source)` / `defaultForm(Z, source)`；`gt5` 缺失元素 `present=false` 不崩；缓存字段 `rawRgb / uiRgb / borderAlpha / colorSource / forms[8] / formCount / iconSetId`（固定大小，无 118 次 vector 分配）。
  3. `color_util`：`rgbFromHex`、`liftForDarkUi`、`borderAlphaFor`、`lighten` / `darken` / `mix`；不 include ImGui / glad / GLFW / glm。
  4. `main.cpp` 启动时加载一次；失败降级 Textbook（Output 一次警告），`main.cpp` 仍 ≤ 220。
- **验收**：
  - 单测：H `#0000ff`（cell+plasma，gt5）；C `#141414`（ingot+dust+cell+plasma，gt5）；Si `#3c3c50`；Fe `#c8c8c8`；Ne `#fab4b4` gas（gtm）；Br `#912200` liquid（gtm）；Ge `#4a4a4a` none→swatch；GT5 76 + 缺失 42 = 118；`liftForDarkUi("#141414") == "#6b6b6b"`（与 JSON 对拍）。
  - `borderAlphaFor` 三档阈值正确；`--dump*` 逐字不变；`ctest` 全绿（新增 `gt_palette`，不链 glad / GLFW / ImGui）；加载预算 < 50 ms；`main.cpp` ≤ 220；glad 3 行。
- **预估**：1 天

### D58：P2 16×16 矢量材料图标库

- **目标**：8 种 `GtIconKind` 全部可画；颜色 / 明暗正确；不引入贴图。
- **涉及**：`src/ui/material_icon.{h,cpp}`；临时调试网格 / 面板 GT 样式验证（不新增面板）；`tests` 可不加（视觉项按预期结果）。
- **做法**：
  1. 统一函数 `drawMaterialIcon(ImDrawList* dl, ImVec2 center, float size, GtIconKind kind, ImU32 base, float alpha = 1.0f)`；16×16 逻辑网格 → `p(x,y)` 映射到像素；所有点栈上 `ImVec2 pts[16]`，无堆分配。
  2. 八种形态：`ingot`（顶面 `lighten(.32)`、正面本色、右侧 `darken(.30)`、白色高光、深轮廓）、`dust`（粉堆多边形 + 亮/暗面 + 3–4 颗粒）、`cell`（GTNH 瓶：盖/底座 + 玻璃边 + 彩色液柱 + 液面线 + 高光）、`droplet`（AE2 泪滴：圆 + 顶三角 + 高光 + 底暗）、`plasma_cell`（单元轮廓 + 白芯 + 外发光）、`plasma_droplet`、`swatch`（圆角方块 + 高光条 + `lighten(.35)` 描边）、`gem`（六边形切面，预留）。
  3. `fluidicon` 规则：`cell → cell|droplet`；`plasma → plasma_cell|plasma_droplet`；GTM gas/liquid/fluid 永远 droplet；`none → swatch`。
- **验收**（预期结果写文档，用户自查）：
  - 1440×900 下 18 px / 26 px 图标不糊、不越界；C 四种形态（锭 / 粉 / 单元 / 等离子单元）可肉眼区分；`cell` 与 `droplet` 轮廓明显不同；Ge 显示色块；118 格同屏渲染无卡顿；源码无外部贴图，仅 `ImDrawList` 调用。
- **预估**：1 天

### D59：P3 周期表 GT 配色、`:palette` 切换、详情 / tooltip / 图例

- **目标**：面板内 `PALETTE [Textbook | GregTech]` 可切；GT 格、详情、tooltip、图例完成。
- **涉及**：`src/ui/periodic_table.{h,cpp}`、`src/ui/shell.*`、`src/ui/theme.*`、`src/app/command*`、`app_state.h`（`PeriodicPalette`、`GtSource`）。
- **做法**：
  1. `periodic_table` 增 `PALETTE [Textbook | GregTech]` 分段按钮（标题下方）与 `:palette` 双向同步；文本模式保持原 `categoryRgb` / `inkOn` 分支；GT 分支底色 `#141A22`、边框元素色 + α、居中图标、底部符号；选中 2 px `#F3F7FC` + 外发光 + 底 `#1D2938`；悬停边框全亮 + 底 `#1A2431`。
  2. `:palette [textbook|gregtech|gt5|gtm]`（`gt` 为 `gregtech` 别名、省略显示当前；`gt5` / `gtm` 选子源并切 GT 模式，补全四候选）；错误 `E: gt palette not loaded (assets/data/gt_elements.json)`。
  3. 面板宽改 `min(720, W−24)`；详情显示英文名、Z 及静态属性、GT 原始色 `#RRGGBB` / UI 提亮值 / border α / source GT5 或 GTM / iconSet / 形态；GT5 缺失元素显示 `not in GT5` 并提示 `:palette gregtech`；tooltip `6 C Carbon · cell · GT5 #141414`（GTM 补齐如 `35 Br Bromine · liquid · GTM #912200`），不带 `name_cn`。
  4. 图例数字由当前数据运行时统计，不写死旧稿的 `39/17/11/2/49`（合并参考：cell 12 · plasma 70 · ingot 60 · dust 67 · swatch 34，按实现选定口径并注明）。
  5. GT 表格支持 `gt5` / `gtm` 子源切换（已在 `:palette` 参数）。
- **验收**（预期结果写文档，用户自查）：
  - 默认 Textbook 与旧外观一致（除宽度）；`PALETTE` / `:palette gregtech` 切换后 H 深蓝、C 深灰、Al 浅蓝、Fe 浅灰、Au 亮黄；Ne / Ge / Br 经 GTM 补齐；未选中 / 悬停 / 选中状态清楚；
  - 3D 场景与球体 CPK 不变；`--dump*` 回归通过；详情与 tooltip 无中文缺字方框。
- **预估**：1 天

### D60：P4 多形态切换、`:form`、`fluidicon`、按元素记忆

- **目标**：C 可在锭 / 粉 / 单元 / 等离子间切换；H 可单元 / 等离子；Ne / Br 液滴；Ge 色块；按元素记住。
- **涉及**：`app_state.h`、`app/command*`、`ui/periodic_table.*`、`ui/periodic_full_view.*`（详情 chips 共用，若 D61 提前建）、`ui/material_icon.*`、`:set fluidicon`。
- **做法**：
  1. `ShellState::selectedForm[118]` 默认 `Auto`；`f` / `F` 在 `forms` 列表循环（仅在 GT 模式有效；Textbook 下无操作并提示）；详情 `FORMS` chips 点击同步；`:form next|prev|auto|<key>`（省略显示当前可用列表）；错误 `E: no form 'gas' for Fe (available: ingot, dust, plasma)`、`E: no element selected`。
  2. `i` 切换当前元素带替代图标（`cell ↔ droplet`、`plasma_cell ↔ plasma_droplet`）的全局 `fluidicon`，无替代图标时无操作；`:set fluidicon=cell|droplet` 与面板小开关双向同步。
  3. 切换 `gt5` / `gtm` 源时，若当前 form 不存在则该元素界面按默认形态渲染（不报错），但 `selectedForm` 记忆保留；`:form auto` 清回默认。
  4. 快捷键只在面板 / 全屏视图聚焦时生效；命令输入时不触发 `f` / `F` / `i`。
- **验收**：
  - C 在面板按 `f`：`ingot → dust → cell → plasma` 图标与详情同步（锭 / 粉 / 单元 / 等离子单元）；切走再切回 C 保持上次形态；
  - `:set fluidicon=droplet` 后 C 的 `cell` 变液滴、H 的 `plasma` 变发光液滴、GTM 的 Br/Ne 始终液滴；切回恢复；Ge 色块；Textbook 下 `f` 无副作用。
- **预估**：1 天

### D61：P5 全屏视图、`gt5`/`gtm` 子源、响应式与阶段 P 收口（`v1.2.0`）

- **目标**：`:table full` 全屏 18 列周期表 + 260 px 侧栏；`gt5` / `gtm` 子源可切；响应式三档不溢出；回归与收口。
- **涉及**：新增 `src/ui/periodic_full_view.{h,cpp}`（≤ 280 行）；改 `ui/shell.*`、`ui/periodic_table.*`（共享格子绘制）、`app/command*`、`tests/*`、`CMakeLists.txt`（`1.2.0`）、`devlog` 文档。
- **做法**：
  1. `:table [panel|full]`（默认 `panel`）；`:table full` 进入 `periodicFullView`（不是新 `Mode`，是 `ShellState` 视图状态；不重复创建面板实例）；全屏格 60×56、间距 4，18 列为主表 + 下方镧系 / 锕系，右侧 260 px 固定详情（复用面板详情绘制，含选中元素全字段）。
  2. 全屏 / 面板键盘：`h/j/k/l` 或方向键移动选中元素（跨过空格自动跳下一格）；`f/F` 形态；`i` fluidicon；`Enter` 退出全屏回 Normal（保留选中与周期表状态）；`Esc` 逐层退出（全屏 → 面板 → 选择器）；`PALETTE` 分段按钮在全屏顶栏右侧同步。
  3. `gt5` / `gtm` 子源切换在面板 / 全屏可用，缺失格不崩（GT5 42 个显示 `not in GT5` 或降级提示）；`ui/periodic_full_view` 与 `ui/periodic_table` 共用格子 / 图标 / 颜色绘制函数，避免两套逻辑。
  4. 响应式：1440×900 / 1280×720 / 800×600 / 640×480 面板宽 clamp；640×480 只留一个浮层；全屏视图小屏自适应 / 滚动。
  5. 收口：30 条 `--dump*` 逐字回归；`ctest` 全绿（含 `gt_palette`）；0 告警；`main.cpp` ≤ 220；glad 3 行；写 devlog 阶段总览 `principles/day57-61-GT周期表.md` + 逐日 `principles/day57-*.md` ~ `day61-*.md`；`releasenotes/day57-*.md` ~ `day61-*.md` 回填 `1.2.0`；`CMakeLists` `1.2.0`；README / `AGENTS.md` / `milestone.md` 更新。
- **验收**：
  - 全屏选中 Au 侧栏字段完整；`Enter` / `Esc` 不穿事件；C 在面板与全屏都支持 `f/F` 与 `:form`；1440×900 / 1280×720 / 800×600 / 640×480 无溢出；面板与全屏互切不重置选中元素 / 配色 / 形态；版本 `1.2.0`，CI 两平台绿；用户打 tag `v1.2.0`。
- **预估**：1 天

---

## 阶段 G：Vim 式分子编辑器（D62–D68，收口 `1.3.0`）

> 按 `atomotheca-ui-plans/vim-ui/plan-vim-ui.md` §4.6 与 §10.1（原 F 表因新增阶段 F 整体顺延 7 天，并因阶段重名改为阶段 G）；`06-edit.png` 为目标画面。
> 编辑能力依赖新 `editor/` 层；`Edit` 模式在阶段 E 只有骨架与占位，G 才做完整编辑与导出。

**阶段完成定义**：`:edit` 进入 Edit 模式，EDITOR 面板（`ADD ATOM: C N O H S` / `Now selecting: C1` / `BONDS` / `KEYS`）；放置、选择、删除、移动、建键 / 删键 / 键级、撤销 / 重做全流程可用；`:w out.mol` 导出 V2000 后 `:open` 回读原子数 / 键数 / 坐标一致；`ctest` 新增编辑器单测全绿。

| 天 | 内容 | 验收锚点 |
|---|---|---|
| D62 | `editor/` 数据层：`MoleculeEditor`（原子 / 键 / 选中 / 撤销栈，纯逻辑，不碰 ImGui / GL） | 单测：放置 20 个、撤销 20 次，状态哈希回到初始 |
| D63 | Edit 模式骨架与 EDITOR 面板（`06-edit.png` 布局、`add atoms`、`Now selecting`） | `:edit` 进入；左侧面板与视觉稿一致；`Esc` 回 Normal |
| D64 | 放置、选择、删除、移动（过原点且垂直于相机的放置平面，复用 `screenToWorld` 反投影） | 点视口放置 C1 / C2；`x` 删除；标签与红圈正确 |
| D65 | 建键、删键、键级（单 / 双 / 三键渲染） | `c` 点两个原子生成键；键级 2 显示双线 |
| D66 | 撤销 / 重做与键盘全流程（`a x c u r`） | 连续操作 50 步后撤销到初始一致 |
| D67 | `molfile_writer` 导出 `.mol`（V2000）并回读校验 | `:w out.mol` 后重新 `:open`，原子数 / 键数 / 坐标一致 |
| D68 | 阶段 G 收口（`1.3.0`） | 回归、文档、`ctest` 绿；写 `principles/day62-68-分子编辑器.md` 与 `releasenotes/day62-*.md` ~ `day68-*.md` 回填 `1.3.0`；`CMakeLists` `1.3.0`；用户打 tag `v1.3.0` |

---

## 阶段 H：晶体 / 晶胞与离子化合物创建（D69–D74，收口 `1.4.0`）

> 按 `atomotheca-ui-plans/vim-ui/plan-vim-ui.md` §10.2（原 G 表因新增阶段 F 整体顺延 7 天，并因阶段重名改为阶段 H）；现有 NaCl 最小能力保持可用。
> 约束不变：世界比例仍只由位点中心包围半径决定（不含球半径）；周期近邻 `t ∈ {-1,0,1}³` 按距离分壳层。

**阶段完成定义**：5 种内置晶体（NaCl / CsCl / 金刚石 / 石墨 / 干冰）可切换；晶胞线框与坐标轴显示；多晶胞 `cell 1..3` 与实例化可用（3×3×3 NaCl 216 离子 ≥ 60 fps）；可从空白晶胞创建并添加离子；`--dump-crystal` 覆盖 5 种。

| 天 | 内容 | 验收锚点 |
|---|---|---|
| D69 | 晶体 JSON 扩展（晶格矢量、分数坐标、电荷、多晶体索引） | `--dump-crystal` 覆盖 5 种 |
| D70 | 晶胞线框与坐标轴（`GL_LINES`，不用 `glPolygonMode` / 粗线） | 线框与离子位置对齐 |
| D71 | 位点渲染、周期边界、离子半径比例 | NaCl 最近 Na–Cl 282 pm |
| D72 | 多晶胞（`cell 1..3`）与实例化 | 3×3×3 NaCl 216 离子 ≥ 60 fps |
| D73 | 内置晶体库（NaCl / CsCl / 金刚石 / 石墨 / 干冰）与切换 | `:crystal cscl` 切换；菜单可用 |
| D74 | 创建晶胞 / 添加离子（`:new crystal`、`:add ion`）与收口（`1.4.0`） | 空白晶胞放置 2 个离子并显示；文档、回归、`ctest` 绿；`CMakeLists` `1.4.0`；用户打 tag `v1.4.0` |

---

## 阶段 I：Web / WebAssembly 网页版（D75+，独立线 `web-v1.5.0`）

阶段 H 收口后再启动，不排入 D28–D74；Web 工作树改动（`web/`、`web.yml`、`src/app/input.cpp` 的 Web 段落）**继续冻结到阶段 I**。
设计参考、差异清单与风险见 [backlog.md](backlog.md)「Web / WebAssembly」；届时要按 Vim Shell 的命令 / 触控 / 小屏重写交互层
（文件输入、软键盘、导出依赖阶段 G 的 `molfile_writer`，响应式与触控还要覆盖阶段 F 的 3D 动画 / 层距 / 2D 示意图）。

## 之后

`2.0.0` 最终收口与 f 轨道形状（7 个）等顺延项见 [backlog.md](backlog.md)。

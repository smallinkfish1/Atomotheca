# Atomotheca 每日开发计划（D28–D49）

> 一次只推进一天。开工前看 [milestone.md](milestone.md) 的当前位置与本文件当天的条目；
> 通用规则、接口契约、schema、验证命令、版本规则都在 [generalplan.md](generalplan.md)。
> 阶段结束后 D50+ 的顺延事项见 [backlog.md](backlog.md)。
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
| D34 | C | 118 格周期表布局 | 待开始 |
| D35 | C | 元素详情面板 | 待开始 |
| D36 | C | 离子的电子排布 | 待开始 |
| D37 | C | 配置缓存与性能 | 待开始 |
| D38 | C | 阶段 C 收口（`v0.5.0`） | 待开始 |
| D39 | D | 能级图读取 `OrbitalState` | 待开始 |
| D40 | D | 能级图支持全部元素与能级交错 | 待开始 |
| D41 | D | 轨道选择列表由引擎生成 | 待开始 |
| D42 | D | 阶段 D 收口（`v0.6.0`） | 待开始 |
| D43 | E | 主题与 App Shell 骨架 | 待开始 |
| D44 | E | 左侧检查器（元素卡片 + 控件分组） | 待开始 |
| D45 | E | 周期表浮层重做（118 格） | 待开始 |
| D46 | E | 能级图与 2D 原子视图重做 | 待开始 |
| D47 | E | 视口交互、状态栏与快捷键提示 | 待开始 |
| D48 | E | 响应式、HiDPI 与帮助浮层 | 待开始 |
| D49 | E | UI 重做收口（`v0.7.0`） | 待开始 |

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
  1. 坐标由 `period/group/block` 推导，不写死 118 个坐标：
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
  - 下一步进入 **阶段 E：UI 重做（D43–D49）**。
- **预估**：0.5 天

---

## 阶段 E：UI 重做（D43–D49，收口 `0.7.0`）

**阶段目标**：把当前「按 1100×700 摆的多个浮动 ImGui 面板」重做成统一的 **App Shell**：
顶栏 + 可折叠侧栏 + 中央视口 + 底部状态栏 + 浮层；118 元素周期表、能级图、2D 原子视图都在新框架里，
不再互相挤压；窗口从 640×480 到 4K 都可用，为后面的 Web / 触控铺路。

**约束**：
- 不换技术栈：仍是 Dear ImGui（当前 `v1.90.9` 非 docking 分支），**不引入 ImGui docking 分支 / 新第三方库 / 中文字体包**；
  布局用 `io.DisplaySize` + child window / 自算矩形实现。
- UI 文案保持英文 ASCII（ImGui 默认字体只有 ASCII；D26 约定）；中文名只进数据 / 文档，不在 UI 直接渲染。
- 不减功能：D43–D49 重排外观与交互时，下面的清单每项都要可达（细节见 D49 验收）。

**功能保全清单**：示例分子下拉 / 打开文件（桌面）/ 拖拽、球棍与空间填充、ballScale / vdwScale、自动旋转、
光照（环境/高光/镜面/填充）、背景色、标签开关；周期表 118 格 + 元素详情 + 氧化态/离子按钮；能级图（含 D26 点击激发）；
轨道形状与透明度；电子云控件；3D 原子模型（A / N / E）；2D 玻尔视图（V）；晶体（I）/ repeat / 离子半径；
`+/-` 电荷、`/` 帮助；状态消息（成功绿 / 失败红）。

### D43：主题与 App Shell 骨架

- **涉及**：新增 `src/ui/theme.{h,cpp}`、`src/ui/app_shell.{h,cpp}`、`src/ui/layout.h`（纯计算布局矩形，可无 ImGui 依赖或仅含 float）
- **做法**：
  1. `theme`：集中色板（深色底 `#0F131A` 风格、面板半透明、强调色、成功/错误色）、圆角 / 间距 / 字号常量；
     一处 `applyTheme()` 写 ImGui style colors，不再各处硬编码 `ImVec4`。
  2. `layout`：根据 `io.DisplaySize` 与 `ShellState { sidebarWidth, sidebarCollapsed, ... }` 算出：
     顶栏（~40 px）、底部状态栏（~26 px）、左侧检查器（默认 340–380 px，可拖拽调宽，≥ 900 px 宽时显示）、
     中央视口区、浮层区域；**所有位置每帧由尺寸推导**，不出现固定 1100×700 坐标假设。
  3. `app_shell`：唯一 `Begin` 的无边框全屏壳窗口（或分别定位的固定面板），顶栏（品牌/版本 + 当前元素徽章 +
     快捷入口：Periodic / Energy / 2D-3D / Atom / Crystal + `?`）、底部状态栏（模式 / 提示 / 状态消息）、左侧检查器容器。
  4. 先把现有 `control_panel` 内容整体嵌进左侧容器占位，保证当天编译通过、功能不丢。
- **验收**：
  - `build` 0 告警；旧功能全部仍可触发（临时布局允许不美观）；
  - 拖动窗口大小，顶栏/状态栏/侧栏始终贴边不越界；`ctest` 仍绿。
- **预估**：1 天

### D44：左侧检查器（元素卡片 + 控件分组）

- **涉及**：`src/ui/control_panel.{h,cpp}` 拆分/改写、新增或合并 `src/ui/inspector.*`
- **做法**：
  1. 顶部 **元素卡片**：符号 + 英文名、Z、周期/族/区、分类、
     电负性、共价/范德华半径、常见氧化态、排布式（`configText`）、电子数、壳层；离子按钮与当前电荷高亮；
     数据缺失显示 `—`。
  2. 下方分组（CollapsingHeader / 手风琴）：**View**（球棍/填充、尺寸、光照、标签、自动旋转）、
     **Atom model**（A/N/E 开关）、**Orbital**（形状、透明度、隐藏分子）、**Electron cloud**、
     **Ionic crystal**（晶体下拉、repeat、半径缩放）；所有既有控件保留。
  3. 旧 `PeriodicTableState` 的详情区不再重复画在周期表里（由检查器统一显示）；周期表只负责选格子。
  4. 侧栏内容超出高度时可滚（`ImGui::BeginChild` 带滚动条）；窄屏可折叠。
- **验收**：
  - 选 O / Fe / He / U，卡片字段与 D35 的验收一致（缺失显示 `—`）；
  - 所有旧滑块 / 复选框都能操作且数值写回原状态；`grep` 无新增第二份 UI 状态；
  - 800×600 下侧栏内容可滚、不截断。
- **预估**：1 天

### D45：周期表浮层重做（118 格）

- **涉及**：`src/ui/periodic_table.{h,cpp}`
- **做法**：
  1. 不再常驻右侧窄窗口；改为 **浮层**（`P` 键或顶栏按钮开关）：居中/底部抽屉式面板，宽度自适应
     `min(显示宽 - 48, ~1200)`，高度自适应，背景半透明遮罩。
  2. 主表 18 列 × 7 行 + 底部镧系/锕系两行；格子尺寸 = 可用宽 / 18（下限保护，必要时只显示符号）；
     第 6/7 周期第 3 格占位「57–71」「89–103」，点击可滚动/高亮到 f 行。
  3. 颜色按 `categoryOf()` 分类色（D4）；hover tooltip 显示 symbol / name / Z / period / group；
     点击选中写 `atom.select(Z)`，元素卡片同步更新；可保持浮层打开连续比较，或点空白/Esc 关闭。
  4. `--dump-table` ASCII 版与新布局同步（f 区两行）。
- **验收**：
  - 1280×720 与 800×600 下 118 格完整可见、无重叠、能点中 La/Lu/Ac/Lr；
  - `P` 开关与顶栏按钮一致；浮层打开时背后 3D 不响应点击（ImGui 捕获）；
  - 周期表源码不出现固定 32×34 像素假设。
- **预估**：1 天

### D46：能级图与 2D 原子视图重做

- **涉及**：`src/ui/energy_diagram.{h,cpp}`、`src/ui/atom_view_2d.{h,cpp}`
- **做法**：
  1. 能级图改为右侧/中央浮层（`L` 开关），套用 theme；保留 D39–D40 的引擎数据、rank 排序与滚动；
     方框、↑↓ 箭头、D26 虚拟目标行、吸收/发射箭头、光子颜色全部保留。
  2. 2D 玻尔视图（`V`）改为统一样式的卡片/浮层：核（质子/中子）、同心壳层、电子点、跃迁跳层高亮保留；
     标题/图例补齐（元素 + 电荷 + 壳层电子数）。
  3. 两个浮层的尺寸都从 `io.DisplaySize` 推导，避免在 800×600 下盖住顶栏或状态栏；可拖动/可关闭。
- **验收**：
  - Fe / Cr 能级图箭头与 D39 一致；点击 HOMO 上方空目标仍触发跃迁（吸收→回落 500 ms）；
  - 2D 视图在 800×600 与 1280×720 下完整可见；`--dump-levels` / `--dump-shells` 不变。
- **预估**：1 天

### D47：视口交互、状态栏与快捷键提示

- **涉及**：`src/app/input.cpp`（若有坐标/捕获修正）、`src/ui/app_shell.cpp`、`src/ui/theme.*`
- **做法**：
  1. 中央视口保持原渲染；鼠标在浮层/侧栏上时 ImGui 捕获事件，不触发轨道旋转或原子拾取（检查 `WantCaptureMouse` 路径）。
  2. 底部状态栏：左侧当前模式/分子名，中间 `statusMsg`（成功绿 / 失败红，超时消失），右侧元素/电荷/快捷键提示。
  3. 顶栏快捷入口与键盘快捷键共用同一份动作（`P`/`L`/`V`/`A`/`I`/`O`/`C`/`?`），不出现两份开关状态。
  4. 3D 标签与路径提示的样式统一到 theme；相机 / 缩放 / 拾取逻辑不改。
- **验收**：
  - 点击侧栏滑块时不会误旋转模型 / 误选原子；点击视口仍正常拾取；
  - 状态栏在成功/失败加载时颜色与文案正确；
  - 所有快捷键与顶栏按钮行为一致（写进 `?` 帮助表）。
- **预估**：1 天

### D48：响应式、HiDPI 与帮助浮层

- **涉及**：`src/ui/app_shell.cpp`、`src/ui/layout.h`、`src/ui/periodic_table.cpp`、`src/app/window.cpp`（若需初始窗口尺寸）
- **做法**：
  1. 响应式规则：宽 ≥ 1100 px 显示完整侧栏；800–1100 px 侧栏可折叠为窄条/按钮；
     < 800 px 时侧栏抽屉化、周期表格子只显示符号（为 Web 阶段的小屏做基础）。
  2. HiDPI：依赖现有 ImGui `DisplayFramebufferScale`（D27 Web 修复保留）；检查所有自画矩形/文字在 DPR=2 下不重叠。
  3. `?` 帮助浮层：按当前模式列出键位（V/L/P/A/N/E/I/O/C/+/−/Tab/Esc 等），半透明、不遮状态栏、`Esc` 关闭。
  4. 初始窗口尺寸用 `SCR_WIDTH/HEIGHT` 仍可，但布局不再依赖它；窗口最小尺寸（若无最小限制，在小尺寸下不崩）。
- **验收**（预期结果写文档，由用户自查）：
  - 1280×720 / 800×600 / 640×480 三档不重叠、不越界、文字不被裁；
  - HiDPI（200% 或浏览器 DPR=2）下文字/边框清晰，比例与 DPR=1 一致；
  - 帮助浮层打开时相机不响应按键。
- **预估**：1 天

### D49：UI 重做收口（`v0.7.0`）

- **目标**：清掉旧浮动面板残骸，统一状态与入口，回归、文档、发版；解除 Web 冻结。
- **做法**：
  1. 删除不再使用的旧窗口 Begin/End 残骸与重复状态；确认只有一份 `ShellState` + 既有状态（`AtomState` / `UiState` / 各面板状态）。
  2. `main.cpp` 只调用 `ui::drawAppShell(...)`（或等价单一入口）；`main.cpp` ≤ 220 行，GL 逻辑仍只在 render/。
  3. 回归清单逐项走一遍（不自动截图，写预期结果）；`ctest` 全绿；构建 0 告警；glad include 仍恰好 3 行。
  4. 写 devlog 分支阶段总览 `principles/day43-49-UI重做.md` + 逐日原理 `principles/day43-*.md` ~ `day49-*.md`（含布局示意图/尺寸表）；`releasenotes/day43-*.md` ~ `day49-*.md` 的 D43–D49 回填 `version: 0.7.0`；
     `CMakeLists` 升 `0.7.0`；README 功能表与按键表如需更新只给建议（不直接覆盖）。
  5. 更新 `milestone.md` 进度快照；**之后解冻工作树里的 Web 改动**，按 [backlog.md](backlog.md) 重新排期 D50+。
- **验收**：
  - 功能保全清单全部可达；1280×720 / 800×600 / 640×480 布局通过（预期结果 + 用户自查）；
  - `grep -rnE "^[[:space:]]*#[[:space:]]*include[[:space:]]*<glad" src/` 恰好 3 行；
  - `ctest` 全绿；CI 两平台绿；版本 `0.7.0`。
- **预估**：1 天

---

## D50 起

不排入 D28–D49。UI 重做收口后再按 [backlog.md](backlog.md) 确认顺序与日期。

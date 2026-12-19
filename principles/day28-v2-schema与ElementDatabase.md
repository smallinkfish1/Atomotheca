# 第 28 天实现原理：schema v2 与 `ElementDatabase`

阶段 B（化学规则引擎与 118 元素数据）的第 1 天。今天不碰旧界面、不碰旧 `orbital/element.*`，
而是把**新数据格式**和**新数据库类**先立起来：`src/chemistry/element_database.{h,cpp}` 能加载
`assets/data/elements.v2.json`，逐字段校验、报错定位到字段/下标，并提供查询与分类推导。

---

## 1. 为什么要把「存储的排布」换成「规则 + 例外」

旧 schema（v1）的每个元素都手写 `subshells: [{n, l, e}, ...]`：36 个元素还行，扩到 118 个时
每个元素都要手写一遍 `1s2 2s2 2p6 …`，错一个数字（比如给 Fe 写成 `3d7`）界面不会报错，
只会安静地显示错排布。而且同一份化学事实（`n`、`l` 的填充顺序、洪特规则）在旧代码里
被 `element.cpp`、能级图、轨道面板各写了一遍。

新思路（阶段 B 的总纲）：

1. 数据文件只存**不能从规则推出来的东西**：相对原子质量、中子数、配色、半径、电负性、氧化态、
   常见离子，以及 20 个不服从 Madelung 规则的**例外补丁**（Cr、Cu、Pd、La、Gd、U…）。
2. 电子排布由规则引擎计算：D29 生成 19 个亚层的填充顺序，D30 按顺序填电子并打补丁，
   D31 展开成轨道并写出 `1s2 2s2 2p4` 这样的 ASCII 排布式。D28 先把**数据层**做好。

所以今天的数据文件里**没有** `electronConfiguration` / `subshells` / `ions` / `category` 字段。

## 2. schema v2 字段表

顶层：

```json
{
  "schemaVersion": 2,
  "elements": [ ... ],
  "exceptions": { "24": [ {"n": 3, "l": 2, "electrons": 5}, ... ] }
}
```

| JSON 字段 | 类型 | 说明 |
|---|---|---|
| `Z` | 整数 1..118 | 原子序数，全表唯一 |
| `symbol` | 字符串 | 1–2 个 ASCII 字母，首字母大写；全表唯一 |
| `name_en` / `name_cn` | 字符串 | 英文名 / 中文名（中文只进数据与文档，不进 UI） |
| `period` / `group` | 整数 | `period` 1..7；`group` 1..18；f 区按约定填 3（占位） |
| `block` | `"s"` / `"p"` / `"d"` / `"f"` | 与 `(period, group, Z)` 必须自洽（He 是 s 区但在第 18 族） |
| `atomic_mass` | 正数 | 相对原子质量；超重元素用最稳定同位素质量数 |
| `neutron_count` | 整数 ≥ 0 | 最常见/最稳定同位素的中子数（= 质量数 − Z）；保留 D22 字段 |
| `cpk_color` | 3 个数 0..1 | 分子 CPK 配色；保留 D7 字段 |
| `electronegativity` | 数或 `null` | Pauling 电负性；查不到写 `null` → 内存里是 `std::nullopt` |
| `covalent_radius` | 数或 `null` | 共价半径（Å） |
| `vdw_radius` | 数或 `null` | 范德华半径（Å） |
| `common_oxidation_states` | 整数数组 | 升序、去重、每项 `|x| ≤ 8`；可为 `[]` |
| `common_ions` | 对象数组 | `{charge, radius_pm, name_zh}`；`radius_pm` 为 0 表示无可靠值；可为 `[]` |

`exceptions` 的键是 Z 的十进制字符串，值是补丁数组 `{n, l, electrons[, note]}`。
**补丁不是整体替换**：只写要改的亚层，例如 Cr 只写 `3d=5, 4s=1`。
加载器会校验每个补丁的 `n/l` 组合、电子数不超过容量 `2(2l+1)`、同一 Z 内不重复、Z 在 `elements` 中确实存在。

### 为什么缺失写 `null` 而不是 0

0 是「合法的数值」——H 的中子数就是 0、He 的电负性不存在。若用 0 表示缺失，UI 会把 He 显示成
「电负性 0.00」，比空着更误导。所以可空字段在 JSON 里必须显式写 `null`（不能省掉字段），
解析成 `std::optional<float>` 的 `nullopt`；`--dump-element` 里显示为 `-`。

### 为什么过渡期用 `elements.v2.json`

D28–D32 期间旧界面、旧 `orbital/element.*`、`tests/test_element.cpp` 还在读 `elements.json`（v1）。
如果直接把 `elements.json` 改成 v2 格式，旧加载器会立刻拒载、整个程序启动失败。
所以新引擎先读独立文件 `assets/data/elements.v2.json`，两套数据并存到 D33 一次性切换并删除旧文件。

## 3. 加载器怎么保证「坏数据不会静默通过」

`ElementDatabase::loadFromFile` 的流程：

1. 读文件 → `nlohmann::json` 解析；语法错误报字节偏移。
2. 顶层必须是对象；`schemaVersion` 必须是整数 2；`elements` 必须是非空数组；`exceptions` 必须是对象。
3. 逐条解析元素：**每个字段都做存在性 + 类型 + 范围检查**。例如：
   - `group` 写成 19 → `elements[4].group: out of range 1..18 (got 19)`；
   - `electronegativity` 写成字符串 `"3.44"` → `elements[4].electronegativity: expected number or null, got string`；
   - 漏写 `neutron_count` → `elements[0].neutron_count: missing required field`（不能悄悄当 0）；
   - `block` 与位置矛盾 → `elements[4].block: block 'd' only fits periods 4..7 and groups 3..12 (period 2, group 16)`。
4. 检查重复：`Z` 重复 → `elements[1].Z: duplicate atomic number 1 (first at elements[0])`；`symbol` 同理。
5. 解析 `exceptions`：键不合法 / 指向不存在的元素 / 电子数超容量，报错定位到 `exceptions[Z][k].字段`。
6. **先解析到临时容器，全部通过后才 `swap` 进成员**。中途失败时，原来已加载的数据库原封不动——
   不会出现「一半元素还在、一半没了」的状态。

解析后元素按 Z 升序保存（输入顺序错了也能用，`findByZ` 用二分查找）。

## 4. 查询接口与输入解析

- `findByZ(z)`：二分；`findBySymbol(sym)`：ASCII 大小写不敏感（`o` / `O` / `fE` 都行）。
- `parseInput("O")` / `parseInput("o")` / `parseInput("8")` → 8；失败（未知符号、0、9 号但不在库里）→ 0。
  这是「输入是符号还是数字」的唯一判定处，D30 的 `computeElectronConfig` 直接复用它。
- `exceptionsFor(z)`：返回该 Z 的补丁列表，没有则返回空 `vector`。
- `activeDatabase()` / `setActiveDatabase()`：全局当前库指针，给 D30 的便捷入口 `computeElectronConfig` 用。

## 5. 分类推导 `categoryOf`（D4）

数据里不再存 `category`，分类由规则推导，且输出字符串与旧 schema **逐字一致**，这样 D33 切换后旧面板
显示的分类文字不变：

| 条件 | 分类 |
|---|---|
| block `f` 且 Z 57–71 / 89–103 | `lanthanide` / `actinide` |
| block `d` | `transition-metal` |
| group 18 / 17 | `noble-gas` / `halogen` |
| Z = 1 | `nonmetal`（H 在第 1 列但不是碱金属） |
| group 1 / 2 | `alkali-metal` / `alkaline-earth-metal` |
| p 区 Z ∈ {5,14,32,33,51,52} | `metalloid`（B Si Ge As Sb Te） |
| p 区 Z ∈ {1,6,7,8,15,16,34} | `nonmetal`（H C N O P S Se） |
| 其余 p 区 | `post-transition-metal` |

单元测试对这 10 条元素逐一断言分类与旧值相同，并用合成元数据覆盖 36 号以后的新分支。

## 6. 今日改动文件

| 文件 | 改了什么 |
|---|---|
| `src/chemistry/orbital_state.h`（新） | `OrbitalState{ml, spinUp, spinDown}` 纯 POD（契约里的 `chemistry::` 命名空间） |
| `src/chemistry/element_database.h`（新） | `IonInfo` / `ElementMeta` / `Subshell` / `ExceptionPatch` / `ElementDatabase` / active 指针 API |
| `src/chemistry/element_database.cpp`（新） | schema v2 加载与校验、查询、`categoryOf`、active 指针 |
| `assets/data/elements.v2.json`（新） | 过渡数据：H、He、C、N、O、Na、Cl、Cr、Cu、Fe 共 10 条 + Cr/Cu 例外补丁 |
| `src/app/cli.cpp` | 新增临时调试命令 `--dump-element <symbol>`（读 `elements.v2.json`；D33 删除）与 `--help` 说明 |
| `CMakeLists.txt` | `molecule_viewer` 源列表加入 `src/chemistry/element_database.cpp`（只改这一行，不碰 Web 段） |
| `tests/CMakeLists.txt` | `mv_data` 加入新源文件；新增 `test_chemistry` 与 CTest `chemistry_data` |
| `tests/test_chemistry.cpp`（新） | 142 条断言：加载、字段值、查询、分类、12 类坏数据拒绝、失败不破坏原数据 |
| `AGENTS.md`、`devlog/generalplan.md` | 记录 2026-12-19 晚的新授权（可代 commit/push、可截图自检；tag 仍由用户打） |

**接口说明**：总纲里 `exceptionsFor` 的返回类型写作 `const std::vector<Subshell>&`，但 `Subshell`
契约没有电子数字段。今天新增了独立的 `ExceptionPatch {n, l, electrons, note}`，`exceptionsFor` 返回
`const std::vector<ExceptionPatch>&`——这是 D28 建立契约时对文档笔误的修正。

## 7. 验证记录（实跑）

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)          # 0 warning
ctest --test-dir build --output-on-failure
#   element_data 867 checks / crystal_data 48 checks / chemistry_data 142 checks 全过
./build/molecule_viewer --dump-element O
#   Z=8 period=2 group=16 block=p en=3.44 cov=0.66 vdw=1.52 ox=-2,-1
./build/molecule_viewer --dump-element He
#   Z=2 period=1 group=18 block=s en=- cov=0.28 vdw=1.4 ox=-
./build/molecule_viewer --dump-element Fe
#   Z=26 period=4 group=8 block=d en=1.83 cov=1.32 vdw=2.04 ox=2,3
./build/molecule_viewer --dump-element Xx   # 退出码 255，stderr: [error] unknown element: Xx (not in elements.v2.json)
./build/molecule_viewer --dump O            # 旧路径不变：36 元素、1s2 2s2 2p4
grep -rnE "^[[:space:]]*#[[:space:]]*include[[:space:]]*<glad" src/   # 恰好 3 行
```

新增 C++ 代码的字符串字面量全部 ASCII；`chemistry/` 不 include glad / GLFW / ImGui / glm。

## 8. 今日功能的变化与修改

- **没有界面变化**，旧界面继续读 `elements.json`（v1），行为与 `0.3.2` 完全相同。
- 新增过渡命令行 `--dump-element <符号>`：读 `elements.v2.json` 打印单选字段行（缺失值 `-`）。
  这是给 D28–D32 每天验收用的调试命令，D33 会删除并并入新的 `--dump` 报告。
- 新增 CTest 组 `chemistry_data`（142 条断言）。
- 已知限制：`elements.v2.json` 目前只有 10 条代表元素，不是完整元素表；`--dump-element F` 会报未知元素。

## 9. 提交建议（已按此提交）

```bash
# devlog 分支
git add README.md principles/day28-v2-schema与ElementDatabase.md releasenotes/day28-v2-schema与ElementDatabase.md
git commit -m "docs(day28): v2 schema 与 ElementDatabase 原理、发布说明与索引"
git push origin devlog

# main 分支（只 add 当天文件；CMakeLists 只暂存 D28 那一行，Web 改动留在工作区）
git add src/chemistry/orbital_state.h src/chemistry/element_database.h src/chemistry/element_database.cpp \
        assets/data/elements.v2.json src/app/cli.cpp tests/CMakeLists.txt tests/test_chemistry.cpp \
        AGENTS.md devlog/generalplan.md
git commit -m "feat(chemistry): 新增 schema v2 ElementDatabase 与 elements.v2.json"
git push origin main
```

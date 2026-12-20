# 第 37 天实现原理：配置缓存与性能

阶段 C（周期表补全与元素详情 / 离子）第 4 天。D36 把离子排布并进了
`ElectronConfigEngine::compute(..., charge)`，功能已经正确；但引擎本身是**无状态**的——
每次查询都从头算一遍：

```
解析元素 → Aufbau 填充 → 例外补丁 → 校验 → 电荷修正 → 逐亚层 fillOrbitals（建 vector）
→ 壳层汇总 → buildConfigText 拼字符串 → 返回整份 ElectronConfigResult（按值拷贝）
```

每个面板每帧都调它一次：

| 调用点 | D36 的调用 | 频率 |
|---|---|---|
| `ui/periodic_table.cpp` | 每帧在函数里构造临时 `ElectronConfigEngine(db)` 再 `computeByZ(sel->Z, atom.charge)` | 每帧 |
| `ui/control_panel.cpp` | `ElectronConfigEngine(g_elements).computeByZ(...)` | 每帧 |
| `ui/atom_view_2d.cpp` | `ElectronConfigEngine(db).computeByZ(...)` | 每帧 |
| `ui/energy_diagram.cpp` | `computeElectronConfig(element.symbol, charge)`，仅在选中变化时 | 切换时 |
| `app/atom_state.h` / `scene/atom_scene.cpp` | `computeElectronConfig(...)` | 按需 |

对同一个中性原子（比如一直选着 O），排布结果永远相同，却在每帧重复做同一套规则计算、
重复分配 `subshells` / `orbitals` 的 vector、重复拼 `configText`。D37 的目标就是：

> 118 个元素的中性排布结果只算一次；热路径不分配、不拷贝。

---

## 1. 只缓存中性结果，为什么是固定 119 格

### 1.1 只缓存 `charge == 0`

中性结果的数量是**有界的**：正好 118 个（Z = 1..118）。
如果连离子一起缓存，电荷可能取 `[-8, 8]` 里的 17 个值，组合数 = 118 × 17 = 2006 份结果，
而且以后若放宽 `kMaxAbsCharge` 还会继续涨；每份结果都带着 `meta` 字符串、`subshells` 与
`orbitals` 两层 vector，没有收益、只有内存和失效管理成本。

实际使用中，中性是绝对热路径（每个面板默认都在看中性原子），离子（Fe²⁺ / O²⁻ 等）只在用户
点了氧化态按钮后才会查询。所以**只缓存 `charge == 0`，离子每次现算**（每次只有一份临时结果）。

### 1.2 为什么用 `std::array<optional, 119>` 而不是 `vector`

如果缓存放在 `std::vector` 里，哪怕一开始 `reserve(119)`，也始终要担心「以后有人 `push_back`、
扩容后之前返回的指针失效」。要保证「指针稳定」，最省心的办法不是加断言，而是**让容器从结构上
不可能搬家**：

```cpp
// src/chemistry/electron_config.h
class ElectronConfigEngine
{
    // ...
private:
    static constexpr int kCacheSlots = 119;   // 下标 = Z（1..118），0 空置
    mutable std::array<std::optional<ElectronConfigResult>, kCacheSlots> cache_{};
    mutable long long cacheHits_   = 0;
    mutable long long cacheMisses_ = 0;
};
```

- `std::array` 是**内嵌在引擎对象里的定长数组**，大小在编译期确定，永不扩容、永不重新分配；
- 每格是 `std::optional<ElectronConfigResult>`：空槽不构造结果，`emplace(...)` 就地构造，
  「未计算」和「计算结果为 invalid」可以区分（`has_value()` vs 有效值）；
- 单元格内对象地址只取决于 `cache_` 的地址，而 `cache_` 是引擎的成员——**只要引擎对象还在，
  返回的 `const ElectronConfigResult*` 就永远指向同一格里的同一个对象**；
- 下标直接用 `Z`（1..118），`[0]` 不用。少了「Z → 槽位」的映射表，读代码时不需要额外换算。

代价：引擎对象自带 119 格的存储（每格是 `optional` 包裹一个结果结构），对桌面程序是一次性的
静态量级开销，换来热路径零分配、指针稳定、无扩容分支。

## 2. 新接口：`getCachedByZ` / `cacheStats`，旧 `compute` 保持兼容

`electron_config.h` 新增：

```cpp
struct ElectronConfigCacheStats
{
    long long hits   = 0;
    long long misses = 0;
};

const ElectronConfigResult* getCachedByZ(int z) const;
ElectronConfigCacheStats    cacheStats() const;
```

`getCachedByZ(z)` 的执行路径（`electron_config.cpp`）：

```
1. z < 1 或 z >= 119                    -> 返回 nullptr（不计 hits / misses）
2. 槽位已有值（slot.has_value()）        -> ++cacheHits_，返回 &*slot
3. 数据库里查不到 Z                      -> 返回 nullptr（不占槽、不计统计）
4. 槽位为空且元素存在                    -> slot.emplace(computeForMeta(*meta, 0))
                                          ++cacheMisses_，返回 &*slot
```

几个设计点：

- **第一次访问即 miss、就地填入**：不需要「先预热 118 个再查询」；CLI 的 `--dump-cache-stats`
  第一次遍历自然就是 118 次 miss，之后全命中。
- **`const` 方法改 `mutable` 成员**：缓存是「逻辑上的 const、物理上的可变」，与函数内静态缓存
  同理，但放在对象里可以随引擎销毁、不会被多个数据库实例共用污染。
- **越界 / 未知 Z 返回 `nullptr` 且不计数**：调用方用 `nullptr` 判失败；调试统计只反映真实查询。
- **非法输入不污染缓存**：`z = 0`、`z = 119`、`-3` 不会占用槽位，也不会把 `misses` 顶上去。

### 2.1 保留返回值版本的 `compute` / `computeByZ`

旧调用点（测试、CLI、`AtomState`、`atom_scene`）大量写着
`ElectronConfigResult r = engine.computeByZ(z, charge);`——按值拿结果，生命周期自包含。
这次不改它们的签名，只在内部改走缓存：

```cpp
ElectronConfigResult ElectronConfigEngine::compute(const std::string& symbolOrZ, int charge) const
{
    // ... 解析 symbolOrZ、查 meta（错误路径不变）...
    if (charge == 0) return *getCachedByZ(z);   // 中性：命中缓存后只拷贝一次
    return computeForMeta(*meta, charge);        // 离子：仍现算、不缓存
}

ElectronConfigResult ElectronConfigEngine::computeByZ(int z, int charge) const
{
    // ... 查 meta（错误路径不变）...
    if (charge == 0) return *getCachedByZ(z);
    return computeForMeta(*meta, charge);
}
```

- 中性 `compute` / `computeByZ` 仍然**返回一份拷贝**（`meta` 与 `subshells` 等字段完整，
  调用方可随意持有），但不再重跑规则计算，只做一次结构拷贝；`charge == 0` 的查询也会让
  `hits` / `misses` 按 `getCachedByZ` 的规则增减（这就是测试里 `computeByZ(26, 0)` 让 hits +1 的原因）。
- `compute(..., charge != 0)` / `computeByZ(..., charge != 0)` 行为与 D36 完全一致：每次
  `computeForMeta` 现算，不动缓存、不计统计。
- 这样「返回值版本」与「指针版本」共享同一份缓存条目，不会出现两份结果不一致。

## 3. 共享引擎 `g_configEngine` 与生命周期

要让面板真正「只取指针」，引擎必须**活得比一次绘制函数调用更久**。D37 在 `app_state.h`
的 `g_elements` 后面加了唯一的共享实例：

```cpp
// src/app/app_state.h
inline chemistry::ElementDatabase g_elements;

// 第 37 天：共享的电子排布引擎。内部缓存 118 个中性结果（固定数组不扩容），
// 周期表详情 / 能级图 / 2D 视图每帧只取缓存指针。
// 注意：引擎持有 g_elements 的引用，元素库只在启动时加载一次，之后不再整体替换。
inline chemistry::ElectronConfigEngine g_configEngine(g_elements);
```

生命周期约定：

- 引擎只保存 `const ElementDatabase& db_`，**不拥有**元素库；`g_configEngine` 紧跟 `g_elements`
  定义，构造顺序在前、析构顺序在后；`g_elements` 只在程序启动时由 `scene::loadElementDatabase`
  填充一次，之后不再整体替换（`setActiveDatabase` 只给测试 / 便捷函数用，不影响 UI 共享引擎）。
- 如果将来加入「运行时热重载元素数据」，必须同时重建引擎（缓存里存的是旧 `meta` 的副本）。
  当前没有这条路径，写进已知限制。

### 3.1 面板签名的变化（参数注入，不读全局）

`ui/` 层不直接碰 `g_configEngine`，仍按分层规则由 `main.cpp` 参数注入：

| 文件 | D36 | D37 |
|---|---|---|
| `ui/periodic_table.h/.cpp` | `drawPeriodicTable(db, atom, state)`，函数内自建临时引擎 | `drawPeriodicTable(db, engine, atom, state)` |
| `ui/energy_diagram.h/.cpp` | `drawEnergyDiagram(db, z, charge, state)`；`refresh(element, charge)` | `drawEnergyDiagram(db, engine, z, charge, state)`；`refresh(engine, element, charge)` |
| `ui/atom_view_2d.cpp` | 自建临时引擎 | 用共享 `g_configEngine` 取指针 |
| `ui/control_panel.cpp` | 自建临时引擎 | 用共享 `g_configEngine` 取指针 |
| `main.cpp` | `drawPeriodicTable(g_elements, g_atom, g_periodic)` 等 | 多传一个 `g_configEngine`（行数仍 246） |

`main.cpp` 改动只有两处调用参数，没有增加逻辑——`main.cpp ≤ 246 行` 的预算保持不变。

### 3.2 热路径实际做了什么

中性（`charge == 0`）时各面板统一走这个模式：

```cpp
const chemistry::ElectronConfigResult* ionPtr = nullptr;
chemistry::ElectronConfigResult ionValue;          // 只有离子才填
if (atom.charge == 0)
{
    ionPtr = engine.getCachedByZ(sel->Z);          // 命中：返回缓存对象地址，零拷贝
}
else
{
    ionValue = engine.computeByZ(sel->Z, atom.charge);   // 离子：现算一份临时结果
    ionPtr   = &ionValue;
}
if (ionPtr == nullptr) { /* 兜底现算 */ }

const chemistry::ElectronConfigResult& ion = *ionPtr;
```

- **周期表详情**：`configText`、`shellElectrons`、排布式 / 壳层 / 离子半径全从 `ion` 读，
  中性时不再构造引擎、不再拷贝 `subshells` 与 `orbitals`；
- **能级图**：`EnergyDiagramState::refresh` 本来就在「元素 / 电荷没变」时提前返回；变了时中性
  取缓存指针重建 `LevelRow`，离子仍现算一份；
- **2D 玻尔视图**：只取 `ionPtr->shellElectrons` 拷贝 8 个整数（`std::array<int,8>` 的小拷贝，
  与整份结果拷贝不是一个量级）；
- **控制面板摘要**：只 `formatShells(ionPtr->shellElectrons)`；
- 离子分支每次现算一份局部 `ElectronConfigResult`，仅在函数内部使用，随绘制函数返回销毁——
  这是有意的取舍（避免缓存维度爆炸），也可在未来按需加小容量 LRU。

## 4. `--dump-cache-stats` 自检命令

`src/app/cli.cpp` 新增 `--dump-cache-stats`（第 10 个 `--dump*` 命令，`printHelp` 同步补充）：

- 新建一个**全新的** `ElectronConfigEngine engine(g_elements)`，统计从 0 开始；
- 连续 100 遍遍历数据库里的 118 个元素，每遍对每个元素调用一次 `engine.getCachedByZ(e.Z)`，
  共 `100 × 118 = 11800` 次查询；
- 记录每个 Z 第一次返回的指针，之后每次比对是否同一地址；同时校验每个指针非空、`valid`、
  `charge == 0`、`meta.Z == e.Z`；
- 用 `std::chrono::steady_clock` 统计整段查询耗时；
- 判定通过的条件：指针稳定 && 全部 valid && `misses == 118` && `hits == 11800 − 118`；
  不满足时退出码 `-1`（非 0）。

实测输出（`./build/molecule_viewer --dump-cache-stats`）：

```
element database: 118 elements  |  example O: 1s2 2s2 2p4
cache stats: charge=0 neutral results in 119 preallocated slots
  100 passes x 118 elements = 11800 lookups
    hits    : 11682
    misses  : 118
    pointers: stable
    results : all valid
    lookup  : 0.218 ms total, 0.002 ms per pass
```

退出码 0。说明：

- `misses = 118`：首遍每个元素第一次查询都 miss（119 格固定数组里 118 个有效 Z 各填入一次，
  第 0 格空置）；
- `hits = 11682 = 11800 − 118`：其余 99 遍全部命中；
- `pointers: stable`：118 个元素的返回地址跨越 100 遍完全不变（固定数组不搬家）；
- `lookup` 耗时随机器/负载略有浮动（复测出现过 0.217–0.237 ms），量级稳定：**单遍 118 个元素
  约 0.002 ms**，平均每个查询约 18 ns 的命中访问。

### 4.1 和「800×600 帧耗时 < 2 ms」的关系

验收项里「800×600 下周期表帧耗时 < 2 ms」需要区分两部分：

- **能直接测的数据层部分**：`--dump-cache-stats` 测出单遍 118 个元素命中查询共约 0.002 ms；
  而实际一帧里周期表详情只查**当前选中的那 1 个元素**（118 格的格子本身只读 `ElementMeta`
  静态字段，不逐格查询排布），量级在 0.02 µs 级别的缓存命中访问；控制面板 / 2D 视图同理各 1 次。
  与重构前相比，每帧省掉的是整趟填充 + 例外补丁 + 逐轨道展开（多个 vector 分配）+ 拼字符串。
- **本环境无法直接测的部分**：没有显示服务器，无法启动窗口测真实 ImGui 帧耗时；因此不对
  「整帧 < 2 ms」声称已实机验证，只报告数据层查询成本远低于预算，GUI 帧耗时需由用户在带显示器
  的机器上观察（也可按原理文档 §6 的预期结果核对面板数值不变）。

## 5. 测试

### 5.1 `tests/test_chemistry.cpp` 第 9 节（新增，+39 条断言）

- 新引擎初始 `cacheStats()` 为 `hits 0 / misses 0`；
- `getCachedByZ(26)`：首访 miss=1、hit=0，返回指针非空、`valid`、`charge == 0`、`meta.Z == 26`、
  `totalElectrons == 26`、`configText == "1s2 2s2 2p6 3s2 3p6 3d6 4s2"`；
  再次查询：同一指针，hit=1、miss=1；
- 越界 Z（0 / 119 / −3）返回 `nullptr` 且 hits / misses 不变；
- 离子 `computeByZ(26, 2)` / `compute("Fe", 3)` 结果正确（24 / 23 电子）且不改变缓存统计；
- `computeByZ(26, 0)` 中性走缓存：`configText` 正确，hit 计数 +1；
- 未知元素 `compute("Xx")` invalid，不计统计；
- 验收场景：新引擎 100 遍 × 118 元素 → `misses == 118`、`hits == 100 × 118 − 118 = 11682`、
  指针全部稳定、全部 valid；抽查 Z = 1 / 26 / 118 的指针与首遍相同，并核对 H `1s1`、
  Fe 与 Og 的 `configText`（Og 为 118 电子完整长串）。

断言总数：`chemistry_data` 28131 → **28170**（+39）。

### 5.2 构建、回归与扫描

- `cmake --build build -j 4`：0 warning；
- `ctest --test-dir build --output-on-failure`：3/3 通过（`element_data` 6457、`crystal_data` 48、
  `chemistry_data` 28170）；
- 30 条既有 `--dump*` 命令与 D35/D36 基线逐字节比较：**0 差异**（缓存只改内部实现，不改输出）；
- `./build/molecule_viewer --dump-cache-stats`：输出如上，退出码 0；
- `--help` 包含 `--dump-cache-stats` 及其说明；
- 字符串字面量非 ASCII 扫描 0；`glad` include 恰好 3 行（`shader.h` / `renderer.cpp` / `main.cpp`）；
  nlohmann 仅 3 个文件（未新增）；`chemistry/` 不依赖 glad / ImGui / glm；`main.cpp` 仍 246 行。

## 6. GUI 预期结果（本环境无显示服务器，未截屏）

D37 是内部性能/结构改动，用户可见行为应与 D36 **完全一致**：

- 启动程序，周期表默认选中元素（H 或当前 `AtomState`）：详情区各项与 `--dump` 结果一致，
  排布式、壳层、电子数正常显示，无闪烁、无 `???`、无控制台报错；
- 依次点击 H、O、Fe、Og：详情区立即切换到对应元素的排布式（O `1s2 2s2 2p4`、
  Fe `1s2 2s2 2p6 3s2 3p6 3d6 4s2`、Og 完整长串），反复点击同一元素结果稳定不变；
- 选 Fe 点 `Fe2+` / `Fe3+`：仍显示 `…3d6`（24e）/ `…3d5`（23e）与 `shells 2 8 14` / `2 8 13`，
  能级图 4s 行仍为 `0/2`；点回 `Atom` 恢复中性结果（来自缓存，与首次进入时逐字相同）；
- 选 O 点 `O2-`：`1s2 2s2 2p6`、`shells 2 8`、`ionic radius 140 pm` 不变；
- 能级图窗口在切换元素 / 电荷时正常重绘，选中不变时无重建抖动；
- 交互流畅度应不劣于 D36（每帧不再有排布计算开销）；整帧耗时需在有显示器的机器上目测或
  用帧时间显示核对。

## 7. 改动文件

| 文件 | 改动 |
|---|---|
| `src/chemistry/electron_config.h` | 新增 `ElectronConfigCacheStats`、`kCacheSlots = 119`、`cache_` 固定数组、`getCachedByZ`、`cacheStats`；更新 `compute` / `computeByZ` 缓存语义注释与文件头说明 |
| `src/chemistry/electron_config.cpp` | 实现 `getCachedByZ`（越界/未知返回 nullptr 不计数、miss 就地 emplace、hit 返回同地址）；`compute` / `computeByZ` 在 `charge == 0` 时委托缓存，离子走 `computeForMeta` |
| `src/app/app_state.h` | 新增 `inline chemistry::ElectronConfigEngine g_configEngine(g_elements);` 及生命周期注释 |
| `src/ui/periodic_table.h`、`.cpp` | `drawPeriodicTable` 增加 `engine` 参数；详情改用缓存指针（中性零拷贝、离子临时结果、nullptr 兜底） |
| `src/ui/energy_diagram.h`、`.cpp` | `drawEnergyDiagram` / `EnergyDiagramState::refresh` 增加 `engine` 参数；中性取缓存指针；ASCII 入口本地建一次引擎 |
| `src/ui/atom_view_2d.cpp` | 改从 `g_configEngine` 取缓存指针（中性）或现算（离子），只拷 `shellElectrons` |
| `src/ui/control_panel.cpp` | 摘要行改从 `g_configEngine` 取缓存指针（中性）或现算（离子） |
| `src/app/cli.cpp` | 新增 `--dump-cache-stats` 解析、自检逻辑与 `--help` 条目；include `<chrono>` |
| `src/main.cpp` | 两处调用传入 `g_configEngine`（行数不变，246 行） |
| `tests/test_chemistry.cpp` | 新增第 9 节缓存断言（+39 条） |
| `README.md` | 功能列表、技术要点、命令行示例与 `--dump-cache-stats` 说明段 |
| `AGENTS.md`、`devlog/{dailyplan,milestone,generalplan}.md` | 进度、行数、测试数、缓存契约与技术债更新 |

## 8. 已知限制

- 只缓存中性结果；离子（`charge != 0`）每次现算一份临时结果，频繁切换氧化态时仍有计算开销
  （当前量级可接受；将来若成瓶颈可加小容量 LRU）。
- 引擎持有 `ElementDatabase` 的引用，缓存条目存的是 `meta` 的值拷贝；若未来实现运行时热重载
  元素库，必须同步重建引擎（当前数据只在启动时加载一次）。
- 返回值版本 `compute` / `computeByZ` 仍按值拷贝整份结果；新的热路径请用 `getCachedByZ` 取指针，
  不要用返回值版本。
- `--dump-cache-stats` 的耗时随机器与负载浮动（实测单次执行约 0.2 ms 总耗时），只用于量级参照，
  不作为严格性能断言。
- 本环境无显示服务器，未截 GUI 截图；界面预期见 §6。

## 9. 提交建议（已按此提交）

```bash
# main
git add src/chemistry/electron_config.h src/chemistry/electron_config.cpp \
        src/app/app_state.h src/app/cli.cpp \
        src/ui/periodic_table.h src/ui/periodic_table.cpp \
        src/ui/energy_diagram.h src/ui/energy_diagram.cpp \
        src/ui/atom_view_2d.cpp src/ui/control_panel.cpp src/main.cpp \
        tests/test_chemistry.cpp README.md AGENTS.md \
        devlog/dailyplan.md devlog/milestone.md devlog/generalplan.md
git commit -m "perf(chemistry): 中性排布缓存（119 格固定数组、getCachedByZ 指针稳定）与 --dump-cache-stats"
# devlog 分支（worktree ../molecule-viewer-devlog）
git add principles/day37-配置缓存与性能.md releasenotes/day37-配置缓存与性能.md README.md
git commit -m "docs(day37): 配置缓存与性能原理、发布说明与索引"
```

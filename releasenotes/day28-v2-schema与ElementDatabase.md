---
version: pending
day: 28
title: 化学规则引擎起步：schema v2 与 ElementDatabase
---

## 新增

- **新化学模块 `src/chemistry/` 立起来了**（阶段 B 第 1 天），不依赖 OpenGL / GLFW / ImGui / glm：
  - `orbital_state.h`：`OrbitalState{ml, spinUp, spinDown}`；
  - `element_database.{h,cpp}`：`ElementMeta`、`IonInfo`、`Subshell`、`ExceptionPatch`、
    `ElementDatabase`（`loadFromFile` / `findByZ` / `findBySymbol` / `parseInput` /
    `exceptionsFor` / `categoryOf`）与 `activeDatabase()`。
- **schema v2 数据文件 `assets/data/elements.v2.json`**：过渡版 10 条代表元素
  （H、He、C、N、O、Na、Cl、Cr、Cu、Fe）+ Cr/Cu 两条例外补丁。
  不再存 `subshells` / `category`；新增 `electronegativity` / `covalent_radius` /
  `vdw_radius`（可为 `null`）/ `common_oxidation_states`；保留 `atomic_mass` /
  `neutron_count` / `cpk_color` / `common_ions`。
- **过渡调试命令 `--dump-element <符号>`**：直接读 `elements.v2.json` 打印
  `Z=… period=… group=… block=… en=… cov=… vdw=… ox=…`（缺失值显示 `-`），D33 删除。
  例：`--dump-element O` → `Z=8 period=2 group=16 block=p en=3.44 cov=0.66 vdw=1.52 ox=-2,-1`。
- **第 3 组 CTest `chemistry_data`**（`tests/test_chemistry.cpp`，142 条断言）：
  字段读取、缺失值为 `nullopt`、`"O"`/`"o"`/`"8"` 解析、分类推导与旧字符串一致、
  12 类坏数据被拒且报错定位到 `elements[i].字段` / `exceptions[Z][k].字段`、
  加载失败不破坏已加载数据。

## 改进

- 加载器逐字段校验更严：`Z`/`symbol` 唯一性、`group` 1..18、`block` 与位置自洽、
  `common_oxidation_states` 严格升序去重、`cpk_color` 三个 0..1 数、离子电价不重复。
- `categoryOf()` 按 block / group / period / Z 推导，旧 36 元素的分类字符串不变。

## 修复

- 无（数据层新增，旧界面与旧 `elements.json` 路径完全未动）。

## 已知限制

- `elements.v2.json` 只有 10 条代表元素；完整 118 条在 D32 生成（`--validate-elements` 亦在 D32 加入）。
- 电子排布计算（填充/例外/轨道展开）在 D30–D31 加入；`--dump-element` 目前只打印静态字段。
- 旧界面仍读 `elements.json`（v1），与 v2 并存到 D33 切换。

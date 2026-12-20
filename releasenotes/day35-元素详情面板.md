---
version: pending
day: 35
title: 第 35 天 · 元素详情面板
---

## 新增

- 周期表选中元素的**详情区补全完整静态属性**：英文名、原子序数、原子量、中子数、周期 / 族 / 区块 / 分类、电负性（Pauling）、
  共价半径、范德华半径、常见氧化态；缺失值统一显示 `-`（如 He 的电负性、无氧化态元素的氧化态）。
- 离子按钮改由 **`common_oxidation_states`** 生成，标注 `Common oxidation states (ionic schematic)`；
  `Atom` 按钮 + 每个常见氧化态（如 `Fe2+`、`Fe3+`；`Cl-` … `Cl7+`）切换 `atom.charge`，无氧化态元素显示 `(none listed)`。
- 详情区继续显示当前电荷对应的 `electrons`、排布式（`configText`）、`shells`；只有 `common_ions` 登记了正半径的离子才显示
  `ionic radius  … pm   (Shannon 1976, CN=6)`；排布无效时红字显示 `invalid: …` 与电子数 / 电荷。

## 改进

- 选中态由 `atom.charge` 反查，不另存索引：用 `+` / `-` 调到氧化态列表外的电荷时按钮全部熄灭，不会误亮。
- 中性原子不再显示 `charge +0`（离子态才显示 `electrons N    charge +k`）；`fill order` 只在原子状态且与书写顺序不同时显示。
- 详情字段与 `--dump <symbol>` 报告同源（`ElementMeta` + `ElectronConfigResult`），不拼化学字符串。

## 已知限制

- 本环境没有显示服务器，未截 GUI 截图；O / He / Fe / Cr / Cl 的预期显示内容写在原理文档 §6.2，供自行核对。
- 中文名 `name_cn` 不进 UI（ImGui 默认字体无中文字形）。
- 氧化态按钮只是示意：有按钮不代表 `common_ions` 登记了半径（如 `Cr6+` 切换后不显示 `ionic radius`）；半径固定为 Shannon CN=6。
- 本日版本号仍为 `0.4.0`，阶段 C 收口（D38）时统一升 `0.5.0` 并回填发布说明。

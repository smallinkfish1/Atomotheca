---
version: 0.4.0
day: 33
title: 第 33 天 · 旧模块切换与阶段 B 收口
---

## 新增

- **界面与命令行全部切到新化学引擎**（阶段 B 收口）：场景、2D 玻尔视图、能级图、周期表、
  控制面板、分子渲染与 CLI 不再使用旧 `orbital/element.*`（36 元素），统一读 schema v2 的
  `assets/data/elements.json`（**118 个元素** + 20 条例外补丁）。
- **`--dump <symbol>` 改为统一元素报告**：静态字段新增 `electronegativity`、`covalent radius`、
  `vdw radius`、`oxidation states`（缺失显示 `-`），并打印电子数、排布式 `config`、壳层次数、
  按书写顺序的 `subshells` 条带图（`[====..]`）与每个常见离子的半径/电子数/排布式/壳层。
  例：`--dump O`、`--dump Au`、`--dump Og`（118 个元素均可查）。
- **启动摘要行改为** `element database: 118 elements  |  example O: 1s2 2s2 2p4`。
- 版本号升级为 **`0.4.0`**。

## 改进

- `--dump-table` 因数据库扩到 118 元素，现在打印 1–7 全部周期（第 6/7 周期的 f 区按 `group = 3`
  占位显示，如 `Cs Ba La Hf Ta …`、`Fr Ra Ac Rf Db …`；镧系/锕系两行单列在下一阶段补齐）。
- `--dump-levels`、`--dump-shells`、`--dump-atom3d`、`--dump-crystal`、`--dump-transition`
  输出格式保持不变，数据来源切换到新引擎（离子的排布、壳层、HOMO 与激发目标统一走新计算）。
- 元素分类改由 `categoryOf()` 按 block / group / period / Z 推导，不再存在数据文件里；
  加载器逐字段校验并在报错中定位字段/下标。
- 旧模块 `src/orbital/element.{h,cpp}` 已删除，`src/orbital/` 只保留电子云与轨道形状两个纯数学模块；
  `src/chemistry/` 保持不依赖 OpenGL / GLFW / ImGui / glm。

## 修复

- 离子排布结果在总电子校验失败时也保留实际电子数：`applyIonCharge` 先写 `totalElectrons`
  再做 `total != Z − charge` 校验，非法输入（如 `Fe²⁷⁺`，剥光后电子数无法为负）仍返回
  `valid=false`，但结果里的电子数不会丢失或错位。

## 已知限制

- **`--dump` 报告格式已变化**（字段增多、subshells 条带图、离子行排版），按旧版逐行解析的脚本需更新。
- **移除过渡命令**：`--dump-element`、`--dump-aufbau`、`--dump-config`、`--validate-elements`
  已删除，分别由 `--dump`（统一报告）与 `ctest` 取代。
- 周期表仍是 18 列 × 7 行布局：118 个元素都能选中和计算，但镧系/锕系未单独成两行，
  第 6/7 周期第 3 格显示 La/Hf、Ac/Rf（下一阶段 D34 处理）。
- 离子排布暂时由 D33 过渡适配 `applyIonCharge` / `computeIonConfig` 提供；
  `ElectronConfigEngine::compute(..., charge)` 对 `charge != 0` 仍返回 invalid，D36 并入后删除适配层。
- 电子排布配置暂无缓存（每次现算，D37 加入）；能级图结构待阶段 D 重写。

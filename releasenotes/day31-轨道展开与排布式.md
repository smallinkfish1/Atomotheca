---
version: pending
day: 31
title: 化学规则引擎第 4 天：轨道展开（泡利 + 洪特）与 ASCII 排布式
---

## 新增

- **轨道展开**：`ElectronConfigResult.subshells[].orbitals` 按泡利不相容 + 洪特规则填入
  `2l+1` 个 `OrbitalState`：`single = min(e, 2l+1)` 个先单占 `spinUp`，余下 `pairs = e - single`
  在前 `pairs` 个轨道补 `spinDown`；`ml` 从 `-l` 递增到 `+l`。
  - Fe 3d6 → `ud u u u u`；Cr 3d5 → `u u u u u`；Cu 3d10 → 五个 `ud`；O 2p4 → `ud u u`。
- **ASCII 排布式字符串**：`configText` / `configAscii`（同值），按「n 升序、同 n 按 l 升序」
  拼接只含 `electrons > 0` 的亚层，如 `1s2 2s2 2p6 3s2 3p6 3d6 4s2`（纯 ASCII，无上标）。
  `subshells` 列表仍按 rank 排（4s 在 3d 前）——两种顺序并存，分别服务能级图与显示。
- **`--dump-config` 扩展**：首行追加 `config=…`，表格新增 `orbitals` 列（ASCII `u / d / ud`）；
  **`--dump-element`** 行尾追加 `config=…`。

## 改进

- `chemistry_data` 断言 302 → 831 条：覆盖 O/Fe/Cr/Cu/N/He/Na/Cl 的字符串与箭头；
  对已加载的每个元素检查 `orbitals.size() == 2l+1`、`ml` 顺序、不出现只填 down、
  `Σ(up+down) == electrons`、壳层和 == Z、字符串纯 ASCII。

## 修复

- 无（纯引擎计算与过渡命令输出；旧界面与旧 `--dump*` 不变）。

## 已知限制

- 离子排布（`charge != 0`）仍返回 invalid（D36）；配置缓存 D37；
  `elements.v2.json` 仍只有 10 条代表元素（D32 补齐 118）。
- `--dump-config` / `--dump-element` 是过渡命令，D33 并入新的 `--dump` 后删除。

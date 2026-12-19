---
version: pending
day: 30
title: 化学规则引擎第 3 天：电子填充、例外补丁与壳层汇总
---

## 新增

- **`src/chemistry/electron_config.{h,cpp}`**：电子排布计算的前 4 步跑通：
  - `SubshellResult` / `ElectronConfigResult` / `ElectronConfigEngine` / `computeElectronConfig`；
  - 按 `aufbauSubshells()` 的 rank 顺序填充（`take = min(剩余, 容量)`），再按 `(n, l)` 应用
    `exceptions[Z]` 补丁覆盖电子数，校验总电子 == Z 后按 `n` 汇总 `shellElectrons[1..7]`；
  - `valid=false` 时 `error` 给出英文 ASCII 原因（`unknown element: Xx`、`total 25 != 24`、
    `exception patch 7f matches no Aufbau subshell` 等）。
- **过渡命令 `--dump-config <符号>`**（D30–D32 用，D33 删除）：打印总电子数、壳层汇总与
  按 rank 升序的占据亚层表。例：`--dump-config Cr` → `Cr Z=24 total=24 shells=2,8,13,1`。

## 改进

- `chemistry_data` 测试由 238 条断言增至 302 条：覆盖 O/8/o、Fe、Cr、Cu、He/C/N/Na/Cl 的
  亚层与壳层；未知输入 `Xx`/`9`/空串/0/999 均为 invalid 且不崩；`computeElectronConfig`
  依赖 `activeDatabase()`；把 Cr 的补丁 3d 改写成 6（总数 25）可复现 `total 25 != 24`。

## 修复

- 无（纯新增；旧界面与旧 `elements.json` 路径未动）。

## 已知限制

- `charge != 0`（离子排布）尚未实现：显式返回 invalid，提示 `scheduled D36`，不会静默按中性原子返回。
- 轨道展开（泡利 + 洪特）与 ASCII 排布式字符串、配置缓存在 D31 / D37 加入；
  `elements.v2.json` 仍只有 10 条代表元素（D32 补齐 118）。

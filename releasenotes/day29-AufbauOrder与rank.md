---
version: pending
day: 29
title: 化学规则引擎第 2 天：AufbauOrder 与 rank
---

## 新增

- **`src/chemistry/aufbau_order.{h,cpp}`**：19 个亚层的填充顺序由规则生成，不手写：
  - `aufbauSubshells()`：枚举 `(n, l)`（`n=1..7`、`l<n`），按 `(n+l, n, l)` 升序排序，
    取到累计容量恰好 118 为止；返回函数内 `static const` 表的 `const` 引用（只构建一次）；
  - `capacityOfL(l)`：`2(2l+1)`（`s=2, p=6, d=10, f=14`）；
  - `shellCapacity(n)`：`2n²`（`2, 8, 18, 32, 50, 72, 98`）。
- **过渡调试命令 `--dump-aufbau`**（D29–D32 用，D33 删除）：打印 19 行
  `rank / subshell / capacity / cumulative` 表；无需参数、不读数据文件、不开窗口。
- **`chemistry_data` 测试扩展**：142 → 238 条断言，覆盖 19 项顺序（前 10 项
  `1s 2s 2p 3s 3p 4s 3d 4p 5s 4d`）、rank 连续 0..18、容量总和 118、
  `rank(4s) < rank(3d)`、末项 `7p`、连续 1000 次调用返回同一地址、容量辅助函数。

## 改进

- 填充顺序与容量成为**规则**而非数据表：后续电子填充（D30）、轨道展开（D31）
  与能级图都从同一份 `aufbauSubshells()` 取顺序，不再各自维护顺序表。

## 修复

- 无（纯新增规则模块；旧界面、旧 `elements.json` 与全部既有 `--dump*` 输出不变）。

## 已知限制

- 目前只有顺序与容量，**不做电子填充与例外补丁**（Cr 3d5 4s1 等 20 个例外在 D30 处理）。
- `--dump-aufbau` 是过渡命令，D33 会并入新的统一化学报告并删除。

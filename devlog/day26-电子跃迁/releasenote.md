---
version: pending
day: 26
title: 电子跃迁示意：能级图点击激发、吸收与回落、光子颜色
---

## 新增

- **能级图可点击激发**：最高占据亚层（HOMO）之上会补出最多 3 个空亚层
  （标 `(excitation target)`），点任一方框就激发一个电子。
  悬停即显示即将发生的跃迁与波长、波段、是否可见。
- **三段式跃迁演示**：吸收 500 ms（向上虚线箭头、电子出现在目标层）→
  回落 500 ms（向下实线箭头、发光）→ 自动回到基态。
  只允许单电子跃迁，新的点击直接替换旧的，不叠加。
- **三处联动**：
  - 2D 玻尔视图（`V`）电子在吸收阶段从 `from` 层跳到 `to` 层，目标层用光子色高亮；
  - 3D 原子模型（`A`）在回落阶段对应壳层按光子颜色闪光一次；
  - 能级图底部显示光子色块、`ABSORB/EMIT  from -> to  能量 eV  波长 nm  波段`。
- **波长 → 颜色**：380–780 nm 八节点色带（656 nm 落在纯红段）；
  紫外/红外返回白色并标注 `(non-visible)`，不误导为可见颜色。
- **跃迁数据** `assets/data/transitions.json`：7 条示意谱线（He / Li / O / Na / Mg / K / Ca），
  只存低能→高能（吸收方向），`note` 必填并注明示意；类氢体系
  （H / He⁺ / Li²⁺）走 Rydberg 公式现算，不查表。
- **`--dump-transition <符号> [电荷] [from to]`**：默认列出 HOMO → 前 3 个空亚层的
  参考波长；给两个亚层名（如 `--dump-transition H 0 2p 3s`）可单查一对。
- **新文件**：`src/app/excitation.h/.cpp`（相位状态机与 `displayedShells()`）、
  `assets/data/transitions.json`。

## 改进

- `src/orbital/element.*` 新增：`isHydrogenLike()`、`hydrogenWavelengthNm()`、
  `transitionWavelengthNm()`、`wavelengthToRgb()`、`isVisibleWavelength()`、
  `wavelengthBandName()`、`highestOccupied()`、`excitationTargets()`、
  `parseSubshell()`、`TransitionDatabase`（逐字段校验，拒绝反向/重复/缺 note/非正波长）。
- **全部控制台输出改为英文 ASCII**（用户要求，避免不同终端/CI 编码造成乱码）：
  涉及 `main.cpp`、`cli.cpp`、`scene.cpp`、`input.cpp`、`crystal_loader.cpp`、`file_dialog.h`、
  `molfile.h`、`cloud.cpp`、`shape.cpp`、`element.cpp`、`shader.h`、`renderer.cpp`、
  `atom_scene.cpp`、`ionic_scene.cpp`、`energy_diagram.cpp`、`periodic_table.cpp`、`control_panel.cpp`。
  `describe*` 报告不再打印中文 `nameZh`（字段仍保留在 JSON 中）。
- 能级图 ASCII（`--dump-levels`）追加虚拟目标行与 `(excitation target)` 标注；
  说明波长来源（Rydberg / transitions.json）。
- `LevelRow` 增加 `virtualTarget`；`EnergyDiagramState` 增加 4 秒的点击失败提示 `lastHint`。
- 3D 壳层绘制把 `o_alpha` / `o_rim` 的设置移入逐层 `setupShell`，用于单层闪光。

## 修复

- `excitationTargets()` 第一版按「亚层行是否存在」筛选目标，导致
  `Na+` 的 3s（0 电子、行仍保留）被跳过、默认表从 3p 开始；
  改为跳过「有电子的亚层」，Na⁺ 与能级图的可点集合一致。
- 能级图吸收阶段的目标虚拟行会被 `dim` 分支整个跳过（不画电子），
  修正为：当前正在填充的目标行即使原本是虚拟目标也按正常行绘制。
- `--dump-transition` 的可选电荷只接受**整词整数**，避免 `2p` 被误解析为电荷 2。

## 已知限制

- 界面点击只支持 **HOMO → 上方空亚层** 的单电子跃迁；不能从已激发的 2p 再点到 3s，
  不支持多电子同时激发（按计划简化）。
- 非类氢元素只有 `transitions.json` 里的 7 条示意值，其余跃迁会提示
  `no reference wavelength` 而不启动。
- 不实现选择定则（Δl=±1 等），类氢 2s→3p 与 2p→3s 得到同一波长。
- 波长色带为示意近似，不是光谱数据库；数据值均为示意值，不是精确光谱计算。
- **本日未截屏、未做真机点击验证**（按用户要求，避免打扰）；GUI 联动的预期结果
  写在 `使用说明` §五.7。Web / wasm 仍未实测。
- 本日**不发版**：`version: pending`。阶段 A 收口（D27）时与 D25 一起回填为 `0.3.2`。

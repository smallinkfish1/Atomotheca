---
version: pending
day: 25
title: 离子晶体：NaCl 与 2×2×2 小晶格
---

## 新增

- **离子晶体视图**：按 `I`（或面板 `Show ionic crystal`）把画面从分子切换到
  一块 NaCl 晶体。和 3D 原子模型互斥（同一处入口处理），因为它们都摆在原点。
- **真实离子半径比例**：Na⁺ 102 pm、Cl⁻ 181 pm，直接取第 22 天录入的
  Shannon 六配位值，比例不动。两者之和 283 pm 与晶格里的 Na–Cl 距离
  282 pm（a/2）几乎相等 —— 画面上离子球几乎相切。
- **两种规模**：`Repeat` 1..3，1 = 1×1×1（8 个离子），2 = 2×2×2（64 个），
  3 = 3×3×3（216 个）。整块晶体一批画完（1 次 `glDrawElementsInstanced`）。
- **`Ion radius` 滑杆**（0.35–1.10）：默认 1.00 是真实比例；
  调到 0.5 左右球缩下去，立方交替的晶格结构就露出来了。
- **`--dump-crystal <晶体名> [复制次数]`**：晶格常数、位点数、每种离子的
  半径与个数、最近邻距离与配位数、前三层近邻壳层表、世界比例与包围盒。
- **数据文件**：`assets/data/crystals/index.json`（清单）+
  `assets/data/crystals/nacl.json`（a = 564 pm，4 个 Na⁺ + 4 个 Cl⁻）。

## 改进

- `scene::SphereInstance` 从 `atom_scene.h` 提到 `scene/sphere_instance.h`：
  现在有两个场景（原子模型、晶体）往渲染层吐球，字段布局只该有一份定义。
- `setupAtomVAO()` 抽成 `setupInstanceVAO(vao, vbo)`，原子与晶体各建一对，
  共用同一份球网格；绘制侧抽出 `drawInstanceBatch()`，光照参数不再复制两份。
- `scene::moleculeHidden()` 增加第四个条件（晶体开着），拾取、标签、渲染
  仍然共用同一个判断。
- `takeOptionalCharge()` 改名 `takeOptionalInt()`：`--dump-crystal` 的复制次数
  用的是同一套「可选整数」解析。
- 控制面板 `ATOM MODEL` 的勾选框改为走 `setAtomModelVisible()`，
  与晶体互斥才真正成立（之前只有按键做了互斥）。
- 键位表增加 `I | ionic crystal`。

## 修复

- `--dump-crystal nacl 0` 曾静默退回晶体文件里的默认值；现在复制次数的
  哨兵值改为 `-1`，显式写 `0` 会报「只能取 1..3」。
- `neighborShells()` 第一版把「够数了就停」放在循环开头，导致最后一个壳层
  的 `count` 永远停在 1（配位数打印成 `x1` 而不是 `x6`）。已改为只在
  「开新壳层」时判断上限。

## 已知限制

- 只有一种晶体；只支持正交晶格（斜方/六方要等 D28 补 α/β/γ）。
- 2×2×2 不做周期边界去重（NaCl 的位点恰好不重复；别的晶体会有）。
- 没有晶格线框、没有键、不能点选离子（拾取仍只认分子里的原子）。
- 离子半径在 `commonIons` 里查不到时用 120 pm 占位，`--dump-crystal`
  会标 `(estimated)`。
- 只验证了静态画面与负向验证（关掉深度测试立刻前后错乱）；旋转过程
  与 Web（wasm）构建未实测。
- 本日**不发版**：`version: pending`。阶段 A 收口（D27）时与 D26 一起
  回填成 `0.3.2`。

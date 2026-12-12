# Atomotheca 开发计划 v2.1（第 22 天起）

> 本文件替代 `plan1.md` 第 5 节的执行顺序，改为按天推进。
> `plan1.md` 的架构分层、接口契约、数据格式、验证策略继续有效，作为参考资料保留。
> 什么时候开始：对我说「开始第 22 天」。
>
> **v2.1 修订日期：2026-12-12。** 修订原因：v2.0 的「基线」是按第 21 天重构**之前**的代码写的，
> 逐条核对后发现 4 处与仓库实况不符（见 §1.3）。本版把基线改对，并吸收四项待决事项的结论（见 §0.1）。
>
> **同日 20:40 复核**：Day 21 代码已拆成 6 个 commit 推送 `main`（`571230b`…`74a2cff`），
> 但 `devlog/day21-架构拆分/` 与两份 plan 文档仍未被 git 跟踪，`v0.3.0` tag 未打。
> 状态核对表见 §16（16.1 已完成 / 16.2 待办 + 现状快照）。

---

## 0. 一句话结论

第 22–49 天，共 **28 天、5 个阶段**，每个阶段最后一天做收口（小步重构 + 文档 + 发版）。
阶段顺序：**原子/离子补完 → 晶体 → 分子编辑器 → Vim UI → 收尾**。

### 0.1 v2.1 的四个决定

| # | 事项 | 结论 |
|---|---|---|
| 1 | 阶段 A 的范围 | **扩到 6 天（D22–D27）**。插一天专做「3D 原子核 + 电子壳层」，后续阶段整体后移一天 |
| 2 | 新代码往哪层放 | **新增 `data/` `scene/` `editor/` 三个目录，与现有 `app/ render/ ui/ orbital/` 并存**；不重排已落地的代码 |
| 3 | 非发版日的 `releasenote.md` | **每天都写**，非发版日 front matter 填 `version: pending`；`build.yml` 不动 |
| 4 | 版本号 | **暂不决定**，D27 收口前再定（见 §14，两个方案都已列出） |

### 0.2 v2.1 改了什么

| 位置 | v2.0 写的 | v2.1 改成 | 依据 |
|---|---|---|---|
| §1.1 | 「2D 原子视图、3D 原子核、离子编辑：可用」 | 标记为**不存在**，列为 D23 / D24 的新建内容 | `grep proton\|nucleus\|neutron src/` 零命中；无玻尔视图、无壳层 |
| §1.2 T1 | `main.cpp` 88 KB / 约 2200 行 | **368 行**（第 21 天已拆完） | `wc -l src/main.cpp` |
| §1.2 T3 | 「面板与场景直接调 GL」 | 大部分已偿还：`ui/`、`app/` 零 GL 调用；仅剩 `MeshId` 与实例化 | `grep '\bgl[A-Z]' src/ui src/app` 零命中 |
| §3 起 | D22–D48（27 天） | **D22–D49（28 天）**，阶段 A 多一天 | §0.1 决定 1 |
| 各收口日 | 「`main.cpp` 比 D21 少 300 行」/「< 600 行」 | 改为单调递减阶梯 368→300→280→250→200→150（§10.1） | 两条旧标准互相矛盾（300 减完是 68 行，却要求 D44 只到 600） |
| D24 / D27 | `compounds/nacl.json` 与 `crystals/nacl.json` 两份数据 | **只保留 `crystals/nacl.json`**；D25 先写最小 loader，D28 在原 loader 上加角度与校验 | 同一份 NaCl 写两套格式必然后面对不上 |
| §9 | 「每天 `releasenote.md`」 | 补 `version: pending` 规则 | §0.1 决定 3 |
| §16 | 「D22 开始前的三件事」 | 改为**状态核对表**（已完成 / 待办 + 现状快照），随每次复核更新 | Day 21 代码已于同日提交，原待办 1 已失效 |

---

## 1. 基线：第 21 天结束时**实际**有什么

> 这一节的每个数字都是从仓库里跑命令得到的，不是估的。改动前先复核一遍。

### 1.1 已具备的能力

| 能力 | 主要代码位置 | 状态 |
|---|---|---|
| 球棍 / 空间填充、相机、拾取、双光源 | `render/renderer.cpp`（第 21 天已从 `main.cpp` 迁出） | 稳定 |
| .mol / .pdb 解析、无键表时按共价半径推断 | `molfile.h`、`molecule.h` | 稳定 |
| 拖拽 + 系统文件对话框打开 | `file_dialog.h`、`path_utils.h` | 稳定 |
| 元素库（36 元素，H–Kr） | `orbital/element.*`、`assets/data/elements.json` | 稳定 |
| 电子排布、能级顺序、离子排布推算 | `orbital/element.*` | 稳定 |
| 周期表面板（含 `commonIons` 离子按钮） | `ui/periodic_table.*` | 可用 |
| 2D 能级图（含离子态） | `ui/energy_diagram.*` | 可用 |
| s / p / d 轨道、九种形状、逐瓣索引 | `orbital/shape.*`、`ui/orbital_panel.*` | 可用 |
| 电子云点云（径向 CDF + 拒绝采样 + 相位两色） | `orbital/cloud.*`、`ui/cloud_panel.*` | 可用 |
| **2D 玻尔原子视图** | — | **不存在** |
| **3D 原子核（质子/中子）** | — | **不存在** |
| **电子壳层（半透明球壳）** | — | **不存在** |
| **`AtomState` 单一状态** | — | **不存在**；`z`/`charge` 存在 `ui::PeriodicTableState` 里，`orbital`/`cloud` 各自有状态结构 |

> 「离子编辑」现在只是**周期表里的离子按钮**：`PeriodicTableState::ionIndex` 决定 `selectedCharge()`，
> 能级图跟着走。没有 `+` / `-` 键，也没有 3D 侧的任何变化。v2.0 说它"可用"，只对了一半。

### 1.2 代码规模与结构（第 21 天收口后）

```
src/main.cpp            368   窗口 / ImGui 初始化 / renderFrame 调度 / 清理
src/app/app_state.h     165   全部全局状态与常量（C++17 inline 变量）
src/app/camera.h         72   相机
src/app/scene.h/.cpp  61/201  加载文件、原子半径、键模型、邻居键角
src/app/input.h/.cpp  18/277  GLFW 回调 + 射线拾取
src/app/cli.h/.cpp    30/376  --help / --version / 五个 --dump
src/render/renderer.h/.cpp 55/697  着色器 + uniform + 网格上传 + 三阶段绘制
src/ui/control_panel.h/.cpp 22/375 主面板 + 3D 标签
src/ui/periodic_table.h/.cpp       周期表
src/ui/energy_diagram.h/.cpp       能级图
src/ui/orbital_panel.h/.cpp        轨道面板
src/ui/cloud_panel.h/.cpp          云面板
src/orbital/element.h/.cpp         数据层（无 GL）
src/orbital/shape.h/.cpp           轨道形状几何（无 GL）
src/orbital/cloud.h/.cpp           点云采样（无 GL）
```

依赖方向：`main → {render, ui} → app → orbital`。`grep -rnE "^[[:space:]]*#[[:space:]]*include[[:space:]]*<glad" src/`
恰好 **3 行**（`main.cpp`、`shader.h`、`renderer.cpp`）。

### 1.3 技术债（按偿还时间排序，v2.1 修正）

| # | 债务 | 现状（实测） | 偿还点 |
|---|---|---|---|
| T1 | `main.cpp` 仍承担调度 | **368 行**，五段职责挤在 `renderFrame` | 每阶段收口各搬一块，D49 总收口 |
| T2 | 原子状态散落 | `z`/`charge` 在 `PeriodicTableState`，`orbital` 在 `OrbitalState`，`cloud` 在 `CloudState`，没有「当前看的是哪个原子」的统一表达 | **D23** 收拢为 `AtomState` |
| T3 | 渲染无抽象 | **大部分已还**：`ui/`、`app/` 零 GL 调用。仅剩「网格靠 `Resources` 函数内 static 持有、没有 `MeshId` 句柄、没有实例化」 | D28 起引入 `MeshId`，D47 统一 |
| T4 | 透明排序按对象距离 | 轨道/云/壳层同屏时偶发层次错误；每瓣分背面正面两次画是手写补丁 | D24 引入分层批次，D47 统一 |
| T5 | 元素数据不完整 | 36 元素只有 11 个字段；**`neutronCount` / `ionicRadiusPm` / `block` 全缺**；`commonIons` 是纯整数数组 | **D22** |
| T6 | 面板间靠全局状态通信 | 能级图读 `PeriodicTableState::selectedCharge`，轨道/云各自有状态，改元素时容易不同步 | D23 收拢为单一 `AtomState` |
| T7 | 无自动化测试 | 没有 `tests/` 目录，`CMakeLists.txt` 里没有 `enable_testing()`；数据层只靠 `--dump` 目测 | D22 起补断言，D27 挂 CTest |

---

## 2. 五个决定计划形状的判断

**判断一：离子化合物放在原子阶段末尾，不放到晶体阶段。**

NaCl 的离子对展示只需要「离子 + 距离 + 半径比」，用不上完整的晶格体系。先做它，
能在 D25 就看到「离子半径比例正确」的成果；同时它产出的 `IonSpecies`（元素 + 电荷 + 半径 + 颜色）
正好是 D28 晶体位点的数据单元。顺序反过来，就要先写一套晶格代码才能看到两个球。

**判断二：每 5–7 天一个阶段，最后一天收口。**

功能日和收口日分开，避免「边加功能边重构」导致当天无法验证。收口日只做三件事：搬代码、补文档、打 tag。
搬代码的量控制在「当天能编译通过并跑完回归」的范围内。

**判断三：`main.cpp` 分五次拆，不一次拆完。**

每次只搬走「本阶段新增的那部分状态和面板」，旧代码不动。好处是任何一天出问题，
回退范围只有一天；坏处是中期会有一段「新旧并存」的过渡期，可以接受。

**判断四（v2.1 新增）：2D 与 3D 是两件没做过的事，不是"加固"。**

v2.0 按「已有 2D/3D，只需收拢状态」排的 D23，实际 `grep` 出来一个都没有。
所以「AtomState 收拢」与「2D 玻尔视图」挤在 D23，「3D 核 + 壳层」单独占 D24。
D23 是全阶段最重的一天，**允许溢出到 D24**（D24 溢到 D27 收口日缓冲），不压缩验收。

**判断五（v2.1 新增）：新目录只装新东西。**

`data/` `scene/` `editor/` 只放 D22 以后新写的代码，`app/ render/ ui/ orbital/` 原地不动。
理由是第 21 天刚做完一次全量搬迁，隔一天再来一次「按 plan1 六层重组」，
会让「输出逐字相同」这个验收标准失去意义（两天的改动混在一起，出问题定位不到哪一天的）。
真正的六层重组留到 D49 总收口，那时有完整回归手段。

---

## 3. 阶段总览

| 阶段 | 天数 | 主题 | 版本 | 收口日 |
|---|---|---|---|---|
| A | D22–D27 | 原子与离子补完 | v0.3.x（待定，见 §14） | D27 |
| B | D28–D33 | 晶体与晶胞 | v0.4.0 | D33 |
| C | D34–D40 | 分子编辑器 | v0.5.0 | D40 |
| D | D41–D45 | Vim 风格 UI | v0.6.0 | D45 |
| E | D46–D49 | 收尾与 v1.0.0 | v1.0.0 | D49 |

节奏假设：每天 1–2 小时。标「1 天」的日子如果没做完，顺延一天，**不压缩验收标准**；
阶段末的收口日可以吸收 1 天溢出。

工作量合计约 24.5 个工作日，排在 28 个日历天里，留出 3.5 天缓冲。按每天 1–2 小时算，实际跨度约 6–7 周。

---

## 4. 阶段 A：原子与离子补完（D22–D27）

**阶段目标**：把「选元素 → 看 2D/3D → 加减电子 → 看离子化合物 → 看一次跃迁」串成一条不断裂的路径。
**阶段完成定义**：从周期表点 O，切 3D 看核与壳层，再切 2D，减两个电子得到 O²⁻，再打开 NaCl 看到 8 个离子（可扩到 64 个）；全程不需要重启程序。

### D22 数据层对齐与补全

- **目标**：让元素数据支撑后面的 2D 标注、3D 核、离子半径、跃迁演示。
- **涉及**：`assets/data/elements.json`、`src/orbital/element.h/.cpp`、`src/app/cli.cpp`（`--dump`）
- **现状核查结论（已做过，不必重做）**：36 元素、11 字段；`category` 已存在（8 个英文 slug），
  **不需要新增**；`commonIons` 是 `[2,3]` 这种纯整数，需要升级为对象数组。
- **做法**：
  1. `commonIons` 从 `[2, 3]` 升级为 `[{ "charge": 2, "radiusPm": 78, "nameZh": "亚铁离子" }, ...]`。
     一次到位，不做「先加字段再改结构」两遍。
  2. 新增 `neutronCount`：取最常见同位素，**= 质量数 − Z**（Fe-56→30、Na-23→12、Cl-35→18）。
     在前端注释里写清楚「这是最常见同位素，不是平均值」，避免以后有人拿原子量去四舍五入。
  3. 新增 `ionicRadiusPm`：**统一取 Shannon 1976 六配位、高自旋值**。
     写死的参考点：Na⁺ 102、Cl⁻ 181、Fe²⁺ 78、Fe³⁺ **64.5**（不是 plan1 的 65、也不是 plan2 的 64，
     原始值是 64.5，存 `64.5` 并在 `--dump` 里按 `%g` 打印，四舍五入的争议就此消失）。
  4. 新增 `block`（"s"/"p"/"d"/"f"）：由 `subshells` 里最后一个被填充的亚层的 l 决定，
     但**仍然写进 JSON**，不在代码里推算——排布例外（Cr、Cu）会让推算出错。
  5. 校验增加三条：`neutronCount >= 0`、`ionicRadiusPm > 0`、`|charge| <= 8`；
     报错必须带下标，格式沿用现有风格：`elements[25] (Fe): neutronCount 不能为负，得到 -1`。
  6. `--dump <sym>` 增加两行：`neutron count` 与 `ionic radii`（每个常见离子一行）。
- **验收**：
  - `--dump Fe` 显示 `neutron count : 30`，离子段出现 `Fe2+ 78 pm` / `Fe3+ 64.5 pm`。
  - `--dump Na` 显示 `Na+ 102 pm`；`--dump Cl` 显示 `Cl- 181 pm`。
  - 把 Fe 的 `neutronCount` 改成 -1，程序拒绝加载并指出 `elements[25]`；改回 30 后恢复。
  - 36 个元素全都有 `neutronCount` 与 `block`（用一条 `--dump-table` 的附加列或临时断言确认）。
- **预估**：0.75 天（36 条数据要逐条查，比 v2.0 估的 0.5 天多）
- **备注**：不引入新依赖，仍然只用 nlohmann/json。数据只许写 JSON。

### D23 `AtomState` 收拢 + 2D 玻尔视图

- **目标**：让「当前看哪个原子、看哪个离子、用哪种视图」只有一个来源，并把 2D 视图从零做出来。
- **涉及**：新增 `src/app/atom_state.h`、`src/app/view_mode.h`、`src/ui/atom_view_2d.h/.cpp`；
  改 `ui/periodic_table.*`、`ui/energy_diagram.*`、`ui/orbital_panel.*`、`ui/cloud_panel.*`、`main.cpp`
- **做法**：
  1. `struct AtomState { int z = 8; int charge = 0; ViewMode view = ViewMode::Atom3D; int orbital = 0; int cloud = 0; }`。
     **只存用户选了什么**，派生值现算：电子数 = `z - charge`，排布 = `element.makeIon(charge).subshells`。
  2. `ViewMode { Atom2D, Atom3D }`。切换只改枚举：**不重建网格、不重置相机**。
  3. `PeriodicTableState` 退化为「网格布局 + 选中高亮」，选中结果写进 `AtomState`；
     能级图/轨道/云全部读 `AtomState`，不再各自缓存 `(z, charge)`。
  4. `ui/atom_view_2d.*`：`ImDrawList` 画
     - 中心核：Z 个质子圆点，按六方密堆排（Z 大时退化为「一个圆 + Z 字样」，避免 26 个点糊成一团）；
     - 同心圆：每层一个，半径 `r0 + k·n`；
     - 电子点：每层 `count` 个，在圆周上均匀分布，按层错开相位。
  5. **壳层电子数必须由 `subshells` 按 n 聚合**（不是 2n²），并且与 D24 的 3D 壳层共用**同一个**聚合函数
     （放 `orbital/element.h` 里，返回 `std::array<int,8>` 或 `vector<pair<n,count>>`）。
     理由：4s 填充在 3d 之后，但聚合到层时它属于第 4 层 —— Fe 因此是 (2, 8, 14, 2)，两处各算一遍必然对不上。
- **验收**：
  - O：2 层 (2, 6)；Fe：4 层 (2, 8, 14, 2)；Fe²⁺：3 层 (2, 8, 14)。
  - 2D ↔ 3D 来回切 100 次，`z` / `charge` / `view` 不变，**相机 `yaw/pitch/radius` 逐位不变**（打印出来比）。
  - 周期表选 Fe → 切 3D → 按 `+` 两次，2D 与 3D 都显示 Fe²⁺、24 个电子。
  - 800×600 下 2D 视图与周期表不重叠。
  - **显存验收换成等价可验项**：切换前后打印 `render::` 持有的网格数量与总顶点数，两次必须相同。
    （沙箱无 GL 上下文，显存差值无法实测；这条留给你在真机上补。）
- **预估**：1 天（全阶段最重，允许溢出到 D24）

### D24 3D 原子核 + 电子壳层

- **目标**：3D 侧不再只有轨道和点云，能看到「核 + 层」的玻尔式模型。
- **涉及**：新增 `src/scene/atom_scene.h/.cpp`、`src/data/nucleus_layout.h`（或并入 atom_scene）；
  `src/render/renderer.cpp`（新增壳层与电子球的绘制通道）
- **做法**：
  1. 核布局：质子（`cpkColor` 提亮）/ 中子（灰 `#9AA0A6`），按「中心 1 个 + Fibonacci 球面逐层」摆，
     每层数量按体积正比。**用 Z 做种子**，同一元素每次生成的核形状一致（否则每帧抖动）。
  2. 视觉大小：核半径 ∝ ∛A（真实比例），但**整体再乘一个压缩系数**——Fe（A=56）与 H（A=1）
     真实半径差 3.8 倍，直接画会让 H 的核小到看不见。压缩到 1.6 倍以内，文档写明「非等比」。
  3. 电子壳层：半透明球壳（alpha 0.12）+ 层上电子小球（复用球的球网格，缩放）。
  4. 绘制顺序复用第 21 天的三阶段：**核（不透明）→ 电子小球（不透明）→ 壳层（透明，按距离排序）**。
     壳层**必须不写深度**，否则前面的壳会挡掉后面的壳。
  5. 数据来源：壳层数与非配对数来自 D23 的聚合函数，中子数来自 D22 的 `neutronCount`。
- **验收**：
  - Fe 核 56 个球（26 红 + 30 灰）。这一条同时验证了 D22 的 `neutronCount` 真的被用上了。
  - 壳层数、每层电子数与 2D 视图完全一致（同一个函数，打印出来对比）。
  - 负向验证：故意把壳层放到不透明批次里，画面能明显看出层次错乱；改回来恢复。
  - 帧率：沙箱不可验，只验 draw call 数与顶点数（Fe 的核应该只多 1 个 draw call，说明批处理生效）。
- **预估**：1 天
- **备注**：明确写进文档「这是玻尔示意模型，壳层是球面不是轨道」；不做电子云概率分布（点云已经在 D20 做了）。

### D25 离子化合物：NaCl 离子对与 2×2×2 小晶格

- **目标**：用离子半径和电荷直观展示离子键。
- **涉及**：新增 `src/data/crystal.h`、`src/data/crystal_loader.h/.cpp`（**最小版，只支持立方**）、
  `src/scene/ionic_scene.*`；`assets/data/crystals/nacl.json`；`ui/periodic_table.*` 加入口
- **v2.1 改动**：**不再单独写 `assets/data/compounds/nacl.json`**。v2.0 让 D24 用 `compounds/nacl.json`、
  D27 用 `crystals/nacl.json`，同一份 NaCl 两套格式，到 D28 必然要合并一次。
  这里直接按晶体格式写，D28 只在**同一个 loader** 上加角度校验与归一化，不重写。
- **做法**：
  1. `CrystalSite { std::string element; glm::vec3 frac; int charge; }`；
     `Crystal { name, nameZh, glm::vec3 a,b,c, sites, int repeat; }`（字段沿用 plan1 §6.2）。
  2. `crystal_loader` 最小版：只读 `lattice{a,b,c}`（三个 90° 立方），校验 `frac ∈ [0,1]`，
     报错带 `sites[i]` 下标。角度字段 D28 再加。
  3. NaCl：`a = 564 pm`，4 个 Na 位点 + 4 个 Cl 位点（分数坐标）。
  4. 1×1×1 画 8 个离子；切 2×2×2 按整数平移复制，共 64 个（含边界重复，允许重叠，说明里写清楚）。
  5. 半径按 102 : 181 缩放（来自 D22 的 `ionicRadiusPm`），颜色沿用 CPK 但提高明度差。
  6. 离子本身不透明，避免和轨道混排。
- **验收**：
  - 1×1×1 显示 4 个 Na⁺、4 个 Cl⁻；取胞内一个 Na⁺，6 个 Cl⁻ 距离均为 282 pm（含边界镜像）。
  - 2×2×2 显示 64 个离子，旋转时没有离子穿透（不透明批次 + 深度测试）。
  - 半径比目测正确：Cl⁻ 明显大于 Na⁺。
  - `frac` 写成 1.2 → 拒绝加载并指出 `sites[k]`。
- **预估**：1 天
- **备注**：只做「看得对」。晶格线框、周期边界去重、多晶体库都留给阶段 B。

### D26 电子跃迁示意

- **目标**：让能级图不只是静态排布，能演示「吸收 → 激发 → 回落发光」。
- **涉及**：`assets/data/transitions.json`（新增）、`src/orbital/element.*`（新增读取）、
  `ui/energy_diagram.*`、`ui/atom_view_2d.*`、`scene/atom_scene.*`
- **做法**：
  1. 类氢原子（H、He⁺、Li²⁺）用 Rydberg 公式现算；其他元素查 `transitions.json`，
     字段 `{ z, from:{n,l}, to:{n,l}, wavelengthNm, note:"示意" }`。
  2. 能级图里点某个方框 → 该电子进入激发态，画一条向上的虚线箭头。
  3. 500 ms 后回落，画向下实线箭头；**三处联动**：2D 壳层电子跳层、3D 对应壳层闪一次、能级图箭头翻转。
     （这是阶段 A 扩一天的收益：D24 有了 3D 壳层，才能做三处联动。）
  4. 光子颜色由波长映射到可见光谱；超出 380–780 nm 显示白色并标注「非可见」。
  5. **只允许单电子跃迁**，禁止同时激发两个，避免状态机复杂化。
- **验收**：
  - H 的 2p → 3s：`E3 - E2 = 13.6 × (1/4 − 1/9) = 1.889 eV → 656 nm`，显示红色。
    （656 nm 是 Hα 线；吸收和发射同波长，方向靠箭头区分。）
  - 连续点 10 次不同能级，不崩、不叠加残留箭头。
  - 电子回落完成后，基态排布与 `configurationForCharge` 一致。
  - 跃迁进行中切 2D/3D，状态不丢。
- **预估**：1 天
- **备注**：文档里明确「这是示意，不是光谱计算」；不做多电子耦合、不做选择定则。

### D27 阶段收口：抽离原子场景 + 挂 CTest + 发版

- **目标**：把 D22–D26 新增的状态与场景代码从 `main.cpp` 搬走，把数据层测试挂上 CTest，发版。
- **涉及**：`src/scene/atom_scene.h/.cpp`、`src/data/*`、新增 `tests/test_element.cpp`、
  `tests/test_crystal.cpp`、`tests/CMakeLists.txt`、`CMakeLists.txt`、`CMakeLists.txt` 的版本号
- **做法**：
  1. 把「核网格构建、壳层、轨道/云切换、离子场景」全部搬进 `scene/atom_scene`。
  2. `main.cpp` 只保留「读输入 → 更新 `AtomState` → 调 `atom_scene` → 画面板」。
  3. 测试只链 `data/` 与 `orbital/element.cpp`，**不链 glad / glfw / imgui**，所以无窗口可跑。
     必须覆盖：`Σ subshell.e = Z`（36 元素全过）、`neutronCount >= 0`、`makeIon(Fe,+2)` 电子数 24、
     `makeIon(Fe,+8)` 返回错误、NaCl 位点数 8、Na–Cl 最近距离 282 pm、立方 loader 拒绝 `frac=1.2`。
  4. 写 `devlog/day22-27-原子与离子/`：总览、每天验收记录、已知限制。
- **验收**：
  - `ctest` 全绿（这是项目第一次有 `ctest`）。
  - `wc -l src/main.cpp` **≤ 300**（D21 是 368）。
  - `--dump` 全部输出与 UI 一致；五个 `--dump*` 的旧输出**逐字不变**（回归基线）。
  - 分层检查仍是恰好 3 行 glad include；`grep '\bgl[A-Z]' src/data src/scene` 零命中。
  - 三平台 CI 绿，出 Release。
- **预估**：1 天

---

## 5. 阶段 B：晶体与晶胞（D28–D33）

**阶段目标**：从「一个离子对」扩展到「可切换的五种晶胞」，并处理周期边界。
**阶段完成定义**：`:crystal nacl` / `cscl` / `diamond` / `graphite` / `dryice` 都能在 3×3×3 下流畅显示。

### D28 晶体数据格式补全与加载器加固

- **目标**：把 D25 的最小 loader 补成正式版。
- **涉及**：`src/data/crystal.h`、`src/data/crystal_loader.h/.cpp`、`assets/data/crystals/*.json`
- **做法**：
  1. 补字段：`nameZh / lattice{a,b,c,alpha,beta,gamma} / repeat`。
  2. 分数坐标允许 `1.0`（等价于 0，加载时归一化到 `[0,1)`）。
  3. 先只支持正交与立方（三个角 90°），其余角度直接报错「暂不支持」。
  4. 错误信息统一带 `sites[i]` 下标。
- **验收**：
  - `--dump-crystal nacl` 输出 8 个位点、a = 564 pm。
  - 把某个 frac 写成 1.2，报错指出 `sites[3]`；写成 1.0 被接受并归一化。
  - 五个 JSON 全部能加载。
- **预估**：0.5 天

### D29 晶胞线框与坐标轴

- **目标**：先把「盒子」画对，再往里放原子。
- **涉及**：`src/scene/crystal_scene.*`、`src/render/mesh_factory.*`（新增线段）
- **做法**：
  1. 8 个顶点、12 条棱，`GL_LINES`，线宽 1.5。
  2. 三个轴 a 红 / b 绿 / c 蓝，长度 = 对应晶格矢量。
  3. 深度测试开启，**线框不写深度**（避免遮挡内部原子）。
- **验收**：
  - 旋转时不闪烁、不出现「前半圈被后半圈盖住」。
  - 轴方向符合右手系：`a × b` 指向 c（打印叉积符号）。
- **预估**：0.5 天

### D30 位点渲染与周期边界

- **目标**：分数坐标转笛卡尔，边界原子用镜像补齐。
- **涉及**：`src/scene/crystal_scene.*`、`src/data/crystal.*`
- **做法**：
  1. `pos = frac.x·a + frac.y·b + frac.z·c`，用 GLM 的 `mat3`。
  2. 位于 0 或 1 面上的原子，在相邻面上画一个半透明镜像（alpha 0.35）。
  3. 同一位点只画一次，用「元素 + 量化坐标」做去重键。
- **验收**：
  - NaCl 中任取一个 Na⁺，周围 6 个 Cl⁻ 距离都是 282 pm。
  - 边界原子不重复：1×1×1 总球数 = 位点数 + 镜像数，控制台打印两个数。
- **预估**：1 天

### D31 多晶胞扩展与实例化

- **目标**：n×n×n 复制，帧率不塌。
- **涉及**：`src/scene/crystal_scene.*`、`src/render/instanced_mesh.*`、`src/scene/draw_item.h`
- **做法**：
  1. `repeat` 三维循环，偏移按晶格矢量算，不按包围盒算。
  2. 同元素、同半径的球合并为一次 instanced draw；实例数据只存平移。
  3. 上限 4×4×4，超过时提示而不是卡死。
  4. 这是 `MeshId` 抽象第一次落地：场景层只产出句柄 + 变换。
- **验收**：
  - 3×3×3 NaCl = 216 个离子，1080p 下 ≥ 60 fps（**实机验收**；沙箱只验 draw call 数从 216 降到 ≤ 2）。
  - 保留非实例化开关，关掉后帧率明显下降（证明真的走了实例化）。
- **预估**：1 天

### D32 内置晶体库与切换

- **目标**：五种晶体都能看，参数正确。
- **涉及**：`assets/data/crystals/`、`src/ui/crystal_panel.*`
- **做法**：
  1. NaCl（岩盐 a=564）、CsCl（a=411）、金刚石（a=357）、石墨（a=246, c=670）、干冰（a=562，CO₂ 按刚体放置）。
  2. 面板列出名称、晶系、每胞位点数、最近邻距离。
  3. `:crystal <name>` 与下拉框两条入口，共用同一个加载函数。
- **验收**：
  - 金刚石 C–C = 154 pm；石墨层间距 335 pm；CsCl 最近距离 356 pm。
  - 切换五次不泄漏（网格数量回落）。
- **预估**：1 天

### D33 阶段收口：跨晶胞成键 + 发版 v0.4.0

- **目标**：补上金刚石的跨边界成键，收口发版。
- **涉及**：`src/scene/crystal_scene.*`、`src/data/crystal_loader.*`、`CMakeLists.txt`
- **做法**：
  1. 对距离 < 1.25×(r1+r2) 且跨越边界的原子补键。
  2. 键只画一次，用「较小索引 + 较大索引」去重。
  3. 把 `crystal_scene` 从 `main.cpp` 的分支里搬出来，收口成一个 `CrystalView` 结构体（**不用虚函数**，沿用第 21 天的「优先组合」）。
  4. 写 `devlog/day28-33-晶体/`，更新 README 功能表。
- **验收**：
  - 金刚石每个碳 4 根键，边界处不断裂。
  - 石墨只在本层内成键，层间不成键。
  - `main.cpp` ≤ 280 行；`ctest` 全绿。
  - tag `v0.4.0` 出 Release。
- **预估**：1 天

---

## 6. 阶段 C：分子编辑器（D34–D40）

**阶段目标**：像玩球棍模型一样徒手搭分子，能撤销、能导出。
**阶段完成定义**：不看文档搭出苯环，导出 .mol，重开一致。

> 这一阶段全部新代码进 `src/editor/`，除 `ui/editor_panel.*` 外不碰 ImGui。

### D34 编辑模式骨架与放置原子

- **目标**：进入编辑模式，能在相机平面上放原子。
- **涉及**：新增 `src/editor/molecule_editor.*`、`src/app/mode.h`、`src/ui/status_bar.*`
- **做法**：
  1. `Mode { View, Edit }`，`Tab` 切换；进入编辑时相机锁定为「正对屏幕」。
  2. 空格在相机平面原点放置当前元素；坐标吸附 0.1 Å。
  3. `[` `]` 切换元素，状态栏显示 `EDIT · C · 3 atoms`。
  4. 编辑器持有 `Molecule` 的副本，退出时询问是否保留。
- **验收**：
  - 连放 4 个碳，坐标都是 0.1 的整数倍。
  - 切回 View 模式，新分子能正常旋转、拾取。
- **预估**：1 天

### D35 选择、删除、移动

- **涉及**：`src/editor/molecule_editor.*`、`src/picking.h`
- **做法**：
  1. 复用射线拾取，选中原子高亮描边（放大 1.05 倍画背面）。
  2. `x` 删除选中；拖拽沿相机平面移动，吸附 0.1 Å。
  3. 删除原子时同时删除相连的键。
- **验收**：
  - 删除后原子数与键数同步减少。
  - 拖动时键跟着动，不出现「键留在原地」。
- **预估**：1 天

### D36 建键、删键、键级

- **做法**：
  1. 选中两个原子按 `b` 建单键；再按循环 1→2→3→1。
  2. `B` 删除选中的键。
  3. 距离 < 0.4 Å 或已存在键时拒绝，状态栏提示。
  4. 键级影响绘制：双键两条平行圆柱，三键三条。
- **验收**：
  - 搭出乙烯（C=C），两条键的间距随缩放保持视觉一致。
  - 重复建键被拒绝，提示「已存在」。
- **预估**：1 天

### D37 撤销与重做

- **涉及**：新增 `src/editor/command.h`、`src/editor/undo_stack.*`
- **做法**：
  1. 每个操作一个 `Command`，实现 `apply()` / `revert()`。
  2. 栈上限 100 步，超出丢弃最旧。
  3. `Ctrl+Z` / `Ctrl+Shift+Z`；拖拽只记起止，不做中间态。
- **验收**：
  - 20 步操作后撤销 20 次，原子数、键数、坐标哈希与初始一致。
  - 撤销到底后再撤销，无操作、不崩。
- **预估**：1 天

### D38 导出 .mol 与回读校验

- **涉及**：`src/molecule.h`、新增 `src/editor/molfile_writer.*`
- **做法**：
  1. V2000：头三行 + counts + 原子块 + 键块 + `M  END`。
  2. 坐标保留 4 位小数；元素符号左对齐。
  3. 导出后立刻用现有解析器回读，比对原子数、键数、键级；不一致拒绝写盘。
- **验收**：
  - 导出的苯能被本程序重开，6 个 C、6 个 H、6 条芳香键（或 3 双 3 单）。
  - 文件用 Avogadro 打开无报错（可选人工验证）。
- **预估**：0.5 天

### D39 编辑辅助

- **涉及**：`src/editor/molecule_editor.*`、`src/scene/grid.*`
- **做法**：
  1. 选中原子时显示键长、键角。
  2. 两原子距离 < 0.5 Å 时变红并提示。
  3. 半透明网格地面，间距 1 Å，随缩放淡出。
- **验收**：
  - 键角显示与手算一致（甲烷 109.5° ± 0.5°）。
  - 网格在相机拉远时不出现摩尔纹。
- **预估**：1 天

### D40 阶段收口：抽离编辑器 + 发版 v0.5.0

- **做法**：
  1. 编辑器只暴露 `placeAtom / removeAtom / addBond / undo / redo / exportMol`，不碰 ImGui。
  2. 面板只负责把按钮映射到这些方法。
  3. 补 `tests/test_editor.cpp`：放置、删除、撤销、导出回读。
- **验收**：
  - `ctest` 全绿；`main.cpp` ≤ 250 行。
  - tag `v0.5.0`。
- **预估**：1 天

---

## 7. 阶段 D：Vim 风格 UI（D41–D45）

**阶段目标**：默认观感像 Vim，底部一行状态/命令，键位可用。
**阶段完成定义**：不用鼠标完成「切元素 → 切 2D/3D → 加电子 → 打开晶体」。

### D41 视觉层

- **涉及**：`src/ui/theme.*`、`src/ui/status_bar.*`、`main.cpp` 的 ImGui 初始化
- **做法**：
  1. 用 `fc-match monospace` 找系统字体，找不到回退 ImGui 默认；**不打包字体**。
  2. 背景 `#0F131A`，面板无圆角、无阴影，边框 1 px。
  3. 状态栏固定底部 24 px：左模式、中文件与原子数、右提示。
- **验收**：
  - 1280×720 与 800×600 下状态栏都不换行。
  - 缺字时回退不崩，控制台打印实际使用的字体路径。
- **预估**：1 天

### D42 键位映射与焦点保护

- **做法**：
  1. `h/j/k/l` 旋转，`+/-` 缩放，`g/G` 切元素，`:` 进命令，`Esc` 回普通。
  2. **任何 ImGui 输入框有焦点时全部按键放行**，判据是 `ImGui::GetIO().WantTextInput`（不是 `WantCaptureKeyboard`——后者在鼠标悬停面板上也是 true，会误封键位）。
  3. 键位表集中在 `KeyMap`，不散落在回调里。
- **验收**：
  - 焦点在命令输入框时输入 `h`，相机不动、字符进输入框。
  - 不在输入框时 `h` 才旋转。
- **预估**：1 天

### D43 命令模式

- **做法**：
  1. 解析与执行分离：`parse()` 返回 `Command`，`execute()` 分发。
  2. 大小写不敏感；元素符号支持 `fe` / `Fe`。
  3. 未知命令显示「未知命令: foo」，不静默。
  4. 命令历史上下键翻。
- **验收**：
  - `:element fe` 跳到 Fe；`:crystal nacl` 切到晶体；`:foo` 有提示。
  - 历史记录 20 条，重启清空。
- **预估**：1 天

### D44 帮助浮层与模式提示

- **做法**：
  1. `?` 打开半透明浮层，按当前模式列出键位。
  2. 浮层不遮状态栏，`Esc` 关闭。
  3. 状态栏右侧显示「? help」。
- **验收**：
  - 每个模式（View / Edit / Crystal）都有独立键位表。
  - 浮层打开时相机不响应按键。
- **预估**：0.5 天

### D45 阶段收口：UI 骨架收拢 + 发版 v0.6.0

- **做法**：
  1. `Application` 持有窗口、`AtomState`、`Mode`、面板集合。
  2. `main.cpp` 只剩参数解析 + `Application app; app.run();`。
  3. 排查三个面板的键位冲突，写进文档。
- **验收**：
  - `main.cpp` ≤ 200 行。
  - tag `v0.6.0`；CI 三平台绿。
- **预估**：1 天

---

## 8. 阶段 E：收尾（D46–D49）

### D46 架构总收口

- **目标**：`main.cpp` 降到 150 行以内，六层分层真正落地（这时候才动旧代码）。
- **做法**：`app/`（生命周期与状态）、`render/`（唯一碰 GL）、`scene/`（场景构建）、
  `ui/`（面板）、`data/`（解析与数据）、`orbital/`（元素与轨道几何）；业务层不 include glad。
- **验收**：`main.cpp` ≤ 150 行；`grep -rnE "^[[:space:]]*#[[:space:]]*include[[:space:]]*<glad" src/` 仍恰好 3 行；
  构建 0 警告；五个 `--dump*` 输出与 D27 基线逐字相同。
- **预估**：1 天

### D47 性能与渲染统一

- **做法**：`DrawItem` 按 mesh 分组；透明层先按层、再按距离排序；点云点数上限自适应。
- **验收**：3×3×3 NaCl + 轨道 + 点云同屏，1080p ≥ 60 fps（实机）；沙箱验 draw call 数与排序结果打印。
- **预估**：1 天

### D48 文档与示例

- **做法**：README 功能表、六张截图、`docs/` 快捷键卡、`devlog/` 索引补全；补一份「已知限制」。
- **验收**：按 README 在干净目录构建成功并打开一个晶体。
- **预估**：0.5 天

### D49 发布 v1.0.0

- **做法**：打 tag，检查 Release 资产，本地跑一次 Emscripten 构建（如果环境允许）。
- **验收**：三个包在干净机器可运行；Release 正文由 `devlog/*/releasenote.md` 拼接生成。
- **预估**：0.5 天

---

## 9. 每天固定交付物

沿用第 15 天以来的格式，不改：

| 项 | 内容 |
|---|---|
| 代码 | 按原路径给全，改动的文件给「修改前 / 修改后」关键对比 |
| 文档 | `devlog/dayNN-<主题>/` 下 `使用说明.md`、`第NN天实现功能原理.md`、`releasenote.md` |
| 包 | `molecule-viewer-dayNN.zip`，含代码 + 文档 + 新增数据文件 |
| 提交 | 一条可复制的 commit message，必要时拆成 feat / docs 两条 |
| 验证 | 明确写「跑过什么、没跑什么」，不把推测写成已验证 |

### 9.1 `releasenote.md` 的版本号规则（v2.1 新增）

- **每天都写**，不改习惯。
- **发版日**（D27 / D33 / D40 / D45 / D49）：front matter 的 `version` 填该日真实版本号。
- **非发版日**（其余全部）：填 `version: pending`。CI 的 notes 步骤按 `version` 精确匹配，
  `pending` 匹配不到任何 tag，所以不会被误拼进 Release 正文。
- 为什么不用「非发版日填目标版本号」：那样 `v0.4.0` 一打，CI 会同时命中 D28–D33 六份文件，
  正文里出现六段互不衔接的增量，且顺序取决于 `find` 的目录遍历顺序。
- 收口日的 `releasenote.md` 要**包含本阶段所有天的用户可见变化**，不是只写当天。

---

## 10. 技术债偿还表（v2.1 修正）

| 债务 | 偿还日 | 做法 | 验证 |
|---|---|---|---|
| T5 元素数据不完整 | D22 | 补 `neutronCount` / `ionicRadiusPm` / `block` + 三条校验 | `--dump` 断言 |
| T2 原子状态散落 | D23 | `AtomState` 单一来源 | 切换 100 次一致性 |
| T6 面板全局耦合 | D23 / D45 | 面板接收引用，不持静态变量 | 同 D23 |
| T4 透明排序 | D24 / D47 | 先分层批次（核/球/壳），后统一排序 | 负向验证 + 帧率 |
| T7 无测试 | D22 / D27 / D40 | 数据层单测 + CTest | `ctest` |
| T1 `main.cpp` 过大 | D27 / D33 / D40 / D45 / D46 | 每次搬一块 | 行数阶梯 |
| T3 渲染无抽象 | D31 / D47 | `MeshId` + instanced mesh | draw call 数下降 |

### 10.1 `main.cpp` 行数阶梯（替代 v2.0 的「减 300 行」）

| 节点 | 上限 | 说明 |
|---|---|---|
| D21（基线） | 368 | 已达成 |
| D27 | ≤ 300 | 原子场景搬走 |
| D33 | ≤ 280 | 晶体场景搬走 |
| D40 | ≤ 250 | 编辑器搬走 |
| D45 | ≤ 200 | UI 调度搬走 |
| D46 | ≤ 150 | 总收口 |

> v2.0 写的「比 D21 少 300 行」（= 68 行）与 D44 的「< 600 行」互相矛盾，两条都作废。
> 阶梯是**上限**，不是目标：不接受为了凑行数把逻辑塞进别的文件而不分层。

---

## 11. 目录分层（v2.1 决定：新目录并存）

```
src/
├── main.cpp                  # 参数解析 → 窗口 → renderFrame 调度（目标 ≤150 行）
├── app/                      # 生命周期、状态、相机、输入、CLI、场景组装
│   ├── app_state.h           # 全部全局状态（C++17 inline）
│   ├── atom_state.h          # D23 新增：唯一的「看什么」来源
│   ├── view_mode.h           # D23 新增：Atom2D / Atom3D
│   ├── mode.h                # D34 新增：View / Edit
│   ├── camera.h / scene.* / input.* / cli.*
├── data/                     # D22 起新增：纯数据 + 校验，无 GL、无 ImGui
│   ├── ion_species.h         # D25
│   ├── crystal.h             # D25（D28 补字段）
│   └── crystal_loader.*      # D25 最小版 → D28 加固
├── scene/                    # D24 起新增：数据 → DrawItem，只算变换
│   ├── draw_item.h           # MeshId / DrawItem / DrawLayer（不许 include glad）
│   ├── atom_scene.*          # D24 核 + 壳层 → D27 收口
│   ├── ionic_scene.*         # D25
│   ├── crystal_scene.*       # D29
│   └── grid.*                # D39
├── editor/                   # D34 起新增：编辑模型 + 撤销栈，无 ImGui
├── orbital/                  # 保留：元素数据 + 轨道几何 + 点云采样
├── render/                   # 唯一碰 glad 的层
├── ui/                       # ImGui 面板
└── shaders/
```

### 11.1 依赖规则（新增部分）

```
main.cpp ─→ app / ui / render
ui       ─→ data / orbital          （数据靠参数注入，不 include render）
scene    ─→ data / orbital          （+ 允许 include scene/draw_item.h 的类型）
render   ─→ scene/draw_item.h       （只取类型，反向不含）
data     ─→ 无（除 nlohmann/json）
editor   ─→ data
orbital  ─→ 无（不 include glad，不 include ImGui）
```

硬约束：`data/`、`scene/`、`editor/`、`orbital/` 一律不 include `<glad/glad.h>`；
`scene/draw_item.h` 里也不许出现 glad（否则 scene 变相依赖 GL）。

---

## 12. 接口增量（先定契约，再写实现）

```cpp
// app/view_mode.h  (D23)
enum class ViewMode { Atom2D, Atom3D };

// app/atom_state.h  (D23)
struct AtomState {
    int      z      = 8;                  // 原子序数
    int      charge = 0;                  // 离子电荷
    ViewMode view   = ViewMode::Atom3D;
    int      orbital = 0;                 // ui::OrbitalState 里的形状索引
    int      cloud   = 0;                 // ui::CloudState 里的预设索引
};
// 派生值一律现算：电子数 = z - charge；排布 = makeIon(charge).subshells
// 不由 AtomState 缓存 —— 缓存就要写"什么时候失效"，那是 bug 温床。

// orbital/element.h  (D23 新增)
// 按主量子数 n 聚合电子数，2D 壳层与 3D 壳层共用这一个函数。
// 返回索引 0 对应 n=1，值 = 该层电子总数（Fe → {2,8,14,2}）
std::array<int, 8> electronsByShell(const std::vector<Subshell>& subshells);

// data/ion_species.h  (D25)
struct IonSpecies {
    std::string symbol;
    int         charge;
    float       radiusPm;
    glm::vec3   color;
};

// data/crystal.h  (D25, D28 补角度)
struct CrystalSite { std::string element; glm::vec3 frac; int charge; };
struct Crystal {
    std::string name, nameZh;
    glm::vec3   a, b, c;                  // 晶格矢量，pm
    std::vector<CrystalSite> sites;
    int         repeat = 1;
};
bool loadCrystal(const std::string& path, Crystal& out, std::string& error);

// editor/molecule_editor.h  (D34)
class MoleculeEditor {
public:
    void placeAtom(const std::string& symbol, glm::vec3 pos);
    void removeAtom(int index);
    void addBond(int i, int j, int order);
    void undo();
    void redo();
    bool exportMol(const std::string& path, std::string& error) const;
};
```

---

## 13. 验证清单（每天收工前过一遍）

1. 新增数据文件能否被加载器拒绝错误输入，并指出下标。
2. 新功能在 2D 与 3D 下数值是否一致（电子数、电荷、层电子数、距离）。
3. 连续操作 20 次是否泄漏（网格数量、原子数；显存留真机）。
4. 窗口缩到 800×600 是否仍可用。
5. 关掉程序再开，默认状态是否合理（不加载上次的临时编辑）。
6. `ctest` 是否全绿；没跑就说没跑。
7. 五个 `--dump*` 旧输出是否逐字未变（回归基线，出错必是回归）。

---

## 14. 版本与 Git 节奏（版本号部分待定）

| 版本 | 时间 | 内容 |
|---|---|---|
| v0.3.0 | **D21（代码已提交 `40eef43`；`CMakeLists` = 0.3.0；tag 尚未打）** | 架构拆分 |
| **待定** | D27 | 原子/离子补完 |
| v0.4.0 | D33 | 晶体 |
| v0.5.0 | D40 | 编辑器 |
| v0.6.0 | D45 | Vim UI |
| v1.0.0 | D49 | 收尾 |

D27 的方案二选一（**D22 开工前不定也可以，但必须在 D27 打 tag 前定**）：

- **方案 A**：D21 打 `v0.3.0`（`CMakeLists` 已经是 0.3.0，一行不用改），D27 改 `0.3.1`。
- **方案 B**：把 `CMakeLists` 改回 `0.2.3`（纯重构视为补丁级），D27 打 `v0.3.0`。

> 现状偏方案 A：代码已经按 0.3.0 提交了，选 B 需要多一个「改版本号」的 commit。
> 但方案 A 的唯一代价是 D27 变成补丁版本号（`0.3.1`），与「阶段收口 = 功能版本」的直觉不符。
> 两条都说得通，D27 之前定即可。


铁律不变：**版本号唯一来源是 `CMakeLists.txt` 的 `project(VERSION x.y.z)`，tag 名必须与之一致。**
`releasenote.md` 的 `version` 字段也必须与之一致（发版日），否则 CI 拼不出正文。

提交粒度：每天至少一条 `feat(...)` 或 `fix(...)`；文档单独一条 `docs(devlog): 第 NN 天...`；
收口日一条 `refactor(...)`。tag 只打在收口日的最后一个 commit 上，且该 commit 必须已包含 `releasenote.md`。

---

## 15. 与 v1 计划的映射

| plan1 迭代 | v2.1 落点 | 说明 |
|---|---|---|
| M1.1 元素数据扩展 | D22 | 直接对应 |
| M1.2 周期表 | 已完成 | — |
| M1.3 2D 原子视图 | **D23** | v2.0 误记为已完成，实际从零做 |
| M1.4 能级图 | 已完成 | D26 增加跃迁 |
| M1.5 3D 核 + 壳层 | **D24** | v2.0 误记为已完成，实际从零做 |
| M1.6–1.8 轨道 / d / 云 | 已完成 | — |
| M1.9 离子编辑 | D23 | 纳入 `AtomState`，并加 `+`/`-` 键 |
| M1.10 离子化合物 | D25 | 扩展为 2×2×2 |
| M2.1–M2.6 晶体 | D28–D33 | 合并为 6 天 |
| M3.1–M3.6 编辑器 | D34–D40 | 合并为 7 天 |
| M4.1–M4.4 Vim UI | D41–D45 | 合并为 5 天 |
| M5.1–M5.3 收尾 | D46–D49 | 拆成 4 天 |

---

## 16. 开工前状态核对（2026-12-12 20:40 复核）

### 16.1 已完成

| 项 | 状态 | 证据 |
|---|---|---|
| Day 21 代码提交并推送 `main` | **完成** | 六个 commit：`571230b`（`app/`）→ `75e231d`（命令行）→ `4a931fe`（`render/`）→ `5afa568`（`ui/control_panel`）→ `40eef43`（`main.cpp` 2200→368）→ `74a2cff`（README/AGENTS） |
| `--dump Fe` 基线 | **完成** | 36 元素、无中子数、无离子半径、`commonIons` 是纯整数 → D22 按「11 → 15 字段」补 |
| §0.1 四个决定 | **有效** | 阶段 A 六天、新目录并存、`version: pending`、版本号待定 |

### 16.2 待办（D22 开工前必须清掉前两条）

| # | 事项 | 说明 |
|---|---|---|
| 1 | 提交 `devlog/day21-架构拆分/`（含 `releasenote.md` version 0.3.0） | 仍是 untracked。文档不进 git，`v0.3.0` 的 Release 正文就取不到 |
| 2 | 提交本文件与 `plan1.md` | 同样是 untracked；这是后续所有天的计划依据 |
| 3 | 打 `v0.3.0` tag 并 push，确认 CI 三平台绿 | 打之前先做第 1 条。`CMakeLists` 已是 `0.3.0`，tag 名照抄 |
| 4 | 真机验证 Day 21 的渲染行为 | 沙箱无 GL 上下文，只做过编译级 + `--dump` 逐字比对；重构「输出相同」已在 ASCII 侧证明，画面仍需你目视一次 |

> 现状快照（每次复核时更新这一节，不要另开文件）：
> 最新 tag = `v0.2.2`，`CMakeLists` 版本 = `0.3.0`，`main.cpp` = 368 行，
> `git status` 仅剩上述三个 untracked 项。


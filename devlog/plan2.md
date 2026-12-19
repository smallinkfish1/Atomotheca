# Atomotheca 开发计划 v2.1（第 22 天起）

> 本文件替代 `plan1.md` 第 5 节的执行顺序，改为按天推进。
> `plan1.md` 的架构分层、接口契约、数据格式、验证策略继续有效，作为参考资料保留。
> 什么时候开始：对我说「开始第 22 天」。
>
> **v2.1 修订日期：2026-12-12。** 修订原因：v2.0 的「基线」是按第 21 天重构**之前**的代码写的，
> 逐条核对后发现 4 处与仓库实况不符（见 §1.3）。本版把基线改对，并吸收四项待决事项的结论（见 §0.1）。
>
> **同日 23:30 复核**：Day 21 代码 6 个 commit（`571230b`…`74a2cff`）+ 文档提交 `3e652e4` 已推送 `main`，
> `v0.3.0` tag 打在 `3e652e4` 上（该 commit 里已含 `releasenote.md`，version 0.3.0）。
>
> **同日 23:25 追加阶段 F**：用户提出「未来要编译成网页版」。原计划 v1.0.0 即终点，
> 现新增 **D50–D56 / v1.1.0 的 WebAssembly 阶段**（§17），并把「保持 wasm 可编译」提前成
> D22 起的贯穿约束。桌面五阶段的日期、验收一律不变。
>
> **同日 23:58 补记 Web 版的三条定位（已定，见 §0.1 表 2）**：
> ① 网页版要**功能完整**（保留 D52，不是只读演示）；
> ② 网页版作为**可选构建目标**留在仓库里，桌面构建零改动、零负担；
> ③ **日常 Release 永不附带 wasm 产物**，网页版走**独立 workflow + 独立 tag**，
> 只在「一个大功能做完、你想发」时单独发一次。落点：§0.1 表 2、§14.1、§17.1、§17.3（D50/D56）、§17.5。
>
> **2026-12-13 定稿：发版规则改为「灵活时机 + 固定号段」**。时机由你定（觉得够一次就发），
> 号段不许乱 —— `0.x` 不动、**第二位 = 阶段（板块）**、**第三位 = 该阶段第几次发布**（只增不减、不复用）。
> 阶段 A 已在 D24 提前发 `0.3.1`，收口即 `0.3.2`。规则全文见 §14.0，状态核对见 §16。

---

## 0. 一句话结论

第 22–56 天，共 **35 天、6 个阶段**，每个阶段最后一天做收口（小步重构 + 文档 + 发版）。
阶段顺序：**原子/离子补完 → 晶体 → 分子编辑器 → Vim UI → 收尾(v1.0.0) → Web 网页版(v1.1.0)**。
桌面部分（A–E，D22–D49）28 天；Web 部分（F，D50–D56）7 天，但「保持 wasm 可编译」的约束从 D22 就生效。

**产物分两条线**：桌面 Release（`v*`）只装三个桌面包；网页版（`web-v*`，独立 workflow）
单独发布，**日常阶段收口不产生任何进 Release 的 wasm 文件**（CI 只有临时的 artifact）。

### 0.1 已定事项

**表 1：v2.1 的五个决定**

| # | 事项 | 结论 |
|---|---|---|
| 1 | 阶段 A 的范围 | **扩到 6 天（D22–D27）**。插一天专做「3D 原子核 + 电子壳层」，后续阶段整体后移一天 |
| 2 | 新代码往哪层放 | **新增 `data/` `scene/` `editor/` 三个目录，与现有 `app/ render/ ui/ orbital/` 并存**；不重排已落地的代码 |
| 3 | 非发版日的 `releasenote.md` | **每天都写**，非发版日 front matter 填 `version: pending`；`build.yml` 不动 |
| 4 | 版本号 | **已定（2026-12-13 改为通用规则）**：第一位 0.x 不动、**第二位 = 阶段（板块）**、第三位 = 该阶段第几次发布（只增不减、不复用）。发版时机灵活，阶段边界不变。阶段 A 已发 `0.3.1`（D24），收口即 `0.3.2`。详见 §14.0 |
| 5 | Web / WebAssembly | **新增阶段 F（D50–D56），出网页版**；但从 D22 起就有「保持 wasm 可编译」的贯穿约束（见 §17） |

**表 2：2026-12-12 晚补充的 Web 三条定位（已定）**

| # | 事项 | 结论 | 落点 |
|---|---|---|---|
| 6 | 网页版功能范围 | **完整版，不是只读演示**：能导入本地 `.mol`/`.pdb`、能导出、全部可视化可用 | 阶段 F 保持 7 天，D52 不砍 |
| 7 | 在仓库里的形态 | **可选构建目标**。真正的开关就是工具链本身（`emcmake` vs `cmake`）；再加 `MV_BUILD_WEB` 作意图声明与防呆。**桌面构建不新增任何分支、不读任何新变量** | D50 加 option + FATAL_ERROR，源码零改动 |
| 8 | 发布节奏 | **日常 Release 只有三个桌面包，永不附带 wasm**。网页版走**独立 workflow `web.yml` + 独立 tag `web-v*`**，由你决定何时发 | `build.yml` 一行不改（§14.1） |

### 0.2 v2.1 与 2026-12-12 晚补充改了什么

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
| §3 / §17 | 无 Web 阶段，v1.0.0 即终点 | 新增**阶段 F：Web / WebAssembly（D50–D56）** + 从 D22 起生效的「保持 wasm 可编译」贯穿约束 | 用户 2026-12-12 提出「未来要编译成网页版」，而 CMake 的 Web 分支早已存在却从未跑过 |
| §14 / §17 | 「D56 打 `v1.1.0`，Release 附带 wasm 包」 | 网页版改成**独立 workflow `web.yml` + 独立 tag `web-v*`**，日常 Release 不带 wasm；Web 只做完整版，构建走可选开关 | §0.1 表 2（用户 2026-12-12 晚补充） |
| D22 做法 3 / 验收 4 | 元素级 `ionicRadiusPm` 标量；用 `--dump-table` 加列确认字段齐全 | **半径合并进 `commonIons[].radiusPm`**（多价态时标量说不清取哪个）；字段齐全改用**必填校验**证明，不动 `--dump-table` 的回归基线 | D22 实施时发现标量与逐离子半径是同一份数据的两个来源 |
| §12 / D23 | `AtomState { z, charge, view, orbital, cloud }` | **只装 `z / charge / view`**；轨道与点云的形状选择器留在各自面板（`orbital`/`cloud` 是「看哪个轨道」，不是「看哪个原子」），并新增 `--dump-shells` | D23 实施时判定：搬 `CloudState` 等于重写第 20 天的重采样链路，收益只是一个结构体 |
| D24 涉及 / §11 目录树 | 新建 `scene/draw_item.h`（`MeshId` / `DrawItem` / `DrawLayer`） | **推迟到 D25**：今天核与电子都是球，只有一个 mesh 种类；`scene/atom_scene` 直接吐 `SphereInstance` / `ShellInstance` | 只写一种情况的抽象必然要重写，等离子场景（球 + 晶格线框）出现再抽 |
| D24 做法 3 | 壳层球面 `alpha = 0.12` | **0.04**，并把 Fresnel 边缘提亮抽成 `rimStrength` uniform（轨道 0.55 / 壳层 0.45） | 同心壳层每像素最多叠 8 个面：`1−0.88^8 ≈ 0.64`，整颗原子变一颗灰球（第一版截图即如此） |
| D24 涉及 | `data/nucleus_layout` 与 `atom_scene` 二选一 | **两个都要**：格点数学进 `data/`（不 include glm），实例化几何进 `scene/` | 前者能被将来的 headless 测试直接用；后者要 glm 的矩阵/向量 |
| D24 验收 4 | 「只验 draw call 数与顶点数」 | 增加 `--dump-atom3d <符号> [电荷]`：核子数、核半径、每层半径、两批 draw call 全部可逐字核对 | 「数出 56 个球」不能靠肉眼；和 `--dump-shells` 同一条思路 |
| D23 备注 / §11 | `scene::moleculeHiddenForOrbitals()` | 改名 **`scene::moleculeHidden()`**，条件加上「原子模型开启」 | 第三个隐藏原因出现后旧名字开始撒谎；拾取/标签/渲染必须共用同一个判断 |
| §14 / D27 | 「D27 收口发 `v0.3.1`」 | **D24 提前发 `v0.3.1`**（D22–D24 三份 `releasenote.md` 同填 `0.3.1`，CI 按天拼成一篇）；D27 收口改为 `v0.3.2` | 用户 2026-12-13 决定「D24 的内容够一次发布」；版本号只能单调递增，已发过的 `0.3.1` 不能回收 |
| §14 全节 | 「一次性的方案 A / 方案 B」「D27 收口 = 0.3.1」 | 改成**通用版本号规则**（§14.0）：`0.x` 不动、第二位 = 阶段、第三位 = 该阶段第几次发布，只增不减不复用；`1.0.0` 只给收口日 | 用户 2026-12-13：「后面发版规则会像这样灵活调整，但大版本号不变，第二个号按计划的板块打」 |
| D25 / §11 目录树 | `data/ion_species.h` | 放 **`scene/ion_species.h`** | 半径来自 `commonIons`、颜色来自 `cpkColor`，都要读元素库；而依赖规则是 `data → 无`。今天的它已不是纯数据 |
| D25 / D24 备注 | `scene/draw_item.h` 在 D25 抽（球 + 晶格线框 = 两种 mesh） | **仍不抽**；今天只把 `SphereInstance` 从 `atom_scene.h` 提到 `scene/sphere_instance.h`（33 行） | 第 25 天其实没有线框（计划把它推到了 D28）——全项目仍只有「球」一种 mesh，抽象写了就要重写 |
| D25 做法 5 | 「半径按 102 : 181 缩放」 | 直接用 Shannon 半径，**世界比例只由位点中心决定**；`Ion radius` 滑杆只缩放球 | 把球半径算进比例分母后，拖滑杆会让整个晶格跟着缩放，用户看到的是「格子变大」而不是「球变小」 |
| D25 验收 4 | 「`frac` 写成 1.2 → 拒绝并指出 `sites[k]`」 | 实际拒绝了 **14 类**坏数据（含非正交轴、零长轴、charge 越界、repeat 越界、清单重名） | 每一条都对应一次真实可能的手写错误；拒绝的信息必须指到 `sites[k]` 或字段名 |
| D25 涉及 | 「`ui/periodic_table.*` 加入口」 | 入口放**控制面板的 `IONIC CRYSTAL` 段**（`I` 键） | 晶体是「换个物体在看」，和 `ATOM MODEL` 同类；周期表是「编辑当前原子」，放那里会让两件事混在一起 |
| D26 验收 1 | 「H 的 2p → 3s 显示红色」 | 场景验证加 `--dump-transition <符号> [电荷] [from to]`：`--dump-transition H 0 2p 3s` → `656.4 nm / 1.889 eV / red / visible`；界面点击源固定为 HOMO，红色界面示例用 Li 2s→2p（670.8 nm） | 单电子规则下 HOMO 是唯一源头（H 的 HOMO 是 1s）；`2p→3s` 通过同一条 Rydberg 入口验公式，不为此加「从已激发态再激发」的复杂状态 |
| D26 涉及 / §11 | 只列 `element.*` / `energy_diagram.*` / `atom_view_2d.*` / `atom_scene.*` | 新增 `app/excitation.h/.cpp`（相位状态机）、`scene::loadTransitionDatabase()`、`--dump-transition`；3D 改动落在 `render/renderer.cpp` 的 `drawAtomSceneShells()`，未动 `atom_scene` | 跃迁是带时间的瞬态，不应塞进 `AtomState` 或实例化几何；3D 只需回落时改外壳层的 alpha/rim/color |
| D26 数据 | 「类氢 Rydberg；其他查表」 | 查表只存**吸收方向**（Madelung 键 `(n+l,n)` 严格递增），发射反向读同一条；`note` 必填；loader 拒绝反向/重复/缺 note/非正波长等 8 类错误 | 同一对能级吸收/发射同波长，分两条存迟早对不上；错误必须定位到 `transitions[k]` |
| D26 全局（用户要求） | 计划未规定控制台语言 | **所有控制台/报错/对话框输出改为英文 ASCII**；`nameZh` 只留数据不再打印；源码字符串字面量非 ASCII 扫描为 0 | 终端 / CI / Windows 编码不一致会导致中文乱码；属于对既有 `--dump*` 文本的破坏性变化，已写进 D26 releasenote |
| D26 验证方式（用户要求） | 真机截图验证 | 本日**不启动 GUI 截图**（避免打扰用户）；数据层命令 + 全新构建 + 结构推理验证，GUI 项在当天使用说明 §五.7 写明预期结果 | 用户 2026-12-19 明确要求后续不自动截图，最后口头汇报预期结果 |
| D27 做法 1–2 | 「把核网格/壳层/离子场景搬进 `scene/atom_scene`」「main 只保留读输入→更新原子→调 atom_scene→画面板」 | 这些已在 D24/D25 抽完；D27 实际搬的是 **`app/window.*`**（窗口/ImGui 生命周期 + Web 预加载）、**`render::printContextInfo/drawScene`**（版本行与三阶段编排）、**`scene::printMoleculeSummary`**；`main.cpp` 412→244 行 | 计划写作时 D24/D25 尚未实施；D26 结束时 main 里剩下的是窗口/ImGui/GL 状态样板与绘制编排 |
| D27 做法 3 验收 | 「`makeIon(Fe,+8)` 返回错误」 | 真实接口 `Ion makeIon(int) const` 无 error 参数；范围校验在 `app::AtomState::addCharge()`（clamp `[-4, Z]`）与 CLI（`charge > Z \|\| charge < MIN_CHARGE` 退出 255）。测试改为断言 `makeIon(Fe,+2)=24`、夹紧边界、`makeIon(Fe,+27)` 不为负；`--dump-shells Fe 27` 已在既有回归里 | D23 定接口时已删掉 error 参数；计划该句沿用旧草案。测试按真实接口写，差异记于此 |
| D27 验收 5 | 三平台 CI 绿、出 Release；收口日跑 wasm 编译 | 代码 / 版本 / 说明已就位（D25–D27 三份 `releasenote.md` 均 `0.3.2`，CMake `0.3.2`），tag 由用户打；**wasm 编译未执行**（沙箱无 emcc，`build.yml` 也无 wasm job） | 环境限制；命令写在使用说明 §五.7 / §六.4 |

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
src/ui/atom_view_2d.h/.cpp         2D 玻尔视图（D23，ImDrawList）
src/app/atom_state.h               当前原子（D23，z / charge / view）
src/app/view_mode.h                2D / 3D 枚举（D23）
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
| T5 | 元素数据不完整 | ~~36 元素只有 11 个字段；`neutronCount` / `ionicRadiusPm` / `block` 全缺；`commonIons` 是纯整数数组~~ **D22 已还清**：14 字段、43 条离子记录带半径与中文名。原计划的元素级 `ionicRadiusPm` 标量**合并进 `commonIons[].radiusPm`**（一个元素多个价态时标量说不清取哪个） | **D22 完成** |
| T6 | 面板间靠全局状态通信 | 能级图读 `PeriodicTableState::selectedCharge`，轨道/云各自有状态，改元素时容易不同步 | D23 收拢为单一 `AtomState` |
| T7 | 无自动化测试 | 没有 `tests/` 目录，`CMakeLists.txt` 里没有 `enable_testing()`；数据层只靠 `--dump` 目测 | D22 起补断言，D27 挂 CTest |

---

## 六个决定计划形状的判断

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

**判断六（2026-12-12 补）：Web 既排在最后，又从头约束每一天。**

排最后是因为它不是新功能，而是「把已验收的行为搬到另一个运行时」——先有稳定行为才有搬运基准。
但也正因为搬的是**28 天的代码**，差异不能留到最后一次处理：`glPolygonMode`、`glLineWidth`、
文件 IO、字体、DPR 这些东西一旦在最后才发现，就要回头改跨 20 天的代码。
所以把它拆成两半：**贯穿约束（每收口日跑一次 wasm 编译，不占天数）** + **阶段 F（7 天，专做交互与 IO）**。
一句话：编译问题每天清，运行问题集中清。

---

## 3. 阶段总览

| 阶段 | 天数 | 主题 | 版本号段 | 收口日 |
|---|---|---|---|---|
| A | D22–D27 | 原子与离子补完 | `0.3.x`（已发 `0.3.1`，收口 `0.3.2`） | D27 |
| B | D28–D33 | 晶体与晶胞 | `0.4.x`（收口至少 `0.4.0`） | D33 |
| C | D34–D40 | 分子编辑器 | `0.5.x`（收口至少 `0.5.0`） | D40 |
| D | D41–D45 | Vim 风格 UI | `0.6.x`（收口至少 `0.6.0`） | D45 |
| E | D46–D49 | 收尾 | `1.0.0`（**只在收口日**） | D49 |
| **F** | **D50–D56** | **Web / WebAssembly（网页版）** | **`web-v1.1.x`**（独立发布线） | **D56** |

> 第二列版本的读法：**minor 由阶段定死**，patch 是「这个阶段第几次发布」，中途提前发版会把收口号往后挤。
> 规则全文见 §14.0。

> 阶段 F 排在最后不是「顺便」，理由见 §17.1：Web 不是新功能，是把已验证的行为搬进浏览器。
> 但它的**约束从 D22 就生效** —— 每阶段收口日跑一次 wasm 构建，否则 28 天的差异会在 D50 一次性爆掉。
> 阶段 F 的产物**不进桌面 Release**：走独立 workflow `web.yml` + `web-v*` tag（§14.1）。

节奏假设：每天 1–2 小时。标「1 天」的日子如果没做完，顺延一天，**不压缩验收标准**；
阶段末的收口日可以吸收 1 天溢出。

工作量合计约 **31.5 个工作日**（桌面 24.5 + Web 7），排在 35 个日历天里，留出 3.5 天缓冲。
按每天 1–2 小时算，实际跨度约 8–9 周。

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
  3. ~~新增 `ionicRadiusPm`~~ **实施时合并进 `commonIons[].radiusPm`**：原计划要一个元素级的
     半径标量，但 Fe 有 Fe²⁺/Fe³⁺ 两个价态，标量说不清「取哪个」；而且它与
     `commonIons[].radiusPm` 是同一份数据的两个来源，必然打架。所以只保留逐离子的半径。
     取值仍然是 **Shannon 1976 六配位、高自旋**。
     写死的参考点：Na⁺ 102、Cl⁻ 181、Fe²⁺ 78、Fe³⁺ **64.5**（不是 plan1 的 65、也不是 plan2 的 64，
     原始值是 64.5，存 `64.5` 并在 `--dump` 里按 `%g` 打印，四舍五入的争议就此消失）。
  4. 新增 `block`（"s"/"p"/"d"/"f"）：由 `subshells` 里最后一个被填充的亚层的 l 决定，
     但**仍然写进 JSON**，不在代码里推算——排布例外（Cr、Cu）会让推算出错。
  5. 校验增加三条：`neutronCount >= 0`、`radiusPm` 为 0 或 ≥ 1、`|charge| <= 8`；
     报错必须带下标。**实施结果**：实际落了 5 条（另加 `block` 属于 s/p/d/f、
     离子电价不重复、`nameZh` 非空），报错同时给「第 26 个元素」与「下标 25」，
     以及 `commonIons[1]（Fe3+）` 这样的离子定位。
     「半径 ≥ 1」比对「> 0」严一档：专抓「把 Å 当 pm 填」（0.535）。
  6. `--dump <sym>` 增加两行：`neutron count`、`block`，以及每个常见离子的半径与中文名。
- **验收**：
  - `--dump Fe` 显示 `neutron count : 30`，离子段出现 `Fe2+ 78 pm` / `Fe3+ 64.5 pm`。
  - `--dump Na` 显示 `Na+ 102 pm`；`--dump Cl` 显示 `Cl- 181 pm`。
  - 把 Fe 的 `neutronCount` 改成 -1，程序拒绝加载并指出下标 25；改回 30 后恢复。
  - 36 个元素全都有 `neutronCount` 与 `block`。**实施方式**：不用 `--dump-table` 加列
    （会破坏 18 族网格的回归基线），改成 `loadFromFile` 的**必填校验** ——
    缺字段直接拒载，于是「36 个都能加载」本身就证明了字段齐全；
    再补一轮 36 次 `--dump` 冒烟。
- **预估**：0.75 天（36 条数据要逐条查，比 v2.0 估的 0.5 天多）
- **备注**：不引入新依赖，仍然只用 nlohmann/json。数据只许写 JSON。

### D23 `AtomState` 收拢 + 2D 玻尔视图

> **D23 实际完成（2026-12-13）后回写**：
> 1. `AtomState` 只装 `z / charge / view`。**没有**把 `orbital` / `cloud` 下标并进来 ——
>    `OrbitalState.kind`（形状 + alpha + hideMolecule）和 `CloudState`（n + 角度 + 点数 + 种子 + 不透明度）
>    是「看哪个轨道」的形状选择器，不是「看哪个原子」。而且点云重采样靠的正是 CloudState 的
>    四个标量比较（第 20 天），把它搬进 AtomState 等于重写那条链路，收益却只是少一个结构体。
>    真正会不一致的是 `(z, charge, view)`，收拢这三个就解决了 T2/T6。
> 2. 顺带加了 `--dump-shells <符号> [电荷]`：2D 视图在沙箱里画不出来，壳层数必须能在终端核对。
> 3. `+`/`-`（M1.9 离子编辑）与 `V`（视图切换）在 D23 就用键盘接上了，没留到 D25。
> 4. 「800×600 下与周期表不重叠」**未达成**：屏幕从第 16 天起就被控制面板(340) + 周期表(652)
>    占满 —— 800 宽时周期表自己就已经退到 (10,60) 压在控制面板上。默认 1100×700 下
>    仍有一块 293×58 px 窗口重叠，落在周期表右下角的空白处（不遮文字）。
> 5. **这台机器其实有显卡**（`DISPLAY=:0`、`/dev/dri/card0`、GTX 1650 拿到 GL 3.3），
>    所以 2D 视图是真机截图验证过的（`import -window <id>`），不是只到编译级。
>    截图还抓出两处几何错误 + 一处第 10 天就存在的中文 `???` 提示，均已修。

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
    （显存差值本身不便于自动化测量；等价项已在 `--dump` 侧覆盖，真机看一次即可。）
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
  5. 半径按 102 : 181 缩放（取 `commonIons[]` 里 Na⁺ 与 Cl⁻ 的 `radiusPm`），颜色沿用 CPK 但提高明度差。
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

### 9.1 `releasenote.md` 的版本号规则（v2.1 新增，2026-12-13 按「灵活发版」调整）

- **每天都写**，不改习惯。
- **非发版日**：front matter 填 `version: pending`。CI 的 notes 步骤按 `version` 精确匹配，
  `pending` 匹配不到任何 tag，所以不会被误拼进 Release 正文。
- **决定发版时**（收口日，或你说「今天这些够发一次」的任何一天，见 §14.0）：
  把**这次 Release 覆盖的所有天**（即上一次发版之后的全部 `dayNN-*/releasenote.md`）
  的 `version` 统一从 `pending` **回填**成目标版本号 —— 不只是发版当天那一篇。
  CI 会把它们按天顺序拼成一篇，`---` 分隔、`##` 降为 `###`。
- **目标版本号怎么取**：第二位随阶段、第三位是「这个阶段第几次发布」，
  取 `git tag` 里的下一个未用号（`git tag --sort=-v:refname | head -5`）。
- 为什么不用「非发版日预先填目标版本号」：那样 `v0.4.0` 一打，CI 可能同时命中本阶段所有文件，
  正文里出现互不衔接的段落，且顺序取决于 `find` 的目录遍历顺序。
- 阶段收口那一篇要**包含本阶段上次发版之后的全部用户可见变化**，不是只写当天。
  （D24 就是这样：`0.3.1` 一次拼了 D22 / D23 / D24 三篇。）

---

## 10. 技术债偿还表（v2.1 修正）

| 债务 | 偿还日 | 做法 | 验证 |
|---|---|---|---|
| T5 元素数据不完整 | D22 | 补 `neutronCount` / `block` / 离子半径（合并进 `commonIons[]`）+ 5 条校验 | **已完成**，见 §1.2 |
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
    // v2.1 修订：契约里原有的 orbital / cloud 两个下标【没有】搬进来，见 D23 备注。
};
// 派生值一律现算：电子数 = z - charge；排布 = makeIon(charge).subshells
// 不由 AtomState 缓存 —— 缓存就要写"什么时候失效"，那是 bug 温床。
// 另外提供 select(z) / addCharge(±1) / registeredIon(e) 三个小方法：
// 「换元素回中性」「电荷夹在 [-4, z]」「反查登记过的离子」都是同一个语义，
// 让每个调用点各写一遍必然写出三种微小差异。

// orbital/element.h  (D23 新增)
// 按主量子数 n 聚合电子数，2D 壳层与 3D 壳层共用这一个函数。
// 返回索引 0 对应 n=1，值 = 该层电子总数（Fe → {2,8,14,2}）
std::array<int, 8> electronsByShell(const std::vector<Subshell>& subshells);
int  highestShell(const std::array<int, 8>& shells);   // 要画几层：Fe→4，Fe2+→3
std::string formatShells(const std::array<int, 8>& shells);   // "2 8 14 2"
std::string describeShells(const Element& e, int charge);     // --dump-shells 的报告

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
8. 今天新增的 GL 调用是否在 §17.4 的黑名单里（`glPolygonMode`、`glLineWidth(>1)` 等）。
9. 收口日是否跑过 wasm 编译（`emcmake` + build），结果写「CI 通过 / 未本地验证」。

---

## 14. 版本与 Git 节奏

### 14.0 版本号规则（2026-12-13 定稿，取代此前一次性的「方案 A」）

发版的**时机**是灵活的（你说「今天这些够一次发布」就发），但**号段**有硬规矩：

1. **第一位（`0`）属于整个 0.x 阶段**：直到 D49 收口才进 `1.0.0`。中间任何一次发布都不许动它。
2. **第二位 = 阶段（板块）**，只由 §3 的阶段表决定，与「这个阶段发了几次」无关：
   `A = 0.3`、`B = 0.4`、`C = 0.5`、`D = 0.6`、`E = 1.0`、`F(Web) = 1.1`（`web-v` 独立线）。
   **阶段一换，minor 立刻进位、patch 归零** —— 上个阶段收口是 `0.3.2`，下个阶段也从 `0.4.0` 起。
3. **第三位 = 这个阶段的第几次发布**：从 `.0` 起算，每次发版 +1，只增不减、**永不复用**。
   中途提前发版就消耗一个 patch 号，收口日发「下一个还没用过的号」。

于是只有两种情况：

| 情况 | 阶段内发布 | 收口日版本 |
|---|---|---|
| 只在收口日发一次 | 0 次 | `X.Y.0`（如阶段 B 的 `v0.4.0`） |
| 中途提前发了 n 次 | `X.Y.1` … `X.Y.n` | `X.Y.(n+1)`（阶段 A：D24 发了 `0.3.1`，收口即 `0.3.2`） |

**阶段边界不受发版影响**：提前发版只是把阶段内容分期交付，不改阶段划分、不降收口日的验收标准。

**唯一例外：`1.0.0` 只出现在收口日。** 这个号是「功能完整」的对外承诺，中途提前发版会让它变成
「某一版」，所以阶段 E（D46–D49）中途不发 patch，想提前交付就等到 D49。Web 线同理：
`web-v1.1.0` 只在 D56 打（且由你决定要不要打，见 §14.1）。

操作层硬要求（不因灵活而放宽）：

- 发版前先 `git tag --sort=-v:refname | head -5` 核对「下一个未用号」；**已发过的号不能回收** ——
  `0.3.1` 发出去之后，任何情况下不允许再有 `v0.3.1`（这条踩过一次：D21 把 `0.3.0` 用掉，
  阶段 A 就只能走补丁号）。
- `CMakeLists.txt` 的 `project(VERSION x.y.z)`、**tag 名**、当天 `releasenote.md` 的 `version`
  三者必须一致；tag 前缀 `v`（桌面）或 `web-v`（Web 线）。
- 一次 Release 覆盖多天时，这些天的 `releasenote.md` 全填**同一个**版本号，CI 按天拼成一篇。
- 跨阶段的功能日（不打算发版的日子）仍填 `version: pending`，避免被下一个 tag 一次吸进去。
- 时机你定、动作我备：改版本号、对齐 `releasenote`、跑回归、给 commit / tag 命令；
  `git tag` 与 `push` 由你执行。
- 门槛不降：三平台 CI 绿、本地编译零告警、当天画面真机看过、文档与 `releasenote.md` 已提交
  （且**在打 tag 之前**提交）。

**预期版本表**（按「每阶段只在收口日发一次」的假设排，实际以 §14.0 的进位规则为准）：

| 版本 | 时间 | 内容 |
|---|---|---|
| v0.3.0 | **D21，已发**。tag 打在 `3e652e4`（含 `day21-架构拆分/releasenote.md`，version 0.3.0） | 架构拆分 |
| **v0.3.1** | **D24，已发（2026-12-13）** | 原子视觉补完三件：元素数据补全、`AtomState` + 2D 玻尔视图、3D 核与电子壳层 |
| **v0.3.2** | D27 | 离子化合物 + 电子跃迁 + 收口整理（阶段 A 收口） |
| v0.4.0 | D33 | 晶体 |
| v0.5.0 | D40 | 编辑器 |
| v0.6.0 | D45 | Vim UI |
| v1.0.0 | D49 | 收尾 |
| **`web-v1.1.0`** | D56 | Web / WebAssembly 网页版（阶段 F，见 §17）。**tag 名带 `web-` 前缀**，走独立 workflow |

> 两条版本线是**并列**的：`v1.0.0` 是「桌面功能完整」，`web-v1.1.0` 是「同一套行为能在浏览器里跑」。
> 不把 Web 塞进 v1.0.0，是因为 v1.0.0 的验收标准（CI 三平台 + 文档 + 干净机器可运行）已经够重，
> 再加一个「首次真正跑通 wasm」会让收口日必然超期。
>
> 桌面是否在 D56 同时打一个 `v1.1.0` 由你定。若只打 `web-v1.1.0`，桌面最新 Release 就停在 `v1.0.0`
> —— 因为 1.1.0 的新增内容只有「能在浏览器里跑」，桌面包本身没有新东西，这样反而诚实。

> **这条规则的第一个实例就是本次**：`v0.3.0` 在 D21 用掉了 minor，阶段 A 只能走补丁号；
> D24 你提前发了一次（`0.3.1`），阶段 A 收口因此落在 `0.3.2`。
> 此前写死的「方案 A：D27 收口 = `0.3.1`」只是一次性结论，现已并入上面的通用规则；
> 方案 B（`CMakeLists` 退回 `0.2.3` 再打 `v0.3.0`）因会让版本号倒退，永久作废。

铁律不变：**版本号唯一来源是 `CMakeLists.txt` 的 `project(VERSION x.y.z)`**（经 `APP_VERSION` 打印），
tag 名、`releasenote.md` 的 `version` 都必须与它一致，否则 CI 拼不出正文、包内版本与 tag 自相矛盾。

提交粒度：每天至少一条 `feat(...)` 或 `fix(...)`；文档单独一条 `docs(devlog): 第 NN 天...`；
收口日一条 `refactor(...)`。tag 打在**发版日最后一个 commit** 上（可能是收口日，也可能是提前发版的
某一天），且该 commit 必须已包含当天的 `releasenote.md`。

### 14.1 两条发布线（2026-12-12 定）

| 触发 | workflow | 产物 | 是否发 Release |
|---|---|---|---|
| push `main` | `build.yml`（现有） | 三个桌面包 | 否，只编译验证 |
| tag `v*` | `build.yml`（现有） | 三个桌面包 | **是**，正文来自 `releasenote.md` |
| push `main` | `web.yml`（D50 新建） | `molecule_viewer.{html,js,wasm,data}` 上传为 artifact | 否，只验「还能编过」 |
| tag `web-v*` | `web.yml` | 同上 + 打包成 zip | **是**，独立 Release |
| `workflow_dispatch` | 两者都支持 | 同对应线 | 视 tag 而定 |

四条硬约束：

1. **`build.yml` 永不出现任何 wasm 步骤。** 网页版编译失败不许拖垮桌面发布，反之亦然。
   两个 workflow 彼此不 `needs`、不共享 job。
2. **日常阶段收口（`v0.3.1`…`v1.0.0`）只要求 `web.yml` 绿**，不产生任何进 Release 的 wasm 文件；
   artifact 默认 7 天后自动过期，不是发布物。
3. **想发一次网页版 = 打一个 `web-vX.Y.Z` tag。** 只有你说「这个大功能做完了」，才打这个 tag。
   **已核对 `build.yml` 不会被误触发**（这是「日常版本不受影响」的关键）：
   `on.push.tags: ['v*']` 要求 tag 名以 `v` 开头，`release` job 又加了
   `if: startsWith(github.ref, 'refs/tags/v')` 作双保险。`web-v1.1.0` 两条都不满足，
   所以打这个 tag 时三个桌面 job 与 release job **一个都不跑**，
   不会出现「发网页版顺手把三个桌面包重发一遍」的副作用。
4. **版本号铁律对 web tag 同样成立**：`web-v1.1.0` 里的 `1.1.0` 必须等于 `CMakeLists.txt` 的
   `project(VERSION ...)`。打 `web-v*` 之前先确认 `CMakeLists` 已经升到位，否则包内自报版本与 tag 不符。

> 为什么不把 web job 塞进 `build.yml`：那要改 release job 的 `needs`、下载与收集逻辑，
> 而 `build.yml` 是你维护的文件，且现在三平台发布是稳的。独立 workflow 的代价只有一个新文件，
> 收益是「桌面发布链路完全不动」。
>
> `web.yml` 会**复制一份** `build.yml` 里「按 `version` 匹配 `releasenote.md` 并拼正文」的脚本
> （约 30 行 shell）。看起来重复，但两个 workflow 各自自洽、其中一个坏了不影响另一个；
> 若以后要抽成 composite action 再抽，不在 D50 做。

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
| M5.3 发布与 WASM 验证 | D49 + **D50–D56** | 发布留在 D49；WASM 从「发布时顺手验一次」升级为独立阶段 F（tag `web-v1.1.0`，独立 workflow） |

---

## 16. 开工前状态核对（2026-12-19 复核）

### 16.1 已完成

| 项 | 状态 | 证据 |
|---|---|---|
| Day 21 代码提交并推送 `main` | **完成** | 六个 commit：`571230b`（`app/`）→ `75e231d`（命令行）→ `4a931fe`（`render/`）→ `5afa568`（`ui/control_panel`）→ `40eef43`（`main.cpp` 2200→368）→ `74a2cff`（README/AGENTS） |
| Day 21 交付文档进 git | **完成** | `3e652e4` 提交了 `devlog/day21-架构拆分/` 三份文档，`releasenote.md` 的 `version: 0.3.0` |
| 两份计划文档进 git | **完成** | 同一提交 `3e652e4` |
| `v0.3.0` tag | **完成** | tag 指向 `3e652e4`，该 commit 里已包含 `releasenote.md`，CI 能拼出正文 |
| `--dump Fe` 基线 | **完成** | 36 元素、无中子数、无离子半径、`commonIons` 是纯整数 → D22 按「11 → 15 字段」补 |
| §0.1 五个决定 | **有效** | 阶段 A 六天、新目录并存、`version: pending`、版本号通用规则（§14.0）、阶段 F（Web） |

### 16.2 待办（都不阻塞 D22）

| # | 事项 | 说明 |
|---|---|---|
| 1 | HiDPI（200% 缩放）下目视一次 | D23/D24 已在 1100×700 / 100% 缩放的真机截图（GTX 1650 / OpenGL 3.3）验证；高分屏下的 2D 点径、字号与壳层透明度还没看过 |
| 2 | 确认 `v0.3.1` 的 Release 正文正确 | 应拼成三段（`## 第 22 天` / `第 23 天` / `第 24 天`，`---` 分隔）；正文为空说明 `version` 匹配失败，回来改三份 `releasenote.md` |
| 3 | 需要时再定：CI 是否加 wasm job / Web 版定位 | 见 §17.5，D50 之前定即可 |
| 4 | D25 / D26 的 GUI 视觉自查 | 用户 2026-12-19 要求不再自动截图；晶体界面、能级图点击/2D 跳层/3D 闪光由用户自行打开查看，预期结果见 `devlog/day26-电子跃迁/使用说明-第26天-电子跃迁.md` §五.7 |
| 5 | 打 tag `v0.3.2` 并确认 Release 正文 | `git tag --sort=-v:refname \| head -3` 应显示 `v0.3.2`；正文应拼成三段（第 25 / 26 / 27 天，`---` 分隔）；为空说明三份 `releasenote.md` 的 `version` 不匹配 |

> 现状快照（每次复核时更新这一节，不要另开文件）：
> 最新 tag = `v0.3.1`（D24 收尾）—— **待用户打 `v0.3.2`**；`CMakeLists` 版本 = `0.3.2`、
> `main.cpp` = 244 行、`app/window.cpp` = 124 行、`renderer.cpp` = 1207 行、`cli.cpp` = 861 行、
> `element.cpp` = 1107 行、`tests/`（`check.h` 90 + `test_element.cpp` 280 + `test_crystal.cpp` 144）（`wc -l` 2026-12-19 复核）。
> **D22–D27 已完成**：D25 NaCl 离子晶体、D26 电子跃迁（+ 控制台全英文 ASCII）、
> D27 阶段 A 收口（`app/window.*`、`render::drawScene/printContextInfo`、`scene::printMoleculeSummary`、
> `tests/` CTest 2 组 915 断言、`main.cpp` 412→244、`CMakeLists` 升 `0.3.2`）。
> D25 / D26 / D27 三份 `releasenote.md` 的 `version` 均为 **`0.3.2`**（D25/D26 原 `pending` 已回填）。
> 本地已验证：全新目录 0 warning、`ctest` 2/2 passed、25 条 `--dump*` 命令重构前后逐字回归
> （除 `--help` / `--version` 首行 `0.3.1→0.3.2`）、glad include 恰好 3 行、`data/ scene/` 无 `gl[A-Z]`；
> **wasm 编译未执行**（沙箱无 emcc，`build.yml` 无 wasm job）且按用户要求未启动 GUI 截图。
> 下一天是 **D28（阶段 B 第 1 天：晶体数据格式补全与加载器加固）**；
> 用户已说明后续会调整开发计划、朝**原子 / 结构化学**方向继续完善 —— 改计划前先读 §0.1 与本节。
>
> **原先挂着的两件事已定（2026-12-12 晚，见 §17.5）**：CI 用独立 `web.yml` 补 wasm 编译验证
> （**不改 `build.yml`**）；Web 版做**完整版**（保留导入/导出）。日常 Release 不带 wasm。
> D22–D49 只需要遵守 §17.1 的三条贯穿约束。

---

## 17. 阶段 F：Web / WebAssembly（D50–D56，tag `web-v1.1.0`）

**阶段目标**：同一套代码，在浏览器里能打开、能旋转、能看全部可视化，并能导入/导出自己的分子。
**阶段完成定义**：手机浏览器打开链接 → 选 Fe → 切 2D/3D → 加减电子 → 打开晶体 → 拖入一个 .mol 看到自己的分子。

### 17.1 为什么排在最后，而约束从 D22 就生效

**排最后**：Web 不是新功能，是把桌面已验收的行为搬进浏览器。先有稳定的行为，才有「搬」的基准；
反过来先做 Web，等于在移动靶上打靶。

**约束提前到 D22**：如果 28 天的代码攒到 D50 一次性搬，会发生两件坏事：

1. 编译错误集中爆发（GLSL ES 差异、`glPolygonMode` 之类），一天修不完，阶段 F 直接超期；
2. 更糟的是**设计已经定型**：比如 D29 的晶胞线框如果用了 `glLineWidth(1.5)`，WebGL 里它被忽略，
   要改成三角形带就得回头改 D29 的代码——跨 20 天的返工。

所以三条**贯穿约束（不占天数）**：

1. 每个阶段收口日跑一次 wasm 构建（D27 / D33 / D40 / D45 / D49）。由 `web.yml` 在每次 push `main`
   自动跑，产物只上传为 artifact（默认 7 天过期），**永不进 Release**。
   这一步只验「还能编过」，不验运行效果，**也不发布**——「编译验证」和「对外发网页版」是两件事。
2. 新代码遇到平台差异必须 `#ifdef __EMSCRIPTEN__` 隔离，不许把 `_WIN32` 之类的分支散进通用逻辑。
3. 不写 WebGL 不支持的调用，清单见 §17.4。**写之前先看一眼表，比搬完全部再改便宜 20 倍。**

### 17.2 现状：已有什么、缺什么（2026-12-12 实测）

**已有**（第 10–14 天就埋进去了，不是白纸）：

| 已有能力 | 位置 |
|---|---|
| CMake Web 分支：`SUFFIX .html`、`-sUSE_GLFW=3`、强制 WebGL2、`ALLOW_MEMORY_GROWTH`、`--preload-file assets@assets` 与 `src/shaders@src/shaders`、Release 加 `-O3` | `CMakeLists.txt` 第 230–256 行 |
| 主循环适配 | `main.cpp:356` `emscripten_set_main_loop(renderFrame, 0, 1)` |
| 头文件切换 GLES3 / glad | `main.cpp:28` |
| 无命令行参数的 CLI | `cli.cpp:145` 的 `#ifdef __EMSCRIPTEN__` 直接返回默认 Options |
| 示例分子下拉框代替文件对话框 | `ui/control_panel.cpp:29`、`:161`（5 个内置分子） |
| Web 下关掉 Ctrl+O、关掉 drop 回调、Esc 不关页面 | `app/input.cpp:175 / 227 / 271` |
| 路径三级回退的 Web 分支、着色器版本分支 | `path_utils.h`、`shader.h` |
| 点云不依赖 `GL_PROGRAM_POINT_SIZE` | `render/renderer.cpp:8` 的 `#ifndef` |
| 文件对话框的 Web 占位分支 | `file_dialog.h:128`（当前直接返回「网页版暂不支持文件对话框」） |

**缺**（这才是阶段 F 要干的）：

| 缺什么 | 现状 | 影响 |
|---|---|---|
| 从未真正运行过 | 第 14 天只做到「能编译」 | 首帧、交互、渲染效果**全部未验证** |
| CI 没有 wasm job | 三个 job 全是桌面（Linux / MSVC / MinGW） | 回归没人看守，Web 会悄悄编不过。**D50 用独立的 `web.yml` 补上，不塞进 `build.yml`**（§14.1） |
| 浏览器里打不开本地文件 | `openMoleculeDialog()` 返回错误串 | 用户只能看 5 个示例分子 |
| 拖拽不支持 | Emscripten 的 GLFW 移植没实现 drop | 少一个入口 |
| 触控 / 小屏布局 | 面板按 1100×700 设计，`SCR_WIDTH/HEIGHT` 是常量 | 手机上没法用 |
| 体积与首屏未知 | 从未看过 `.wasm` / `.data` 多大 | 可能首屏十几秒 |
| 没有部署 | 没有 Pages / 托管配置 | 没有「网页版链接」这回事 |

> 注意 `build-web/` 已被 `.gitignore` 的 `build-*/` 覆盖，构建产物不会误提交。

### 17.3 七天拆解

#### D50 打通构建 + 可选开关 + 独立 `web.yml`

- **目标**：`emcmake` 能出 `molecule_viewer.html`；桌面构建**行为完全不变**；CI 有一条只编译不发布的 web 线。
- **做法**：
  1. 激活 emsdk（≥ 3.1.50），跑
     `emcmake cmake -S . -B build-web -DCMAKE_BUILD_TYPE=Release && cmake --build build-web`，
     把报错一条条修（大概率是 GLSL ES 版本、GLFW 头、`glPolygonMode`）。
  2. **`CMakeLists.txt` 加显式的可选开关**（这就是「作为可选选项包含在项目里」的落点）：

     ```cmake
     option(MV_BUILD_WEB "构建 WebAssembly 版本（必须配 Emscripten 工具链）" OFF)
     if(MV_BUILD_WEB AND NOT EMSCRIPTEN)
         message(FATAL_ERROR
             "MV_BUILD_WEB=ON 需要 emcmake 工具链。\n"
             "    emcmake cmake -S . -B build-web -DMV_BUILD_WEB=ON\n")
     endif()
     ```

     主判据仍然是现有的 `if(EMSCRIPTEN)` / `else()`，`MV_BUILD_WEB` **只做意图声明与防呆**：
     防止有人用普通 gcc 加 `-DMV_BUILD_WEB=ON`，编出一份「以为是网页版」的桌面可执行文件。
     **桌面分支不读这个变量**，所以桌面构建的配置、编译、产物一个字节都不变。
  3. 新建 `.github/workflows/web.yml`（**完全不碰 `build.yml`**）：setup-emsdk → emcmake → build →
     上传 artifact `web`（四个文件）。触发条件照 §14.1。
  4. 打印产物原始大小与 gzip 后大小。
- **验收**：
  - `cmake -S . -B build` 仍能正常配置编译，`--version` 输出与 D49 逐字相同（桌面零回归）。
  - `cmake -S . -B build -DMV_BUILD_WEB=ON`（普通工具链）报出上面那条 FATAL_ERROR，而不是静默成功。
  - CI `web.yml` 绿，artifact 里有四个文件。
  - **`build.yml` 的 `git diff` 为空。**
  - 本机 `python3 -m http.server` 打开 `build-web/molecule_viewer.html` 能出窗口。
- **备注**：**沙箱没有 emcc**，所以「本机验证」这两条只能由你在真机或看 CI artifact 完成；
  我只写「CI 编译通过 / 未本地运行」。
- **预估**：1 天

#### D51 首屏、内存与资源清单

- **目标**：能打开，且不是「等半分钟」。
- **做法**：
  1. 核对 preload 清单：D22–D56 新增的数据文件（`assets/data/crystals/*.json`、`transitions.json`）
     **必须放在 `assets/` 下面**，否则浏览器读不到。这条从 D22 起就是目录约束。
  2. `-sINITIAL_MEMORY` 定初值、`ALLOW_MEMORY_GROWTH` 保留；点云最大点数按设备上限自适应
     （手机上 20 万点会 OOM）。
  3. `-sENVIRONMENT=web`、`-sASSERTIONS=0`（Release），只导出真正需要的 runtime 方法。
  4. 设体积预算并在 CI 里打印：`.wasm` ≤ 4 MB、`.data` ≤ 2 MB、gzip 后总计 ≤ 3 MB。
- **验收**：localhost 冷缓存首屏 < 3 s；点云拉到 20 万点不崩（真机）；CI 日志里能看到三个体积数字。
- **预估**：1 天

#### D52 浏览器内文件输入（这是 Web 化的核心一天）

- **目标**：用户能打开自己的 `.mol` / `.pdb`，不只是 5 个示例。
- **做法**：
  1. 面板加「打开本地文件」按钮 → 用 `EM_ASM` 动态建一个隐藏的
     `<input type="file" accept=".mol,.pdb">`，`change` 时用 `FileReader` 读成 `ArrayBuffer`。
  2. 字节写进 MEMFS：`FS.createDataFile("/tmp", name, data, true, true)`，
     返回 `/tmp/<name>` 给 C++，**复用现有 `loadMoleculeFile()`**，不另写解析器。
  3. 拖拽：给 canvas 挂 HTML5 的 `dragover` / `drop`（`EM_JS` 或 index.html 模板），同样先写 MEMFS 再加载。
     **不要指望 `glfwSetDropCallback`**，移植层没实现。
  4. `file_dialog.h:128` 的 Web 分支从「暂不支持」改成走上面这条路。
  5. 重名策略写死并写进文档：同名文件加递增后缀，不覆盖。
- **验收**：拖一个 .pdb 进画布能加载；点按钮选文件也能加载；面板显示文件名；解析失败复用现有 `statusMsg` 报错。
- **预估**：1 天

#### D53 交互、触控与小屏布局

- **做法**：
  1. 触控：单指拖动旋转、双指捏合缩放（自己算两指距离比值，ImGui 只读事件）。
  2. DPR：canvas 尺寸 × `devicePixelRatio`，避免高 DPI 屏上发糊。
  3. 小屏：< 700 px 宽时面板改为「抽屉 + 底部状态行」，与 D41–D45 的 Vim 状态栏天然兼容。
  4. 键盘焦点：canvas 要有 `tabindex` 并在点击时聚焦，否则 D42 的 hjkl 在浏览器里收不到。
- **验收**：Chrome 手机模拟 390×844 下能切元素、切 2D/3D、加减电子；双指能缩放；Retina 上不发糊。
- **预估**：1 天

#### D54 中文与字体（0.5 天，可砍）

- **做法**：评估在 Web 上加载中文字体子集（GB2312 常用字约 3–4 MB 原始、gzip 后 ~1.5 MB）。
  超出 D51 的体积预算就维持全英文 UI，`nameZh` 只放进 tooltip 的第二行。
- **验收**：要么中文正常显示，要么在文档里明确写「`web-v1.1.0` 仍全英文」。
- **备注**：这与 plan1 Q5「暂时全英文」一致；真做了就把 Q5 的结论改成 B，并同步 plan1 §13。
- **预估**：0.5 天

#### D55 状态持久化、URL 与小文件导出

- **做法**：
  1. Web 的「命令行」就是 URL：支持 `?mol=water&element=Fe&charge=2&view=3d`，
     **语义必须与桌面 CLI 一致**，不许两套解释（`element=fe` 小写也要认）。
  2. localStorage 存相机角度与当前选择；「复制链接」按钮走 `navigator.clipboard`。
  3. 导出 .mol 变成浏览器下载（Blob + `a[download]`），复用 D38 的 `molfile_writer`。
- **验收**：刷新页面状态不丢；把链接贴到另一个标签页能复现同一个画面；导出的文件能被桌面版打开。
- **预估**：1 天

#### D56 收口：部署 + 文档 + 发版（`web-v1.1.0`）

- **做法**：
  1. 静态托管（GitHub Pages 或任意静态服务器）发布 `build-web/`；
     注意子目录部署要用相对路径，否则 `.wasm` / `.data` 全 404。
  2. README 加在线 demo 链接与「Web 版限制」表（不能写本地任意路径、无系统对话框、无多线程）。
  3. 写 `devlog/day50-56-web/`：体积与首屏数据、浏览器兼容矩阵（Chrome / Firefox / Safari-iOS）。
  4. `CMakeLists.txt` 升到 `1.1.0`（tag 与包内版本必须一致）。
  5. 打 **`web-v1.1.0`**（不是 `v1.1.0`），由 `web.yml` 生成**独立 Release**，
     正文取 `devlog/day50-56-web/releasenote.md`（`version: 1.1.0`），附件为 wasm zip + 在线链接。
- **验收**：
  - iOS Safari 与 Android Chrome 各能打开一次并完成一次完整操作（导入一个自己的 `.mol`、导出一次）。
  - README 的链接可用；从 Release 下载的 zip 解压后 `python3 -m http.server` 能跑起来。
  - **`build.yml` 全程零改动**；本次 tag 不影响任何桌面包。
- **注**：桌面要不要同时打 `v1.1.0` 由你定（§14 已说明两种选择各自的含义）。
- **预估**：1 天

### 17.4 Web 与桌面的差异清单（写代码时对照，别攒到最后）

| 项目 | 桌面 | Web / WebGL2 | 处理方式 |
|---|---|---|---|
| GLSL 版本 | `#version 330 core` | `#version 300 es` + `precision highp float` | `shader.h` 已有分支；新增 shader 照抄 |
| `glPolygonMode` | 可用 | **WebGL 里没有这个函数** | 禁止使用；线框一律 `GL_LINES`（D29 已如此） |
| `glLineWidth(>1)` | 多数驱动支持 | **常被静默忽略，实际 1 px** | 要粗线就画三角形带；否则接受 1 px 并写进限制 |
| `gl_PointSize` | 需 `GL_PROGRAM_POINT_SIZE` | GLES3 里直接写即可 | 已用 `#ifndef __EMSCRIPTEN__` 隔离 |
| 主循环 | `while` + `glfwWindowShouldClose` | `emscripten_set_main_loop` | 已就位；注意 `simulate_infinite_loop=1` 时 main 不返回，状态必须全局（这也是 `inline` 全局变量的原因） |
| 打开文件 | 路径 + zenity / Win32 | MEMFS + `<input type=file>` | D52 |
| 拖拽 | `glfwSetDropCallback` | 浏览器 `drop` 事件 | D52 |
| 键盘 | GLFW key callback | canvas 必须先获得焦点 | D53 |
| 线程 | 可用 | 默认单线程 | 不引入线程（也不用 `-pthread`） |
| 字体 | 系统字体 | 必须打包/内嵌 | D54，或维持英文 |
| 显存/内存上限 | 按显卡 | 浏览器 heap 上限（32 位地址空间） | D51 按设备自适应点数 |

### 17.5 已定的三件事与待你做的一次性配置

**已定（2026-12-12 晚，见 §0.1 表 2）**：

| # | 结论 | 影响 |
|---|---|---|
| 1 | 网页版做**完整版**，保留 D52（导入本地分子）与 D55（导出） | 阶段 F = 7 天，不缩到 6 天 |
| 2 | 构建是**可选目标**：真正的开关是 `emcmake` 工具链，另加 `MV_BUILD_WEB` 防呆 | D50 加 option；桌面构建零改动 |
| 3 | **日常 Release 不带 wasm**，网页版走独立 `web.yml` + `web-v*` tag | `build.yml` 一行不改 |

**需要你做的一次性配置（D50 那天）**：

- 仓库 Settings → Actions → General → Workflow permissions，确认允许
  `Read and write permissions`（新建的 `web.yml` 要创建 Release，需要这个权限；现有 `build.yml` 已经能用，
  说明大概率已经开着，确认一下即可）。
- 若要部署到 GitHub Pages：Settings → Pages → Source 选 `GitHub Actions`。
- **不需要你改 `build.yml`**。`web.yml` 是新增文件，由我写，写完给你逐行说明。
  若你希望 web 的编译验证也不要自动跑（只在手动 `workflow_dispatch` 时跑），告诉我，我把 `on.push` 去掉即可。

**仍然开放、D50 之前定就行的两件小事**：

- 部署位置：GitHub Pages（需 public 仓库或 Pro）还是其他静态托管。默认按 Pages 排。
- 独立域名：默认用 `用户名.github.io/仓库名/` 子路径，此时必须用相对路径加载 `.wasm`/`.data`（D56 已列）。

### 17.6 风险与应对

| 风险 | 概率 | 影响 | 应对 |
|---|---|---|---|
| 沙箱没有 emcc，所有 Web 结论只能靠 CI / 你真机 | 高 | 反馈慢、易写错 | 改完就推，看 CI artifact；文档一律写「未本地运行」 |
| WebGL2 不支持 `glPolygonMode` / 粗线 | 高 | 晶胞线框效果打折 | D29 起就用 `GL_LINES`；粗线改三角形带 |
| 28 天代码攒到 D50 才搬，差异集中爆发 | 高 | 阶段 F 超期 | §17.1 的贯穿约束：每收口日跑一次 wasm 构建 |
| 20 万点云在手机上 OOM | 中 | 页面直接崩 | D51 按设备自适应上限 |
| `.wasm` + `.data` 体积超标 | 中 | 首屏十几秒 | D51 设预算并在 CI 打印；必要时分子改成按需 fetch |
| iOS Safari 的 WebGL2 行为差异 | 中 | 打不开 | D56 兼容矩阵实测；最坏降级到 WebGL1（代价：GLSL 要两套） |
| ImGui 在浏览器里的软键盘 / IME | 中 | 手机上打不了字 | D53 用 `tabindex` + ImGui 的 char 回调；实在不行命令模式只在桌面可用 |

### 17.7 做完之后「非目标」仍然是非目标

Web 化**不改变** plan1 §2.2 的非目标清单：不做移动端原生 App、不做服务器端渲染、
不做多人在线协作。网页版只是「同一份 C++ 换了个运行时」，不是新架构。

---

## 18. 文档收尾

- 每次改本文件，都在 §0.2 的修订表里加一行，写清「改了哪一节、为什么」。
- 阶段 F 的七天文档单独放 `devlog/day50-56-web/`，每份 `releasenote.md` 照 §9.1 的规则
  （非发版日 `version: pending`，D56 那份填 `1.1.0`）。
- **网页版的 Release 正文只由 `web.yml` 读取**，读的是 `version: 1.1.0` 那份 `releasenote.md`；
  `build.yml` 打 `v*` 时不会把它带进桌面包的说明里（版本号不匹配，自动跳过）。
  也就是说 `1.1.0` 这个版本号**只属于 `web-v1.1.0` 这一次发布**，不会被桌面线误用。


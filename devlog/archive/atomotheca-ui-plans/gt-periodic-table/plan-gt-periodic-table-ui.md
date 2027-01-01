# Atomotheca GT 系元素周期表 UI 开发计划

> 版本：v1.0（草案，待确认）
> 日期：2026-12-25
> 前置：先完成 `../vim-ui/plan-vim-ui.md` 的阶段 E（D43–D49，0.7.0，Vim 式 Shell）
> 建议排期：阶段 **P**，D50–D54，收口 **0.7.1**；若插在 E 后，原阶段 F（分子编辑器）整体顺延 5 天。若不想顺延，可把 P 并入 E 的 D43–D54，二者只做其一时告诉我。
> 上游数据：`references/data/`（GTNH 2.9.0 / GT5U `5.09.54.265` + GTM 1.20.1）
> 视觉参考：`references/mockups/`（旧配色布局稿）+ `references/data/gtnh-2.9.0-palette-preview.png`（新配色总览）

---

## 0. 一页速览

### 0.1 范围

在 Vim 式 Shell 的 Periodic Table 面板里，实现两套配色和 GT 材料形态：

- **Textbook 模式**：沿用现有 10 类分类色，不整格换色，不画材料图标。
- **GregTech 模式**：深色格 + 元素色细边框 + 按物质形态绘制的矢量图标（锭 / 粉 / 流体单元 / 液滴 / 等离子体 / 色块 / 宝石）+ 底部符号。
- **数据来源**：默认 `gt` = GT5（GTNH 2.9.0，76 个元素）优先，缺失的 42 个由 GTM（GTCEu 1.20.1）补齐；保留 `gt5` / `gtm` 两个单独子源的切换能力。
- **多形态切换**：一个元素可同时有 `ingot / dust / cell / plasma / gem` 或 GTM 的 `gas / liquid / fluid / plasma`，按元素记住当前选中的形态；支持 `f` / `F` 与 `:form` 切换。
- **流体双画法**：GT5 的 `cell` 默认画 GTNH 风格流体单元，可全局切到 AE2 风格液滴；`plasma` 同样有单元 / 发光液滴两版。
- **收录范围**：P1–P5 只做周期表面板与全屏视图，不碰 3D 球体配色（仍 CPK），不改分子编辑器（F）。

### 0.2 阶段拆分（建议 D50–D54）

| 天 | 主题 | 收口 |
|---|---|---|
| P1 D50 | GT 元素表数据层、颜色纯函数与单测 | 118 条可加载、校验通过 |
| P2 D51 | 16×16 矢量材料图标库（8 种形态 + 组合） | 图标形状与参考一致 |
| P3 D52 | 周期表 GT 配色、`PALETTE` 切换、详情 / tooltip / 图例 | 面板模式可看可用 |
| P4 D53 | 多形态切换、`:form`、`fluidicon`、按元素记忆 | 形态按钮与快捷键可用 |
| P5 D54 | 全屏视图、`gt5/gtm` 子源、响应式、回归与文档 | 0.7.1 收口 |

### 0.3 与现有文档的覆盖关系

| 项 | `vim-ui/plan-vim-ui.md` | 本计划 |
|---|---|---|
| UI 语言 | 英文 ASCII（无中文字体包） | **保持**；元素详情只显示英文名，不显示中文名（旧 mockup 中的“硅/金”等视为草图排版） |
| Periodic Table 面板宽度 | §5.2 写 548 | **覆盖为 `min(720, W−24)`**（1440 宽时取 720，靠右上 `(W−720−24, 54)`）；高度按内容自适应并 clamp |
| `:table` | 打开周期表面板 | **保留**；新增可选参数 `:table [panel|full]`（默认 `panel`） |
| 新模式 | 无 | 不新增 `Mode` 枚举；周期表使用 `ShellState` 中的面板 / 视图状态与 `focus` |
| 命令表 | 无 `:palette` / `:form` | 追加 4 条：`:palette`、`:form`、`:set fluidicon`、`:table [full]`（补全 / Help 自动带出） |
| 旧 `element-palettes` 视觉稿 | — | **只作布局/交互参考**：其中配色、形态统计（39 锭 / 17 粉 / 11 气 / 2 液 / 49 色块）与 `#4CC3FF` 等色值来自 GTCEu 旧表，已被 `references/data/` 的 GTNH 2.9.0 数据取代 |

---

## 1. 数据契约（P1）

### 1.1 资源文件

- 新增 `assets/data/gt_elements.json`：由 `references/data/gt-merged-elements.json` 派生，保留 118 个元素、`Z` 连续、合并结果 + `gt5` / `gtm` 摘要。不要三份 JSON 同时进 `assets/`，只保留这一份单一来源。
- 现有 `assets/data/elements.json` **不动**；GT 表按 `Z` 与 `ElementDatabase` 对齐，不复制原子量、电子排布等化学字段。
- 资源查找继续走 `pathutil::resolveResource()`（CWD → exe 目录 → 上级），与现有 JSON 一致。

### 1.2 JSON 结构（字段以此为准）

```json
{
  "schema": "atomotheca.element-series.v1",
  "series": "gt-merged",
  "elements": [
    {
      "Z": 6,
      "symbol": "C",
      "name_en": "Carbon",
      "color_hex": "#141414",
      "ui_color_hex": "#6b6b6b",
      "color_source": "gt5",
      "forms_source": "gt5",
      "forms": [
        { "key": "ingot",  "label_zh": "锭",       "icon": "ingot",       "item": "Carbon Ingot" },
        { "key": "dust",   "label_zh": "粉末",     "icon": "dust",        "item": "Carbon Dust" },
        { "key": "cell",   "label_zh": "流体单元", "icon": "cell",        "alt_icons": ["droplet"], "fluid_state": "unspecified", "item": "Carbon Cell" },
        { "key": "plasma", "label_zh": "等离子体", "icon": "plasma_cell", "alt_icons": ["plasma_droplet"], "item": "Carbon Plasma Cell" }
      ],
      "gt5": { "present": true, "color_hex": "#141414", "icon_set": "SET_DULL", "forms": ["ingot", "dust", "cell", "plasma"] },
      "gtm": { "color_hex": "#333030", "secondary_color_hex": "#221c1c", "primary_form": "dust", "forms": ["dust", "liquid"], "icon_set": null }
    }
  ]
}
```

- `Z` 必须 1..118 连续、无重复；`symbol` 与现有 `ElementDatabase` 一致。
- `forms[].key` 白名单：`ingot, dust, cell, plasma, gem, gas, liquid, fluid, none`；未知值读取时报错并跳过该条。
- `present=false` 只出现在 GT5 子表；合并表每条都有可用颜色与至少一个渲染形态（`none` → `swatch`）。

### 1.3 C++ 模块

| 文件 | 职责 | 依赖 |
|---|---|---|
| `src/chemistry/GtMaterialTable.h/.cpp` | 读 JSON、校验、按 Z 查 `GtElementStyle`；提供 `colorFor(Z, source)`、`formsFor(Z, source)`、`defaultForm(Z, source)` | nlohmann/json、无 ImGui/GL |
| `src/ui/color_util.h/.cpp` | 纯函数：`rgbFromHex`、`liftForDarkUi`（HSL 把 L 抬到 ≥0.42）、`borderAlphaFor`（亮度 <0.35→0.78、<0.5→0.62、否则 0.45）、`lighten/darken/mix` | 无 ImGui/GL |
| `tests/test_gt_palette.cpp` | 数据加载 + 颜色 / 形态 / 校验单测 | `chemistry` / `ui/color_util` |

- **单一真源**：JSON 里的 `ui_color_hex` 只作人工对照；运行时以 `color_util::liftForDarkUi(color_hex)` 计算一次并缓存，避免 JSON 与代码不一致。单测拿 JSON 里的 `ui_color_hex` 与函数结果对拍。
- 加载集中在 `main` / app 初始化阶段一次完成；周期表只查缓存，不在渲染循环里解析 JSON、分配字符串或做 HSL 转换。
- 缓存结构（固定大小，避免 118 次 vector 分配）：`std::array<GtResolved, 119>`，含 `rawRgb`、`uiRgb`、`borderAlpha`、`colorSource`、`forms[8]`、`formCount`、`iconSetId`。

### 1.4 数据验收样例

| 检查 | 期望 |
|---|---|
| H | `#0000ff`，forms = `cell, plasma`，source `gt5` |
| C | `#141414`，forms = `ingot, dust, cell, plasma`，source `gt5` |
| Si | `#3c3c50`，forms = `ingot, dust, plasma`，source `gt5` |
| Fe | `#c8c8c8`，forms = `ingot, dust, plasma`，source `gt5` |
| Ne | `#fab4b4`，forms = `gas`，source `gtm`（GT5 缺失） |
| Br | `#912200`，forms = `liquid`，source `gtm` |
| Ge | `#4a4a4a`，forms = `none` → swatch，source `gtm` |
| 计数 | GT5 76 / 缺失 42；合并 118 全覆盖 |

---

## 2. 图标与视觉规范（P2–P3）

### 2.1 图标库 `src/ui/material_icon.h/.cpp`

用 `ImDrawList` 的 `AddRectFilled / AddCircleFilled / AddConvexPolyFilled / AddLine` 绘制，**不引入贴图、不复制 GTNH/GTCEu 的 LGPL 资源**。全部按 **16×16 逻辑像素网格**设计，再按整数倍/比例映射到 18px（面板小格）、26px（全屏格）、38px（详情大图），保留像素物品的硬边感。

| 形态 | 画法要点 | 备注 |
|---|---|---|
| `ingot` 锭 | 斜视锭：顶面亮一个色阶、正面本色、右侧暗 `darken(0.30)`、左上 1px 高光；底边描深色轮廓 | 60 个 GT5 元素有 |
| `dust` 粉 | 堆状轮廓（多边形）+ 左上亮面 + 右下暗面 + 3–4 颗散落颗粒 | 67 个 |
| `cell` 流体单元 | GTNH 风格瓶：上下深色盖/底座、左右玻璃边、中间彩色液柱与液面线、左上 1px 高光、深色外轮廓 | `fluidicon=cell`（默认）；12 个 GT5 元素 |
| `droplet` 液滴 | AE2 风格泪滴：上方尖、下方圆（两个圆 + 顶部三角形拼成轮廓），顶部左上一颗高光，底部略暗 | `fluidicon=droplet`；GTM gas/liquid/fluid 固定用；也作 cell 的替代画法 |
| `plasma_cell` | 单元轮廓同 cell，液柱改成发光色：中心亮白芯 + 外层本色，外圈加 1px 低 α 辉光 | 70 个 GT5 元素 |
| `plasma_droplet` | 液滴轮廓 + 白芯 + 外发光 | `fluidicon=droplet` 时替换 |
| `swatch` 色块 | 圆角方块（`AddRectFilled` 圆角参数），左上高光条、`lighten(.35)` 描边 | 34 个合并元素（GTM 无形态） |
| `gem` 宝石 | 六边形切面 + 顶面亮、侧面暗 | 预留；GT5 元素当前无 |

- 函数签名建议：`void drawMaterialIcon(ImDrawList* dl, ImVec2 center, float size, GtIconKind kind, ImU32 base, float alpha = 1.0f);`
- 栈上 `ImVec2 pts[16]`，不 `new`；每格图元 ≤ 12 个；118 格全画也在预算内。
- `fluidicon` 规则：`cell → cell|droplet`；`plasma → plasma_cell|plasma_droplet`；GTM 的 `gas/liquid/fluid` 永远 droplet（GTM 没有单元物品）；`none → swatch`。

### 2.2 格子参数

| 项 | 面板（1440 基准） | 全屏视图 |
|---|---|---|
| 格子 | 34×34，间距 3 | 60×56，间距 4 |
| 编号 Z | 7px，`#8FA0B3` | 9px |
| 符号 | 9px 居中底部，`#E9EFF7` | 12px |
| 图标 | 18px 居中偏上（用户案 16px） | 26px |
| GT 格底 | `#141A22` | 同 |
| GT 边框 | 1px 元素色，α 由 `borderAlphaFor` 决定 | 同 |
| 悬停 | 边框全亮，底 `#1A2431`，tooltip | 同 |
| 选中 | 2px `#F3F7FC` + 外发光，底 `#1D2938` | 同 + 右侧详情固定在 260px 侧栏 |

- **Textbook 格子保持现状**：`categoryRgb` 10 类背景 + `inkOn` 判定文字色 + 原样选中/悬停；不图标化。
- 选中格与详情高亮同一元素；切换配色不丢选中元素。
- 选中元素若当前形态不是默认形态，详情与格子图标都跟随当前形态。

---

## 3. 交互、命令与状态（P3–P4）

### 3.1 新增命令（命令表追加，补全 / Help 自动带出）

| 命令 | 缩写 | 参数 | 行为 | 补全 |
|---|---|---|---|---|
| `:palette` | 无 | `textbook` \| `gregtech` \| `gt5` \| `gtm`（省略 = 显示当前；`gt` 作为 `gregtech` 的别名接受） | `gregtech` = 合并源（GT）；`gt5` / `gtm` = 选源并切到 GT 模式 | 四个候选 |
| `:table` | `:t` | `[panel]` \| `[full]`（省略 = panel） | 打开面板或全屏视图；`full` 不重复建面板实例 | panel/full |
| `:form` | 无 | `next` \| `prev` \| `auto` \| `<key>`（省略 = 显示当前可用列表） | 修改当前选中元素的形态；`auto` 回默认 | 当前元素可用 form key |
| `:set fluidicon` | 无 | `cell` \| `droplet` | 全局流体/等离子图标画法；与 `:set` 其余 key=value 同一张表 | cell/droplet |

错误文案（英文 ASCII，沿用 `E:` 前缀）：

- `:form gas` 对 Fe：`E: no form 'gas' for Fe (available: ingot, dust, plasma)`
- 无选中元素：`E: no element selected`
- 数据未加载时 `:palette gregtech`：`E: gt palette not loaded (assets/data/gt_elements.json)`

### 3.2 周期表上下文键位（面板或全屏视图聚焦时）

| 键 | 行为 |
|---|---|
| `h j k l` / 方向键 | 在周期表格子上移动选中元素（跨过空格自动跳下一格；不与相机旋转冲突） |
| `f` / `F` | 当前元素形态下一个 / 上一个（只在 GT 模式有效；Textbook 下 `E:` 无操作提示） |
| `i` | 切换当前元素若带替代图标（cell↔droplet、plasma_cell↔plasma_droplet）的全局 `fluidicon`；无替代图标时无操作 |
| `Enter` | 确认当前元素并退出全屏视图（回到 Normal，选中元素与周期表状态保留） |
| `Esc` | 面板：关闭面板；全屏：退出全屏；优先级沿用 `mode::decideEsc` |
| 鼠标 | 悬停 tooltip、点击选中、点击 `PALETTE` 分段、点击详情里的形态 chip、点击 `FLUID ICON` 小开关 |

> 注意：Normal 下无面板聚焦时 `hjkl` 仍是旋转相机；面板内输入仍按 Vim 计划走 `WantCaptureKeyboard`，命令模式下不触发任何周期表键位。

### 3.3 状态与记忆

- `ShellState` 新增（值类型、无堆分配）：
  - `PeriodicPalette palette = Textbook`
  - `GtSource gtSource = Merged`（`Merged | Gt5 | Gtm`）
  - `GtFluidIcon fluidIcon = Cell`
  - `std::array<GtFormKey, 118> selectedForm`（默认 `Auto`）
  - `bool periodicFullView = false`
- **按元素记忆**：`C` 选到 `cell` 后，切到别的元素再回来仍是 `cell`；切到 `gt5` / `gtm` 若该 form 不存在，界面按默认形态渲染（不报错），`:form auto` 清回默认。
- 形态选择只在进程内记忆，不写磁盘（与 Vim 计划的面板位置策略一致）。
- 面板 / 全屏切换不重置选中元素、配色、形态。

### 3.4 详情与 tooltip 文案（English ASCII）

```text
14 Si Silicon
group 14 · period 3 · p-block · config [Ne] 3s² 3p²
FORMS  [INGOT] [DUST] [PLASMA]
GT  #3C3C50   UI #3C3C50   border α 0.45
SRC GT5 · GTNH 2.9.0   iconSet METALLIC
FLUID ICON  [CELL] [DROPLET]
```

- `name_en` 来自数据；**不显示 `name_cn`**（无中文字体时避免方框；旧视觉稿中的中文当作草图）。
- 合并模式下 `SRC` 显示 `GT5` 或 `GTM`（由 `color_source` 决定）；`gt5` 子源下缺失元素显示 `not in GT5` 并提示按 `:palette gregtech` 用 GTM 补齐。
- tooltip：`6 C Carbon · cell · GT5 #141414`；GTM 补齐元素：`35 Br Bromine · liquid · GTM #912200`。
- 图例数字由当前数据运行时计算，不写死旧稿的 `39/17/11/2/49`：
  - 合并：`cell 12 · plasma 70 · ingot 60 · dust 67 · swatch 34`（按各形态统计，元素可重复计数；或按默认形态互斥计数，实现时选一种并在图例标题标注）。
- 3D 球体仍用 CPK；切换配色只改周期表，不改场景光照/材质。

---

## 4. 文件与模块改动（P1–P5）

### 4.1 新增

| 文件 | 职责 | 预算 |
|---|---|---|
| `assets/data/gt_elements.json` | 合并后的 118 元素 GT 数据 | 数据 |
| `src/chemistry/GtMaterialTable.h/.cpp` | 加载、校验、按源取色/形态 | ≤ 260 行 |
| `src/ui/color_util.h/.cpp` | 提亮、边框 α、混合、明暗 | ≤ 120 行 |
| `src/ui/material_icon.h/.cpp` | 16×16 矢量材料图标 | ≤ 300 行 |
| `src/ui/periodic_full_view.h/.cpp` | 全屏周期表 + 侧栏详情 | ≤ 280 行 |
| `tests/test_gt_palette.cpp` | 数据 + 颜色 + 形态单测 | — |

### 4.2 修改

| 文件 | 改动 |
|---|---|
| `src/app/app_state.h` | 加入周期表状态字段（见 3.3），不新增全局状态副本 |
| `src/app/command.h/.cpp`、`command_table.cpp` | 增加 `:palette`、`:form`、`:set fluidicon`、`:table [panel|full]`；动作枚举扩 `SetPalette`、`SetForm`、`SetOption`；参数补全加 palette/form/table 参数 |
| `src/ui/periodic_table.*` | 渲染 Textbook / GT 两套格子、图标、详情、图例、tooltip；不再靠 `periodic_table.cpp` 里旧的硬编码 GT 值（如果不存在则忽略） |
| `src/ui/shell.*` | `:table full` 路由到全屏视图；Esc / focus 优先级纳入全屏视图；绘图调用 `drawMaterialIcon` |
| `src/ui/theme.*` | 补 GT 格色常量（`#141A22` 等）与 icon 颜色辅助；不改全局主题 |
| `src/main.cpp` | 初始化 `GtMaterialTable::loadFromFile`；失败时降级为 Textbook 并在 Output 给一次警告；行数仍 ≤ 220 |
| `CMakeLists.txt` | 加入新 `.cpp` 与 `test_gt_palette` |
| `devlog/*.md`、`README`（只给建议） | 记录阶段 P、命令、配色规则与截图处说明 |

### 4.3 依赖方向

```text
main ─► chemistry/GtMaterialTable ─► JSON
     ─► ui/periodic_table ─► ui/material_icon ─► ImDrawList
                          └─► ui/color_util
     ─► ui/periodic_full_view ─► ui/periodic_table（共享绘制函数 / 布局）
     ─► app/command ─► app/app_state（只出动作，不碰 ImGui/GL）
```

- `GtMaterialTable`、`color_util`、`material_icon` 不 include `<glad/glad.h>`、GLFW；`app/command` 不 include ImGui。
- `ui/periodic_table` 与 `periodic_full_view` 共享格子绘制函数，避免两套颜色/图标逻辑分叉。

---

## 5. 逐日计划（D50–D54，阶段 P，0.7.1）

### P1 / D50 数据层与颜色函数

- **目标**：`gt_elements.json` 可加载、校验、按 Z/源取色与形态；颜色纯函数有单测。
- **涉及**：`assets/data/gt_elements.json`、`GtMaterialTable.*`、`color_util.*`、`main.cpp`、`CMakeLists.txt`、`tests/test_gt_palette.cpp`。
- **做法**：JSON 数组解析为 `std::array<GtResolved,119>`；`present=false` 条目跳过；遇到未知 form 字符串打日志并回退 `none`；`borderAlphaFor` 用相对亮度阈值；`liftForDarkUi` 与 JSON `ui_color_hex` 对拍。
- **验收**：单测全绿；`--dump` 输出逐字不变；`main.cpp` 仍 ≤ 220；`grep glad` 仍 3 行；加载 118 条预算 < 50ms。

### P2 / D51 矢量图标库

- **目标**：8 种 `GtIconKind` 全部可画；颜色/明暗正确；不引入贴图。
- **涉及**：`src/ui/material_icon.*`、临时用一个 `:table` GT 样式或调试网格验证图标（不新增面板）。
- **做法**：16×16 网格坐标函数 `p(x,y) -> ImVec2`；锭、粉、单元、液滴、等离子单元、等离子液滴、色块、宝石；所有点用栈数组；`addStream` 不分配。
- **验收**：在 1440×900 下 18px/26px 图标不糊、不越界；C 四种形态可肉眼区分；`cell` 与 `droplet` 轮廓明显不同；118 格同屏渲染无卡顿。

### P3 / D52 GT 配色与周期表面板

- **目标**：面板内 `PALETTE [Textbook | GregTech]` 可切；GT 格、详情、tooltip、图例完成。
- **涉及**：`periodic_table.*`、`shell.*`、`theme.*`、`command*`（`:palette`、`:table` 参数）。
- **做法**：Textbook 分支保持原 `categoryRgb`/`inkOn`；GT 分支底色 + 边框 α + 居中图标 + 底部符号；`PALETTE` 分段按钮与 `:palette textbook|gregtech` 双向同步；详情显示英文名、颜色、来源、形态、`form` 当前项；图例由数据统计；加 `gt5`/`gtm` 子源支持。
- **验收**：`01`/`02` 布局参考对齐（宽度按 720 覆盖）；H 深蓝、C 深灰、Al 浅蓝、Fe 浅灰、Au 亮黄；Ne/Ge/Br 经 GTM 补齐；未选中/悬停/选中状态清楚；Textbook 与切换前截图一致；3D 场景不变；不出现中文缺字方框。

### P4 / D53 多形态切换

- **目标**：C 可在锭/粉/单元/等离子间切换；H 可单元/等离子；Ne/Br 液滴；Ge 色块；按元素记住。
- **涉及**：`app_state.h`、`command*`、`periodic_table.*`、`periodic_full_view.*`（详情 chips 共用）、`fluidicon`。
- **做法**：`selectedForm[Z]` 默认 `Auto`；`f`/`F` 在 `forms` 列表循环；详情 `FORMS` chips 点击；`:form next|prev|auto|<key>`；`fluidicon=cell|droplet` 切换 cell/plasma 的替代 icon；切换源时失效 form 回退默认但不丢记忆。
- **验收**：`:form` 错误文案正确；C 四种形态切换后格子图标与详情同步；切走再切回 C 保持上次形态；`:set fluidicon=droplet` 后单元变液滴、切回恢复；Textbook 下 `f` 无副作用；命令输入时不触发 `f`/`i`。

### P5 / D54 全屏视图与收口（0.7.1）

- **目标**：`:table full` 全屏 18 列周期表 + 260px 侧栏；响应式三档不溢出；文档、回归、发版准备。
- **涉及**：`periodic_full_view.*`、`shell.*`、`command*`、`tests/*`、`devlog`。
- **做法**：全屏格 60×56、间距 4；右侧详情复用面板详情；`h j k l`/方向键移动；`Enter` 回 Normal；`Esc` 逐层退出；面板 / 全屏共用绘制与状态；窄屏 800×600 面板宽 clamp、640×480 只留一个浮层；补 `principles/day50-54-*` 与 `releasenotes`。
- **验收**：1440×900 / 1280×720 / 800×600 / 640×480 全过；全屏选中 Au 侧栏字段完整；`Enter`/`Esc` 不穿事件；`ctest` 全绿；`--dump*` 回归逐字一致；`main.cpp` ≤ 220、glad 3 行。

---

## 6. 验证清单

### 6.1 单测（无窗口、无 GL）

| 用例 | 期望 |
|---|---|
| `GtMaterialTable::loadFromFile` 正常文件 | 118 条、Z 连续、无重复 |
| H/C/Si/Fe | 颜色、forms 数量与数据验收样例一致 |
| C 的 forms | `ingot, dust, cell, plasma`（顺序保持） |
| Ne/Br/Ge 合并源 | `#fab4b4 gas` / `#912200 liquid` / `#4a4a4a none`，source=gtm |
| GT5 子源 Ne | `present=false`，不崩；`gt5Missing` 为真 |
| 非法颜色 `#12` / 非法 form | 报错并跳过或回退，不崩 |
| `liftForDarkUi("#141414")` | 等于 `#6b6b6b`（或与 JSON 对拍一致） |
| `borderAlphaFor` | 低亮度→0.78、中→0.62、亮→0.45 |
| `:palette gre` 补全 | 候选 `gregtech`；`:palette gt` 按别名解析为 `gregtech` |
| `:form gas` 选中 Fe | `ok=false`，含 `available: ingot, dust, plasma` |
| `:set fluidicon=droplet` | 动作 `SetOption`，值 droplet |
| `:table full` | 动作 `OpenFullView`（或等价枚举），参数 `full` |

### 6.2 手工 / 截图验收

- [ ] 启动默认 Textbook，周期表外观与旧版一致（除面板位置/宽度按本计划）
- [ ] `:palette gregtech` → H/C/Al/Fe/Au 与 `gtnh-2.9.0-palette-preview.png` 观感一致（图标颜色用 UI 提亮值）
- [ ] `:palette gtm` / `:palette gt5` 切换，详情 `SRC` 标注正确；GT5 缺失 42 个不崩
- [ ] C 在面板 / 全屏下依次按 `f` 切 `ingot → dust → cell → plasma`，图标依次为锭、粉、单元、等离子单元
- [ ] `:set fluidicon=droplet` → C 的 `cell` 变液滴；H 的 `plasma` 变发光液滴；GTM 的 Br/Ne 始终液滴
- [ ] Ge 显示色块，不显示空白
- [ ] 详情无中文方框；tooltip 不带 `name_cn`
- [ ] 全屏 `:table full`：`h/j/k/l` 移动选中；`Enter` 回 Normal 后选中元素保持
- [ ] 1440×900、1280×720、800×600、640×480 无溢出/重叠；面板与全屏互切不重置状态
- [ ] 3D 球体仍 CPK；切换配色不影响场景渲染和拾取

### 6.3 回归

```bash
cmake --build build -j$(nproc)        # 0 告警
ctest --test-dir build --output-on-failure
# 旧 --dump 逐字回归（沿用 plan-vim-ui §11.2 基线）
wc -l src/main.cpp
grep -rnE "^[[:space:]]*#[[:space:]]*include[[:space:]]*<glad" src/ | wc -l
```

---

## 7. 风险与对策

| # | 风险 | 对策 |
|---|---|---|
| G1 | 旧视觉稿配色/统计（GTCEu）与新 GTNH 数据不一致，照图实现会错 | 文档顶部与 README 明示：旧图只参考布局；数值以 `gtnh-2.9.0-data-report.md` / JSON 为准；图例数字运行时算 |
| G2 | 小尺寸图标发虚 | 16×16 逻辑网格、整数坐标、轮廓 1px；先 26px 验收再压到 18px；不接贴图 |
| G3 | 深色元素在深底看不见（H、C、Si） | 图标用 `liftForDarkUi` 的 UI 色；边框 α 按亮度提升；详情保留原始色 |
| G4 | 多形态状态与源切换不同步 | `selectedForm` 只存偏好的 key；渲染/命令都经 `resolveForm(Z)`，失效自动回退默认；单测覆盖 |
| G5 | UI 中文名字体缺失 | Vim 计划已定英文 ASCII；详情/tooltip 用 `name_en`；若以后加中文字体再开 Q2，不在本阶段 |
| G6 | 图标绘制代码堆在 `periodic_table.cpp` | 独立 `material_icon.*`，只收一个 `ImDrawList*` + 几何参数；panel/full-view 共用 |
| G7 | `:table full` 与旧快捷键 / 全屏状态冲突 | 全屏作为 shell 视图状态而非新模式；`Esc` 优先级在 `mode::decideEsc` 扩展并加 `test_mode` 用例 |
| G8 | 资源缺失导致启动失败 | 加载失败降级 Textbook，Output 给一次警告；周期表在 GT 模式下提示未加载；不静默崩 |

---

## 8. 待确认（开工前）

| # | 问题 | 建议 |
|---|---|---|
| P-Q1 | 阶段 P 插在 E 后（D50–D54，F 顺延 5 天），还是并入 E（D43–D54）一次收口？ | **插在 E 后**，保持 E 的 0.7.0 壳先稳定 |
| P-Q2 | GT 模式顶部按钮文案用 `GregTech` 还是 `GT`？ | `GregTech`（沿用旧视觉稿；命令参数用 `gregtech`，`gt` 作为别名） |
| P-Q3 | 是否保留 `:palette gt5` / `:palette gtm` 子源切换？ | **保留**（数据已备好，只多一个枚举分支） |
| P-Q4 | 流体图标默认 `cell` 还是 `droplet`？ | 默认 `cell`（GTNH 截图观感），`droplet` 可切 |
| P-Q5 | 全屏视图是否本期做？ | **做**（P5）；若时间紧可砍 P5 只留面板，但 `:table full` 先保留占位错误提示 |
| P-Q6 | 详情不显示中文名是否可接受？ | 可接受；CLI 的 `--dump*` 中文输出不受影响 |

---

## 9. Git 提交建议（把本计划与参考纳入仓库时）

本包是文档/参考资料整理，未改项目代码。

```bash
mkdir -p docs/ui-plans
cp -r atomotheca-ui-plans/* docs/ui-plans/
git add docs/ui-plans
git commit -m "docs(ui): 整理 Vim 式 UI 与 GT 元素周期表 UI 开发计划及参考

- 收纳 plan-vim-ui.md 与 ui-mockups/ 7 张视觉稿
- 新增 GT 周期表 UI 计划：GTNH 2.9.0 (GT5U 5.09.54.265) + GTM 1.20.1 合并数据、
  多形态切换、cell/droplet 图标、:palette/:form/:table full 命令与 P1–P5 逐日安排
- 归档元素配色数据、旧布局视觉稿与 GTNH 数据报告，明确旧 GTCEu 图仅作布局参考"
```

> 下一步：确认第 8 节 6 个问题后升 v1.1；完成阶段 E 后进入 P1。

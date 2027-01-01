# Atomotheca：GregTech 材料图标周期表（可行性 + 设计）

> 预览图：`gt-material-icons.png`（118 格，每格 = GT 主色 + 材料形态图标） · 色块版 `gt.png`
> 数据：`gt_element_colors.json`（v2：每元素 `gt_color` + `gt_form` + `gt_icon`）
> 事实基线：GTCEu 1.20.1 `ElementMaterials.java`（2026-12 拉取）

## 1. 结论

可行，而且比纯色块更贴题。**建议把它做成 GT 配色模式的正式形态**：切到 `GregTech` 后，格子不再是整格填色，而是"深色格 + 材料图标 + 元素符号"，图标用元素主色，格子边框用主色低透明度。

两件要先接受的事：

1. **GT 里不是每个元素都有物品/流体形态**。按 GTCEu 1.20.1 推导，118 个里只有 **69 个**有可画的材料形态，另外 **49 个**只注册了材料颜色与 `iconSet`（RADIOACTIVE / METALLIC / SHINY），没有 `ingot()/dust()/gas()`，游戏内没有单质物品。它们只能显示"色块"（或按你说的默认白，但不建议——会把 49 个格全变成一样）。
2. **图标自己画，不用游戏贴图**。GTCEu 是 LGPL-3.0，贴图属于其项目资产，拷进 MIT 仓库需要额外声明与分发义务；而且游戏贴图是 16×16 像素，高分屏放大发糊。预览图里的锭/粉/气团/水滴是用矢量图元拼的，正好对应到 ImDrawList 绘制函数。

## 2. GTCEu 1.20.1 的形态分布

| 图标 | `gt_form` | 数量 | 元素 |
|---|---|---|---|
| 锭 ingot | `ingot` | 39 | Be Al Si Ti V Cr Mn Fe Co Ni Cu Zn Ga Y Nb Mo Ru Rh Pd Ag In Sn Sb Nd Sm Eu Ta W Os Ir Pt Au Pb Bi Th U Pu Am Ds |
| 粉 dust | `dust` | 17 | Li B C Na Mg P S K Ca As Cd I Cs Ba La Ce Lu |
| 气体 gas | `gas` | 11 | H He N O F Ne Cl Ar Kr Xe Rn |
| 液体 liquid | `liquid` | 2 | Br Hg |
| 色块 swatch（无物品形态） | `none` | 49 | Sc Ge Se Rb Sr Zr Tc Te Pr Pm Gd Tb Dy Ho Er Tm Yb Hf Re Tl Po At Fr Ra Ac Pa Np Cm Bk Cf Es Fm Md No Lr Rf Db Sg Bh Hs Mt Rg Cn Nh Fl Mc Lv Ts Og |

规则（按 GTCEu Material 属性推导）：`ingot()` → 锭；`dust()` → 粉；`gas()` → 气体；`liquid()` / `fluid()` → 液体；都没有 → 色块。
一个元素同时有多种形态时按 **ingot > dust > gas > liquid** 取第一个（例：As 同时有 dust 和 gas → 粉；C 有 dust 和 liquid → 粉）。

### 与直觉不同的四个点

| 现象 | 实际情况 |
|---|---|
| 金属就画锭？ | **不是**。Li、Na、K、Mg、Ca、Ba、Cs 以及 La、Ce、Lu、Cd 在 GTCEu 里只有 `.dust()`，**没有锭**（碱金属太活泼，游戏里只给粉）。按游戏真实形态应画粉。 |
| 硅（Si） | `.ingot().fluid()` → **锭**，与你预期一致。 |
| 49 个"无形态" | 包含常见元素 Sc、Ge、Se、Rb、Sr、Zr、Hf、Re、Tl、Bi 以外的一大批，以及绝大多数超铀/超重元素（Np 起、Rf–Og 全部）。它们只有颜色，没有物品。 |
| "后面元素可能没颜色" | 按 GTCEu 1.20.1，**缺主色的只有 He、F、Cl 三个**（均默认 `#FFFFFF`）；Rf–Og 都有颜色，只是没有形态。如果你用的是 GT5U/GTNH，缺色的元素会多很多。 |

### 颜色修正（v2，上一版 4 处）

上一轮解析时把 `.liquid(new FluidBuilder().color(0x...))` 里嵌套的颜色误当成主色，已重写解析器（先剥掉 `liquid()/gas()/plasma()/fluid()/ore()` 的括号参数再找 `.color()`）：

| 元素 | 上一版 | v2（正确） | 原因 |
|---|---|---|---|
| O | `#6688DD` | **`#4CC3FF`** | 上一版取到的是液态氧的 `.color`，主色在 `.plasma()` 之后 |
| He | `#FCFF90` | **`#FFFFFF`** | 上一版取到液态氦色；GTCEu 未给 He 主色 |
| F | `#00FF00` | **`#FFFFFF`** | 上一版借了 GT5U 染料色；GTCEu 未给主色，默认白 |
| Cl | `#00FFFF` | **`#FFFFFF`** | 同上 |

`gt_element_colors.json` 已更新为 v2；`gt.png` 也按修正色重画。

## 3. 图标设计（矢量，ImDrawList 可直接画）

预览图里的图标就是设计稿，五种形状：

| 形态 | 画法 | 颜色规则 |
|---|---|---|
| 锭 | 三个凸四边形：顶面 / 正面 / 右侧面；顶面加一条高光折线 | 顶面 `lighten(base, 0.32)`；正面本色；侧面 `darken(base, 0.30)`；高光 `white @ 0.5` |
| 粉 | 一条闭合曲线的粉堆轮廓（可用 10–14 个顶点折线近似）+ 左上半亮面 + 3 颗小颗粒 | 粉堆本色，亮面 `lighten(base, 0.28)` |
| 气体 | 3 个叠加的半透明圆（左下 7、中 9、右下 6，单位像素按图标尺寸缩放）+ 一个高光圆 + 两个小气泡 | 本色 `alpha 0.92`，高光 `lighten(base, .45) @ .38` |
| 液体 | 水滴：圆 + 尖顶（可用"圆 + 上方三角形"两个凸图元拼，避开 ImDrawList 凸多边形限制）+ 高光弧 | 本色填充；高光 `white @ 0.5` |
| 色块（无形态） | 圆角方块 + 左上角高光块 | 本色；加 `lighten(base,.35)` 描边 |

实现建议：

```cpp
// ui/material_icon.h
enum class GtForm { Ingot, Dust, Gas, Liquid, None };
void drawMaterialIcon(ImDrawList* dl, ImVec2 center, float size,
                      GtForm form, ImU32 color);
```

- 只用 `AddConvexPolyFilled`、`AddCircleFilled`、`AddRectFilled`、`AddLine`（都是现成 ImDrawList 接口）；水滴用"圆 + 三角"叠，避免非凸多边形填充出错。
- 深浅变换写成 `ui/color_util.h` 的纯函数 `mixColor(a, b, t)` / `lighten` / `darken`，可在单测里算数值。
- **不要每帧分配**：图标靠栈上数组（`ImVec2 pts[8]`）构造，不 new vector；118 格 × 每格 5–10 个图元，只有周期表面板打开时才执行，开销可忽略。
- 尺寸由 `cellW` 派生（如 `iconSize = min(cellW, cellH) * 0.46`），不要写死像素，这样 720p 和 4K 都清楚。

**格子样式**：GT 模式不再整格填色（暗色元素如 H 0x0000B5 整格填会看不清）。改为：
- 格子背景统一 `#141A22`；
- 1px 边框用元素色（透明度 ~0.4）；
- 图标用元素色；
- Z 左上角小字 `#8FA0B3`；符号底部 `#E9EFF7`。

## 4. 数据接入设计

`assets/data/elements.json`（每个元素新增两个字段）：

```json
{
  "Z": 14, "symbol": "Si",
  "cpk_color": [0.75, 0.65, 0.65],
  "gt_color": [0.439, 0.439, 0.471],
  "gt_form": "ingot"
}
```

- `gt_form` 取值：`ingot | dust | gas | liquid | gem | none`（`gem` 目前 0 个，留给以后；`none` = 无色块/无物品）。
- 校验：`gt_color` 三数 0..1（缺省回退 `#FFFFFF` 并记 warning）；`gt_form` 必须在白名单内，否则加载失败并指出 `elements[i].gt_form`。
- 数据全部来自 `gt_element_colors.json` 的 `gt_color_rgb01` / `gt_form` / `gt_icon`，不要把 `suggested_ui_color_hex` 写进 JSON（那是 UI 规则）。
- C++ 侧：`ElementMeta` 增加 `std::array<float,3> gtColor` 与 `GtForm gtForm`；`element_database.cpp` 解析。`GtForm` 建议放 `chemistry/`（它是元素数据的一部分），绘制函数放 `ui/`。

UI 接口：

```cpp
enum class PeriodicPalette { Textbook, GregTech };
```

- `periodic_table.cpp` 取色处按 palette 分支：Textbook 保持现状（整格分类色）；GregTech 走 `drawMaterialIcon(...)` 并在 tooltip 里显示 `GT 0x4CC3FF · gas`。
- 切换入口：周期表标题栏一个两个状态的小按钮；以后 Vim 命令接 `:palette textbook|gregtech`。
- 3D 球体/CPK 不受影响。

## 5. 验收清单

- 切到 GregTech：118 格图标统计 = 39 锭 / 17 粉 / 11 气 / 2 液 / 49 色块。
- 抽检：H 深蓝气团；He、F、Cl 白色气团；O 浅蓝气团（`#4CC3FF`）；C 深灰粉；Si 灰锭；Fe 灰白锭；Br 棕红水滴；Hg 银灰水滴；Sc 灰绿色块；Au 亮黄锭。
- Textbook 模式截图与之前一致（无回归）。
- 单测：`gt_form` 数量断言；`gt_color` 越界/缺字段报错；`mixColor` 数值。
- 截图基准：`gt-material-icons.png`。

## 6. 如果坚持用游戏内贴图

- 不要让仓库携带贴图。可以在 `assets/gt_icons/` 约定一个本地目录（`.gitignore`），代码按 `gt_form` 查找 PNG，缺失则回退到矢量图标；用户自己从 GT 整合包复制。
- 或者只做"色块 + 形状轮廓"不填色——不如现在方案。

## 7. Git 提交建议

```bash
git add assets/data/elements.json src/chemistry/element_database.* src/chemistry/gt_form.h \
        src/ui/material_icon.* src/ui/color_util.h src/ui/periodic_table.*
git commit -m "feat(periodic): GregTech 模式显示材料形态图标

- elements.json 每元素新增 gt_color / gt_form（数据取自 GTCEu 1.20.1）
- 修正 4 个颜色：O 0x4CC3FF，He/F/Cl 未定义主色默认 #FFFFFF
- 周期表 GregTech 模式改为深色格 + 程序化矢量图标（锭/粉/气体/液体/色块）
- 图标用 ImDrawList 图元绘制，不引入 GT 贴图（LGPL 资产）
- 形态优先级 ingot > dust > gas > liquid > none；49 个无形态元素显示色块"
```

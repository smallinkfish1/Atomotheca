# GTNH 2.9.0 / GT5U 5.09.54.265 元素形态数据报告

> 数据文件：`gtnh-2.9.0-gt5-elements.json`、`gtm-elements.json`、`gt-merged-elements.json`；另有同名 `.csv` 方便表格查看。
> 生成脚本：`gen_gt_elements.py`。本报告是数据模拟，尚未写入 C++/资源库代码。

## 1. 来源与可复现性

| 系列 | 来源 | 版本 | 文件 | SHA-256 |
|---|---|---|---|---|
| GT5 | GTNH / GT5-Unofficial | tag `5.09.54.265`（GTNH 2.9.0） | `MaterialsInit.java` | `2db9eec4…caba41f43` |
| GTM | GTCEu / GregTech-Modern | `1.20.1` 分支 | `ElementMaterials.java` | `0cd8ceb1…7c4a61a3` |

- GT5 颜色取 `MaterialBuilder.setARGB` 的低 24 位；缺失时按 GT5U 默认 `0xffffff`（只有 Cl 触发）。
- GT5 形态取 `MaterialsInit.loadElements()` 中显式调用：`addDustItems / addMetalItems / addCell / addPlasma / addGemItems`。
- 物品名按 GT5U `en_US.lang` 的前缀格式生成：`%s Dust`、`%s Ingot`、`%s Cell`、`%s Plasma Cell`。
- GTM 颜色沿用此前从 `ElementMaterials.java` 解析的主色；本次补齐了顶层形态列表与 `secondaryColor`。

## 2. GT5（GTNH 2.9.0）统计

- **有材料：76 个元素；缺失：42 个元素**。
- 形态数量：{"cell": 12, "plasma": 70, "ingot": 60, "dust": 67}。
- 形态组合：

| 组合 | 元素数 |
|---|---|
| ingot + dust + plasma | 52 |
| cell + plasma | 9 |
| dust + plasma | 6 |
| ingot + dust | 6 |
| ingot + dust + cell + plasma | 2 |
| dust + cell + plasma | 1 |

- 关键例子：C 为 `ingot + dust + cell + plasma`（对应你截图里碳的锭、粉、流体单元、等离子单元）；H 为 `cell + plasma`；Si 为 `ingot + dust + plasma`；Hg 为 `cell + plasma`。
- `cell` 在 GT5 里按元素状态分：H/He/N/O/F/Cl/Ar/Rn 标为 `gas`，Hg 标为 `liquid`，C/Na/As 为 `unspecified`（源码只注册了单元，没有显式室温流体状态）。
- 12 个带 cell 的元素：H, He, C, N, O, F, Na, Cl, Ar, As, Hg, Rn。
- `icon_set` 保留原值（如 H 的 `SET_METALLIC`、Au 的 `SET_SHINY`、C 的 `SET_DULL`），后续画图标时可用于明暗/高光倾向。

### 缺失的 42 个元素（GT5U 未注册元素材料）

Ne, Ge, Se, Br, Kr, Zr, Tc, Ru, Rh, I, Xe, Hf, Re, Tl, Po, At, Ra, Ac, Pa, Np, Cm, Bk, Cf, Es, Fm, Md, No, Lr, Rf, Db, Sg, Bh, Hs, Mt, Ds, Rg, Cn, Nh, Mc, Lv, Ts, Og

这些元素在 GT 合并模式下全部取 GTM 颜色与形态（其中 34 个 GTM 也只有颜色无物品形态，显示色块）。

## 3. GTM（GTCEu 1.20.1）统计

- 118 个元素材料全部存在；主色从原数据沿用。
- 原始形态统计：{"gas": 12, "plasma": 8, "liquid": 39, "dust": 17, "ingot": 39, "fluid": 11, "none": 49}。
- 注意：GTM 的一个材料可同时有多种形态（如 O = gas + liquid + plasma、Fe = ingot + liquid + plasma + ore），不是此前的“单形态”视图。
- `primary_form` 是旧字段的优先级结果（ingot > dust > gas > liquid），仅作兼容；完整形态看 `forms` / `raw_forms`。

## 4. 代表元素对照

| 元素 | GT5 色 | GT5 形态 | GTM 色 | GTM 形态 | 合并后（来源） |
|---|---|---|---|---|---|
| H | #0000ff | cell+plasma | #0000b5 | gas | #0000ff (gt5) |
| He | #ffff00 | cell+plasma | #ffffff | gas+plasma+liquid | #ffff00 (gt5) |
| C | #141414 | ingot+dust+cell+plasma | #333030 | dust+liquid | #141414 (gt5) |
| N | #0096c8 | cell+plasma | #00bfc1 | gas+plasma | #0096c8 (gt5) |
| O | #0064c8 | cell+plasma | #4cc3ff | gas+liquid+plasma | #0064c8 (gt5) |
| F | #ffffff | cell+plasma | #ffffff | gas | #ffffff (gt5) |
| Na | #000096 | dust+cell+plasma | #7c80ff | dust | #000096 (gt5) |
| Al | #80c8f0 | ingot+dust+plasma | #7db9d8 | ingot+liquid | #80c8f0 (gt5) |
| Si | #3c3c50 | ingot+dust+plasma | #707078 | ingot+fluid | #3c3c50 (gt5) |
| S | #c8c800 | dust+plasma | #fdff31 | dust | #c8c800 (gt5) |
| Cl | #ffffff | cell+plasma | #ffffff | gas | #ffffff (gt5) |
| Ar | #00ff00 | cell+plasma | #00ff00 | gas+plasma | #00ff00 (gt5) |
| Fe | #c8c8c8 | ingot+dust+plasma | #eeeeee | ingot+liquid+plasma | #c8c8c8 (gt5) |
| Cu | #ff6400 | ingot+dust+plasma | #e77c56 | ingot+liquid | #ff6400 (gt5) |
| Au | #ffff1e | ingot+dust+plasma | #fdf55f | ingot+liquid | #ffff1e (gt5) |
| Hg | #ffdcdc | cell+plasma | #e6dcdc | fluid | #ffdcdc (gt5) |
| Ne | — | — | #fab4b4 | gas | #fab4b4 (gtm) |
| Ge | — | — | #4a4a4a | none | #4a4a4a (gtm) |
| Br | — | — | #912200 | liquid | #912200 (gtm) |
| Zr | — | — | #b99b7e | none | #b99b7e (gtm) |
| U | #32f032 | ingot+dust+plasma | #1d891d | ingot+liquid | #32f032 (gt5) |
| Pu | #f03232 | ingot+dust | #ba2727 | ingot+liquid | #f03232 (gt5) |

## 5. 合并规则（GT 模式默认）

- GT5 存在（76 个）→ 颜色/形态均取 GT5；
- GT5 缺失（42 个）→ 取 GTM，`color_source = gtm`；
- 图标映射：`ingot`→锭、`dust`→粉、`cell`→流体单元（可切 AE2 液滴）、`plasma`→等离子单元/发光液滴、GTM 的 `gas/liquid/fluid`→液滴、`none`→色块。
- UI 建议色：`ui_color_hex` 由原色 HSL 提亮到 L ≥ 0.42（原色保留在 `color_hex`）。

## 6. 待确认 / 已知边界

1. **熔融金属单元**：GT5U 还会按 `OrePrefixes.cellMolten` 给部分金属生成熔融单元，但本次只统计 `MaterialBuilder` 显式标志（如 Al 的显式形态只有 ingot/dust/plasma）。要不要把熔融金属作为所有金属的额外“流体”形态，需要你在 NEI 核对后再加。
2. **色块与白色**：GT5 缺失且 GTM 也无形态的 34 个元素在合并模式下会显示色块（GTM 色）；只有 GT5 里真正未设色的 Cl 是默认白，GTM 的 He/F/Cl 也是默认白。是否接受？
3. **GT5 与 GTM 是否要在 GT 模式下保留两个可切换子配色**，还是只保留上面的合并结果？若保留，数据已同时备好，UI 只需加一个开关。
4. 图标样式（16×16 像素网格的矢量重绘）尚未开始；等你确认后随“阶段第 N 天”进入代码与示意图更新。

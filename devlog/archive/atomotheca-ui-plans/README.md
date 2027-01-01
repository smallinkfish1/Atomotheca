# Atomotheca UI 开发计划与参考资料总包

> 整理日期：2026-12-25；**2026-12-31 新增 Blender 式 UI 对照方案（草案，待确认）；2027-01-01 按用户评审修订（方案 A 已确认；新增状态所有权/布局范围/W0 原型/工期重估/迁移优先）**
> 内容：Vim 式 UI 开发计划（D43–D45 已执行）+ GT 系元素周期表 UI 开发计划 + **Blender 式 UI 对照方案（新）** + 视觉稿/数据参考
> 状态：**计划与参考**。2026-12-31 用户提出把后续 UI 改成 Blender 式，已出 `blender-ui/plan-blender-ui.md` 对照方案待确认；确认前 `dailyplan.md` / `milestone.md` 等仍按原计划不动，`vim-ui` 仍是 D43–D45 的已执行历史。

## 1. 阅读顺序

0. **`blender-ui/plan-blender-ui.md`** — 2026-12-31 草案、**2027-01-01 修订**（待确认剩余 Q2–Q8）：Blender 式 UI 对照方案；**方案 A（自研 AreaLayout）已确认**；修订新增 §3.5 布局范围边界、§4.5 状态所有权与生命周期、§4.6 单视口策略与多视口预留、§8.0 W0 原型验证、§8.3 功能迁移优先、§10.2 方案自身风险。
1. **`vim-ui/plan-vim-ui.md`** — Vim 式 Shell 计划（阶段 E D43–D45 已按其执行，D46 起待新方案确认后重排）。
2. **`gt-periodic-table/plan-gt-periodic-table-ui.md`** — 再看这个：GT 周期表专项（阶段 P：D50–D54，0.7.1），是在 Vim Shell 之上的扩展。
3. **`gt-periodic-table/references/data/gtnh-2.9.0-data-report.md`** — 最新元素配色/形态数据结论（GTNH 2.9.0 + GTM）。
4. 需要视觉参考时再看 `mockups/` 图和 `references/element-palettes.md`、`gt-material-icons.md`。

## 2. 目录结构

```text
atomotheca-ui-plans/
├── README.md                              本索引
├── blender-ui/
│   └── plan-blender-ui.md                 2026-12-31 草案 / 2027-01-01 修订（待确认 Q2–Q8）
├── vim-ui/
│   ├── plan-vim-ui.md                     Vim 式 UI 开发计划（原文未改）
│   └── mockups/                           7 张 Vim 视觉稿 + 总览
└── gt-periodic-table/
    ├── plan-gt-periodic-table-ui.md       GT 周期表 UI 开发计划（新）
    └── references/
        ├── element-palettes.md            旧色板说明（GTCEu 1.20.1）
        ├── gt-material-icons.md           旧图标方案与统计
        ├── gt_element_colors.json         旧 GTCEu 118 元素色值
        ├── textbook.png / gt.png / gt-material-icons.png
        ├── mockups/                       6 张布局视觉稿 + 交互原型 html + 说明
        └── data/                          本批最新数据与报告
            ├── gtnh-2.9.0-data-report.md
            ├── gtnh-2.9.0-palette-preview.png
            ├── gtnh-2.9.0-gt5-elements.json / .csv
            ├── gtm-elements.json / .csv
            ├── gt-merged-elements.json / .csv
            └── gen_gt_elements.py
```

## 3. 当前已定的关键结论

| 项 | 结论 | 依据 |
|---|---|---|
| 壳 | 无顶栏/侧栏，只有底部状态栏 + 命令行；面板默认关闭，Esc 呼出；输入用 `:` | Vim 计划 |
| 周期表配色 | Textbook（现有 10 类分类色）默认；GregTech 模式为深色格 + 元素色边框 + 材料图标 | 新 GT 计划 |
| GT 数据 | GTNH 2.9.0（GT5U `5.09.54.265`）76 个元素优先，缺失 42 个由 GTM（GTCEu 1.20.1）补齐；保留 `gt5` / `gtm` 子源切换 | `data/gtnh-2.9.0-data-report.md` |
| 多形态 | 元素可有 `ingot / dust / cell / plasma / gem`，按元素记忆；`f`/`F` 或 `:form` 切换 | 新 GT 计划 §3 |
| 流体图标 | GTNH 风格流体单元（cell）与 AE2 风格液滴（droplet）两版；`cell` 默认，`:set fluidicon=droplet` 切换 | 新 GT 计划 §2–3 |
| 图标资源 | 16×16 逻辑像素、`ImDrawList` 矢量自绘；不搬 GTNH/GTCEu 贴图（LGPL），项目 MIT 不引入外部素材 | 新 GT 计划 §2.1 |
| UI 语言 | 英文 ASCII；详情只显示 `name_en`，不显示中文名（无中文字体包） | Vim 计划 §1.3 + 新 GT 计划 §0.3 |
| 3D 球体 | 继续 CPK，不随周期表配色切换 | 两份计划一致 |

## 4. 文档覆盖与注意

- `blender-ui/plan-blender-ui.md`（2026-12-31，2027-01-01 修订，**待确认剩余问题**）：拟以 Blender 式工作台取代 Vim 式 Shell 作为阶段 E 目标。方案 A（自研 AreaLayout）已由用户确认；先行步骤是 W0 原型验证（§8.0）。确认前现行计划仍为 `vim-ui/plan-vim-ui.md`（D43–D45 已执行），确认后再更新覆盖关系与 `dailyplan.md` / `milestone.md` / `generalplan.md`。
- `gt-periodic-table/plan-gt-periodic-table-ui.md` **覆盖** `vim-ui/plan-vim-ui.md` 中 Periodic Table 的宽度（548 → `min(720, W−24)`），并**新增** `:palette`、`:form`、`:set fluidicon`、`:table [panel|full]`；其余 Shell / 命令 / 键位规则仍以 Vim 计划为准。
- `gt-periodic-table/references/mockups/` 里的旧视觉稿（`01`–`06`、`periodic-mockup.html`）来自 **GTCEu 1.20.1** 阶段：配色、形态统计（39 锭 / 17 粉 / 11 气 / 2 液 / 49 色块）和部分中文元素名都**不是**最终值；它们只用于参考布局、交互位置和格子风格。
- **最终数据以 `references/data/` 为准**：GT5（GTNH 2.9.0）76 个有材料、42 个缺失；合并后 118 个全覆盖。新配色总览见 `references/data/gtnh-2.9.0-palette-preview.png`（仅颜色，图标尚未画）。
- `gt-periodic-table/references/data/` 里的 `ui_color_hex` 是参考值；按新计划，C++ 运行时用 `color_util::liftForDarkUi` 从 `color_hex` 计算并缓存，单测与 JSON 对拍。

## 5. 计划里的待确认问题（开工前回答）

- Blender 方案 §11 的 Q1–Q8（Q1 布局实现 A **已确认**；待定：Q2 Splash、Q3 命令行、Q4 字体、Q5 快捷键、Q6 工作区、Q7 排期与版本、Q8 重复打开同类编辑器与 join 范围）。
- Vim 计划 §13 的 7 个问题（尤其 Q1 中文、Q3 Esc 语义、Q7 排期）。
- GT 计划 §8 的 6 个问题（P-Q1 排期是否插在 E 后；P-Q2 按钮文案；P-Q3 是否保留 GT5/GTM 子源；P-Q4 流体默认画法；P-Q5 是否本期做全屏；P-Q6 英文详情）。

## 6. 本次整理相对原始资料做了什么（改动内容）

- 新建 `atomotheca-ui-plans/` 总包目录与索引 `README.md`；
- 原样收纳 `plan-vim-ui.md` 与 `ui-mockups/` 7 张视觉稿；
- 新增 `plan-gt-periodic-table-ui.md`：把 GTNH 2.9.0 / GTM 数据、Textbook/GregTech 双模式、多形态切换、cell/droplet 两套流体图标、`:palette`/`:form`/`:table full` 命令、文件划分与 P1–P5 逐日安排写成可执行计划；
- 把旧配色/图标说明、旧布局视觉稿、交互原型与 GTNH 2.9.0 数据报告/JSON/预览统一归档到 `gt-periodic-table/references/`；
- 在 README 与计划中明确旧视觉稿的过时数值与覆盖关系，避免按旧 GTCEu 统计实现。

## 7. Git 提交建议（把本包纳入项目仓库时）

```bash
mkdir -p docs/ui-plans
cp -r atomotheca-ui-plans/* docs/ui-plans/
git add docs/ui-plans
git commit -m "docs(ui): 整理 Vim 式 UI 与 GT 元素周期表 UI 计划及参考

- 收纳 Vim 式 Shell 计划（阶段 E）与 7 张视觉稿
- 新增 GT 周期表计划（阶段 P：数据层、矢量图标、多形态、全屏视图）
- 归档 GTNH 2.9.0 (GT5U 5.09.54.265) + GTM 1.20.1 数据、报告与旧布局稿
- 标注旧 GTCEu 视觉稿仅作布局参考，数据以 references/data 为准"
```

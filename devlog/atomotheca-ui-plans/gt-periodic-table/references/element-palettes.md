# Atomotheca 元素配色：课本分类色 vs GregTech 每元素色（v2）

> 2026-12-20 修订：颜色解析修正（O → #4CC3FF；He/F/Cl → 默认 #FFFFFF），并补充 `gt_form`。
> 预览：`textbook.png`（10 类分类色） / `gt.png`（GT 每元素色块）
> 界面示意图（12-20 新增）：`mockups/00-overview.png` 总览 + 6 张 1440×900 视觉稿；交互原型 `mockups/periodic-mockup.html`（点格子 / 悬停 / 按 P 切配色）；说明见 `mockups/示意图说明.md`
> 完整数据：`gt_element_colors.json`（118 元素，含 RGB 0..1、gt_form、来源、提亮建议值、CPK 值）
> 图标方案与形态统计见 `gt-material-icons.md` / `gt-material-icons.png`

## 1. 两套配色怎么取舍

| | 课本分类色 | GregTech 每元素色 |
|---|---|---|
| 数据 | 0 新增（categoryOf 推导 + 10 条 UI 色） | 118 条颜色 + 118 条形态，必须进 JSON |
| 一眼看规律 | 强，按族/区成块 | 弱，颜色无周期规律 |
| 单个元素 | 同类同色 | 每元素独立色（近色存在） |
| 与 CPK 关系 | 明显区分 | 与 CPK 不同但易混（GT 的 O 是浅蓝、Fe 是浅灰） |
| 深色背景 | 全部调过 | H / Mc / C 偏暗，需 UI 提亮或图标模式 |

建议：**默认 Textbook，GregTech 作为可切换的第二配色（用材料图标模式）**；3D 球体继续 CPK，不随切换变化。

## 2. 数据来源

- GTCEu 1.20.1 `ElementMaterials.java`：取 `Material.Builder` 顶层 `.color(0xRRGGBB)`；已排除 `.liquid(new FluidBuilder().color(...))` 等嵌套色。
- U 取 `Uranium238`（`#1D891D`），Pu 取 `Plutonium239`（`#BA2727`）。
- 未定义主色：He、F、Cl → 默认 `#FFFFFF`。
- 形态由 `.ingot/.dust/.gas/.liquid/.fluid` 推导（明细见 `gt-material-icons.md`）。

## 3. 现有 10 类分类色（`ui/periodic_table.cpp::categoryRgb`）

碱金属 (0.84,0.40,0.34)、碱土金属 (0.90,0.64,0.28)、过渡金属 (0.35,0.55,0.80)、
后过渡金属 (0.30,0.68,0.62)、类金属 (0.52,0.70,0.36)、非金属 (0.30,0.70,0.45)、
卤素 (0.85,0.80,0.32)、稀有气体 (0.62,0.44,0.82)、镧系 (0.78,0.46,0.62)、锕系 (0.62,0.34,0.48)。

不建议压成"金属/非金属/过渡/稀有气体"4 类（Li 与 Na、O 与 Cl 会同色）。

## 4. 接入

- `elements.json` 加 `gt_color`（0..1 三元数组）与 `gt_form`（枚举字符串）。
- `ElementMeta` 增加 `gtColor` + `GtForm`；`periodic_table` 增加 `PeriodicPalette::{Textbook, GregTech}`。
- GT 模式按 `gt-material-icons.md` 的图标模式绘制；切换命令以后接 `:palette gt|textbook`。

## 5. 118 元素 GT 数据表

| Z | 符号 | 中文 | gt_form | GT 原色 | 建议 UI 色（提亮） |
|---|---|---|---|---|---|
| 1 | H | 氢 | `gas` | `#0000b5` | `#0000d6` |
| 2 | He | 氦 | `gas` | `#ffffff` | `#ffffff` |
| 3 | Li | 锂 | `dust` | `#d7e7ee` | `#d7e7ee` |
| 4 | Be | 铍 | `ingot` | `#73d73d` | `#73d73d` |
| 5 | B | 硼 | `dust` | `#bffdbf` | `#bffdbf` |
| 6 | C | 碳 | `dust` | `#333030` | `#6e6868` |
| 7 | N | 氮 | `gas` | `#00bfc1` | `#00d4d6` |
| 8 | O | 氧 | `gas` | `#4cc3ff` | `#4cc3ff` |
| 9 | F | 氟 | `gas` | `#ffffff` | `#ffffff` |
| 10 | Ne | 氖 | `gas` | `#fab4b4` | `#fab4b4` |
| 11 | Na | 钠 | `dust` | `#7c80ff` | `#7c80ff` |
| 12 | Mg | 镁 | `dust` | `#d6e3ff` | `#d6e3ff` |
| 13 | Al | 铝 | `ingot` | `#7db9d8` | `#7db9d8` |
| 14 | Si | 硅 | `ingot` | `#707078` | `#707078` |
| 15 | P | 磷 | `dust` | `#77332c` | `#9c433a` |
| 16 | S | 硫 | `dust` | `#fdff31` | `#fdff31` |
| 17 | Cl | 氯 | `gas` | `#ffffff` | `#ffffff` |
| 18 | Ar | 氩 | `gas` | `#00ff00` | `#00ff00` |
| 19 | K | 钾 | `dust` | `#d2e1f2` | `#d2e1f2` |
| 20 | Ca | 钙 | `dust` | `#fff5de` | `#fff5de` |
| 21 | Sc | 钪 | `none` | `#b1b2ac` | `#b1b2ac` |
| 22 | Ti | 钛 | `ingot` | `#ed8eea` | `#ed8eea` |
| 23 | V | 钒 | `ingot` | `#696d76` | `#696d76` |
| 24 | Cr | 铬 | `ingot` | `#f3e0ea` | `#f3e0ea` |
| 25 | Mn | 锰 | `ingot` | `#88a669` | `#88a669` |
| 26 | Fe | 铁 | `ingot` | `#eeeeee` | `#eeeeee` |
| 27 | Co | 钴 | `ingot` | `#5050fa` | `#5050fa` |
| 28 | Ni | 镍 | `ingot` | `#ccdff5` | `#ccdff5` |
| 29 | Cu | 铜 | `ingot` | `#e77c56` | `#e77c56` |
| 30 | Zn | 锌 | `ingot` | `#ebebfa` | `#ebebfa` |
| 31 | Ga | 镓 | `ingot` | `#7a84ca` | `#7a84ca` |
| 32 | Ge | 锗 | `none` | `#4a4a4a` | `#6b6b6b` |
| 33 | As | 砷 | `dust` | `#9c9c8d` | `#9c9c8d` |
| 34 | Se | 硒 | `none` | `#ffdf77` | `#ffdf77` |
| 35 | Br | 溴 | `liquid` | `#912200` | `#d63200` |
| 36 | Kr | 氪 | `gas` | `#80ff80` | `#80ff80` |
| 37 | Rb | 铷 | `none` | `#de0f0f` | `#de0f0f` |
| 38 | Sr | 锶 | `none` | `#7a7953` | `#7f7e57` |
| 39 | Y | 钇 | `ingot` | `#7d8072` | `#7d8072` |
| 40 | Zr | 锆 | `none` | `#b99b7e` | `#b99b7e` |
| 41 | Nb | 铌 | `ingot` | `#b494b4` | `#b494b4` |
| 42 | Mo | 钼 | `ingot` | `#c1c1ce` | `#c1c1ce` |
| 43 | Tc | 锝 | `none` | `#7430e1` | `#7430e1` |
| 44 | Ru | 钌 | `ingot` | `#a2cde0` | `#a2cde0` |
| 45 | Rh | 铑 | `ingot` | `#fd46b1` | `#fd46b1` |
| 46 | Pd | 钯 | `ingot` | `#bd92b5` | `#bd92b5` |
| 47 | Ag | 银 | `ingot` | `#dcdcff` | `#dcdcff` |
| 48 | Cd | 镉 | `dust` | `#636377` | `#636377` |
| 49 | In | 铟 | `ingot` | `#5c3588` | `#683c9a` |
| 50 | Sn | 锡 | `ingot` | `#fafeff` | `#fafeff` |
| 51 | Sb | 锑 | `ingot` | `#eaeaff` | `#eaeaff` |
| 52 | Te | 碲 | `none` | `#8fea66` | `#8fea66` |
| 53 | I | 碘 | `dust` | `#3e4467` | `#505886` |
| 54 | Xe | 氙 | `gas` | `#00ffff` | `#00ffff` |
| 55 | Cs | 铯 | `dust` | `#d1821c` | `#d1821c` |
| 56 | Ba | 钡 | `dust` | `#ede192` | `#ede192` |
| 57 | La | 镧 | `dust` | `#d17d50` | `#d17d50` |
| 58 | Ce | 铈 | `dust` | `#87917d` | `#87917d` |
| 59 | Pr | 镨 | `none` | `#718060` | `#718060` |
| 60 | Nd | 钕 | `ingot` | `#6c5863` | `#76606c` |
| 61 | Pm | 钷 | `none` | `#814947` | `#8a4e4c` |
| 62 | Sm | 钐 | `ingot` | `#c2c289` | `#c2c289` |
| 63 | Eu | 铕 | `ingot` | `#20ffff` | `#20ffff` |
| 64 | Gd | 钆 | `none` | `#828a7a` | `#828a7a` |
| 65 | Tb | 铽 | `none` | `#cedab4` | `#cedab4` |
| 66 | Dy | 镝 | `none` | `#6a664b` | `#7d7959` |
| 67 | Ho | 钬 | `none` | `#f6fc9c` | `#f6fc9c` |
| 68 | Er | 铒 | `none` | `#eccbdb` | `#eccbdb` |
| 69 | Tm | 铥 | `none` | `#467681` | `#4b7f8b` |
| 70 | Yb | 镱 | `none` | `#a7a7a7` | `#a7a7a7` |
| 71 | Lu | 镥 | `dust` | `#00ccff` | `#00ccff` |
| 72 | Hf | 铪 | `none` | `#99999a` | `#99999a` |
| 73 | Ta | 钽 | `ingot` | `#a8a7c6` | `#a8a7c6` |
| 74 | W | 钨 | `ingot` | `#3b3a32` | `#747262` |
| 75 | Re | 铼 | `none` | `#cbcfd7` | `#cbcfd7` |
| 76 | Os | 锇 | `ingot` | `#54afff` | `#54afff` |
| 77 | Ir | 铱 | `ingot` | `#99fede` | `#99fede` |
| 78 | Pt | 铂 | `ingot` | `#fff4ba` | `#fff4ba` |
| 79 | Au | 金 | `ingot` | `#fdf55f` | `#fdf55f` |
| 80 | Hg | 汞 | `liquid` | `#e6dcdc` | `#e6dcdc` |
| 81 | Tl | 铊 | `none` | `#5d6b8e` | `#5d6b8e` |
| 82 | Pb | 铅 | `ingot` | `#7e6f82` | `#7e6f82` |
| 83 | Bi | 铋 | `ingot` | `#5fdddd` | `#5fdddd` |
| 84 | Po | 钋 | `none` | `#163b27` | `#3a9c67` |
| 85 | At | 砹 | `none` | `#65204f` | `#a3347f` |
| 86 | Rn | 氡 | `gas` | `#ff39ff` | `#ff39ff` |
| 87 | Fr | 钫 | `none` | `#aaaaaa` | `#aaaaaa` |
| 88 | Ra | 镭 | `none` | `#838361` | `#838361` |
| 89 | Ac | 锕 | `none` | `#c3d1ff` | `#c3d1ff` |
| 90 | Th | 钍 | `ingot` | `#25411b` | `#56973f` |
| 91 | Pa | 镤 | `none` | `#a78b6d` | `#a78b6d` |
| 92 | U | 铀 | `ingot` | `#1d891d` | `#25b125` |
| 93 | Np | 镎 | `none` | `#284d7b` | `#3565a2` |
| 94 | Pu | 钚 | `ingot` | `#ba2727` | `#ba2727` |
| 95 | Am | 镅 | `ingot` | `#287869` | `#36a18d` |
| 96 | Cm | 锔 | `none` | `#7b544e` | `#835a53` |
| 97 | Bk | 锫 | `none` | `#645a88` | `#645a88` |
| 98 | Cf | 锎 | `none` | `#a85a12` | `#c16815` |
| 99 | Es | 锿 | `none` | `#ce9f00` | `#d6a500` |
| 100 | Fm | 镄 | `none` | `#c99fe7` | `#c99fe7` |
| 101 | Md | 钔 | `none` | `#1d4acf` | `#1d4acf` |
| 102 | No | 锘 | `none` | `#3e4758` | `#59657e` |
| 103 | Lr | 铹 | `none` | `#5d7575` | `#5f7777` |
| 104 | Rf | 𬬻 | `none` | `#6b6157` | `#766b60` |
| 105 | Db | 𬭊 | `none` | `#c7ddde` | `#c7ddde` |
| 106 | Sg | 𬭳 | `none` | `#19c5ff` | `#19c5ff` |
| 107 | Bh | 𬭛 | `none` | `#de67ff` | `#de67ff` |
| 108 | Hs | 𬭶 | `none` | `#738786` | `#738786` |
| 109 | Mt | 鿏 | `none` | `#4f3c82` | `#594493` |
| 110 | Ds | 𫟼 | `ingot` | `#578062` | `#578062` |
| 111 | Rg | 𬬭 | `none` | `#388c48` | `#3d994f` |
| 112 | Cn | 鿔 | `none` | `#565c5d` | `#676e6f` |
| 113 | Nh | 鿭 | `none` | `#323957` | `#4e5988` |
| 114 | Fl | 𫓧 | `none` | `#2a384e` | `#4b648b` |
| 115 | Mc | 镆 | `none` | `#2a1b40` | `#634097` |
| 116 | Lv | 𫟷 | `none` | `#939393` | `#939393` |
| 117 | Ts | 鿬 | `none` | `#785cc4` | `#785cc4` |
| 118 | Og | 鿫 | `none` | `#443936` | `#77645f` |
## 6. Git 提交建议

```bash
git add assets/data/elements.json src/chemistry/element_database.* src/ui/periodic_table.*
git commit -m "feat(periodic): 周期表支持 GregTech 配色与材料形态

- elements.json 新增 gt_color / gt_form（GTCEu 1.20.1）
- 周期表增加 Textbook / GregTech 切换；GregTech 用图标模式
- 颜色修正：O 0x4CC3FF；He/F/Cl 默认白；U/Pu 取同位素主色"
```

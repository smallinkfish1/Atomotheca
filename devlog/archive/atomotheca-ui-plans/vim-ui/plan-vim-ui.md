# Atomotheca Vim 式 UI 开发计划

> 版本：v1.0（草案，待确认）
> 日期：2026-12-19
> 基线：`main` 停在 **D33 收口（0.4.0，待打 tag）**；阶段 C（D34–D38，周期表补全）、D（D39–D42，能级图/轨道接入）未开始
> 适用范围：**取代 `devlog/dailyplan.md` 中「阶段 E：UI 重做（D43–D49）」的逐日安排**；阶段 C、D 不变；D50+ 按本文档第 10 节重排
> 配套：`devlog/milestone.md`、`devlog/generalplan.md`、`devlog/backlog.md`
> 视觉稿：`ui-mockups/`（7 张，见第 0.2 节）

---

## 0. 一页速览

### 0.1 阶段与版本

| 阶段 | 天 | 主题 | 收口版本 | 说明 |
|---|---|---|---|---|
| C | D34–D38 | 周期表补全与元素详情 / 离子 | 0.5.0 | 不变（原计划） |
| D | D39–D42 | 能级图与轨道面板接入新引擎 | 0.6.0 | 不变（原计划） |
| **E** | **D43–D49** | **Vim 式 Shell：启动页、模式、命令、面板呼出** | **0.7.0** | 本文档核心，替换原 App Shell 方案 |
| **F** | **D50–D56** | **Vim 式分子编辑器（图 3 的 Edit 模式）** | **0.8.0** | 原 backlog「分子编辑器」提前 |
| **G** | **D57–D62** | **晶体 / 晶胞与离子化合物创建** | **0.9.0** | 原 backlog「晶体与晶胞迭代」提前 |
| H | D63+ | Web / WebAssembly、1.0.0 | web-v1.1.0 | 原 backlog 顺序后移 |

> 为什么把 F、G 提到 Web 前面：启动页菜单里的「Molecules / New molecule」「Ionic crystals」是用户可见入口，E 阶段做完壳之后，这些入口如果长期指向空功能，UI 就是半成品。Web 化等 UI 稳定后再做，成本更低。

### 0.2 视觉稿索引（`ui-mockups/`）

| 文件 | 画面 | 对应阶段 |
|---|---|---|
| `00-overview.png` | 7 张总览拼图 | — |
| `01-startup.png` | 启动页：`~` 列、ATOMOTHECA 标题、5 项菜单、底部状态栏与命令行 | E（D44） |
| `02-normal.png` | Normal：只有 3D 视口 + 底部两行，无面板 | E（D43） |
| `03-command.png` | Command：`:orb` 输入中 + 补全弹窗 | E（D45–D46） |
| `04-panel-switcher.png` | Normal 下按 `Esc` 呼出的 Panels & Views 选择器 | E（D47） |
| `05-panels.png` | 手动呼出后的 Control Panel / Periodic Table / Energy Levels（保留图 4 的面板） | E（D47） |
| `06-edit.png` | Edit 模式：EDITOR 面板、`add atoms: C N O H S`、`Now selecting: C1`、C1/C2 标签与红圈 | F（D50–D56） |
| `07-output.png` | `:dump Fe` 的 Output 浮层（复用 `--dump` 数据层） | E（D46） |

> 视觉稿是**静态设计稿**，用于对齐布局、文案与交互位置，不是程序截图。图中所有 UI 文案为英文 ASCII，原因见 1.3。

---

## 1. 现状、边界与三处取舍

### 1.1 现状

- 当前 UI：多个按 1100×700 摆放的浮动 ImGui 面板（Control Panel、Periodic Table、Energy Levels、Orbital Shape、Electron Cloud），默认 Control Panel 常驻，其余靠 `P / L / O / C / A / V / I` 开关。
- 原阶段 E 方案：**App Shell**——顶栏 + 可折叠侧栏 + 中央视口 + 底部状态栏 + 浮层。
- 你现在的新设想（四张图）：
  1. 像 Vim 欢迎屏一样的**启动页**（图 1）；
  2. 大标题 + 菜单 + 底部「按 : 输入指令」的**首页**（图 2）；
  3. 左侧 `control panel`、`add atoms: C N O H S`、`Now selecting: C1`、原子标签与选中圈的**编辑界面**（图 3）；
  4. 现有面板**保留**，但默认隐藏，靠**指令或 Esc 手动呼出**（图 4）。

### 1.2 与原阶段 E 的三处冲突及取舍

| 项 | 原阶段 E | 本计划（Vim 式） | 理由 |
|---|---|---|---|
| 顶栏 / 常驻侧栏 | 40 px 顶栏 + 340–380 px 左侧检查器 | **取消**；只剩底部两行（状态栏 + 命令行） | Vim 没有顶栏；3D 视口应占满整个窗口；面板改为浮层 |
| 面板默认状态 | Control Panel 常驻 | **全部默认关闭**；`Esc` 呼出选择器、`:panel <name>`、或旧快捷键直达 | 你的明确要求；启动页与 Normal 画面保持干净 |
| 菜单语言 | UI 英文 ASCII | **仍为英文 ASCII**（图 2 的中文视为草图说明） | 原阶段 E 约束：不引入中文字体包；见 1.3 与 Q1 |

**保留的原阶段 E 约束**（不改）：Dear ImGui `v1.90.9` 非 docking 分支；不引入 docking / 新第三方库 / 中文字体包；UI 文案英文 ASCII；所有位置由 `io.DisplaySize` 推导；功能保全清单每项可达；`main.cpp` ≤ 220 行；`grep glad` 恰好 3 行；`ctest` 全绿。

### 1.3 关于中文菜单

你的图 2 菜单写的是中文，但项目现在的硬约束是「ImGui 默认字体不含中文字形」。要在 UI 里显示中文，必须打包一份中文字体（Noto Sans CJK 子集约 3–4 MB，gzip 后约 1.5 MB，Web 版也要背这份体积）。

本计划的默认选择：**英文 ASCII**，与现有全部面板、CLI 输出、devlog 一致。启动页菜单的中英对照：

| 英文（实现用） | 中文（草图） | 命令 |
|---|---|---|
| Periodic table | 元素周期表 | `:table` |
| Molecules | 浏览 / 创建分子 | `:mol` |
| Ionic crystals | 离子化合物 / 晶胞 | `:crystal` |
| Settings | 设置 | `:set` |
| Help | 帮助 | `:help` |

如果你坚持中文 UI，改动量集中在 `theme` 的字体加载与 `startup` 文案表，约 +0.5 天，但要接受体积与 Web 首屏代价。见第 13 节 Q1。

### 1.4 边界：E 阶段做什么、不做什么

**E 做**：启动页、模式状态机、底部状态栏与命令行、命令解析/补全/历史、命令表（映射现有全部功能与 README 命令行）、Panels & Views 选择器、现有面板套壳并默认关闭、Vim 键位（hjkl 等）、Help、基础 `:set`、响应式。

**E 不做**：分子编辑器（F）、晶体创建与多晶胞（G）、中文字体、完整 Vim 模态（Visual 块选、宏、寄存器、多缓冲区、`:!` shell）、分屏。

**一个必须说清的事实**：图 3 的 Edit 模式（`add atoms`、`Now selecting: C1`）依赖尚不存在的**分子编辑器**（`editor/` 层、放置/删除/建键/撤销/导出）。它不是「UI 换个皮」能变出来的。因此：
- E 阶段只做 **Edit 模式骨架与入口**（`Edit` 状态、EDITOR 面板只读占位、`:edit` 返回 `E: editor is stage F`），保证菜单不指向死链；
- 完整编辑能力排到 F（D50–D56）。

---

## 2. 四张草图 → 设计元素

| 草图 | 提取的设计元素 | 落在哪 |
|---|---|---|
| 图 1（Vim 启动屏） | 左侧 `~` 空行、居中大标题、版本与许可证、`:help` 类提示、底部 `-- 模式 --` 状态栏 | 启动页（`01-startup.png`） |
| 图 2（手绘首页） | 大标题、纵向菜单、每项右侧对应命令、底部「按 : 输入指令」 | 启动页 + 底部命令行（`01`） |
| 图 3（手绘编辑页） | 左侧 `control panel` 浮层、`add atoms: C N O H S`、`Now selecting: C1`、原子标签 `C1 / C2`、选中红圈、底部命令行 | Edit 模式（`06-edit.png`，阶段 F） |
| 图 4（现有面板） | Control Panel、Energy Levels、Periodic Table 三个面板保留；从常驻改为手动呼出 | 面板浮层 + 选择器（`04` / `05`，阶段 E） |

**Vim 元素的取舍**（只借「看得懂、用得上」的部分）：

| Vim 元素 | 采用 | 说明 |
|---|---|---|
| 模式状态（`-- NORMAL --`） | ✅ | 状态栏左侧整块底色，颜色区分模式 |
| `:` 命令行 | ✅ | 底部固定一行；`:` 进入，Enter 执行，Esc 取消 |
| Tab 补全 / 历史 | ✅ | 命令名、参数、文件路径 |
| `Esc` 逐层退出 | ✅ | 但 Normal 下 Esc 打开面板选择器（你的要求），不是退出程序 |
| `hjkl` 移动 | ✅（改为旋转） | 3D 视口没有光标，hjkl 映射到相机旋转 |
| `~` 空行 | ✅ | 仅启动页 |
| `:q` `:w` `:e` 等命令名 | ✅ | 同时注册直白别名（`:quit` `:write` `:open`） |
| `/` 搜索 | ✅（面板过滤） | 打开选择器并聚焦过滤框 |
| Visual 模式 / 寄存器 / 宏 / 分屏 / 多缓冲区 | ❌ | 与 ImGui 输入框冲突，收益低 |
| 模式化输入（Insert） | ❌ | 不适用；命令输入是独立输入框 |

---

## 3. 视觉语言

### 3.1 色板（与项目现有深色主题一致）

| 用途 | 值 | 备注 |
|---|---|---|
| 视口背景 | `#0D1118` → `#090C11` 径向渐变 | 沿用程序背景，中心略亮 |
| 面板底 | `rgba(16,21,29,0.955)` | 半透明，能隐约看到 3D 场景 |
| 面板标题栏 | `#1B2533`，下边框 `#2D3A4B` | 30 px 高 |
| 边框 / 分隔线 | `#2D3A4B` / `#26313F` | 1 px，无圆角 |
| 主文字 | `#DBE5F0` | |
| 次文字 | `#9FB0C5` | |
| 弱文字 / 提示 | `#6B7C91` / `#4E5F74` | |
| 强调青 | `#5FD3C0` | 命令名、选中条、焦点 |
| 强调琥珀 | `#F2A65A` | 参数提示、Command 模式块、能级图 ↓ |
| 警告红 | `#E06C75` | 错误消息、选中圈、质子 |
| 成功绿 | `#98C379` | 成功消息、Edit 模式块 |
| 信息蓝 | `#62A9FF` | 能级图 ↑、中子、Normal 模式块 |

模式块底色：Normal `#2D5F8F`、Command `#8A6420`、Edit `#2C6B45`、Startup `#3C4D63`。文字一律白色粗体 `-- MODE --`。

### 3.2 字体

| 用途 | 字体 | 字号 |
|---|---|---|
| 全部 UI | 等宽（见下） | 12–15 px |
| 启动页标题 | 同一等宽，Bold，字距 0.13em | 104 px（按窗口高度缩放） |
| 状态栏 / 命令行 | 同一等宽 | 14–15 px |
| 面板标题 | 同一等宽，Bold，字距 0.08em | 12 px |

**字体选型**（Q2）：
- 方案 A（推荐）：内置 **JetBrains Mono Regular**（SIL OFL，单文件约 300 KB，可进仓库 `assets/fonts/`），大标题、状态栏、代码感最接近 Vim 截图；
- 方案 B：直接用 ImGui 内置 **ProggyClean**（0 字节，像素风，最省），但大标题放大后有锯齿。

两者都不含中文，所以都不改变 1.3 的结论。

### 3.3 尺寸与风格规则

- 基准窗口 1440×900；状态栏 32 px；命令行 30 px；面板标题栏 30 px；面板正文 12 px，行高 19–20 px。
- 圆角一律 0–2 px；阴影只给浮层（`0 18px 60px rgba(0,0,0,.6)`），ImGui 里用 `ImDrawList::AddRectFilled` 画一层柔和底影即可，不必上复杂效果。
- 选中态统一「左侧 3 px 青色竖条 + 背景 `#17343A`」。
- 按钮：1 px 边框、方角；激活态青边 + `#235A55` 底。
- 图标一律用 ASCII/几何字符（`▾` `×` `›` `~`），不引入图标字体。

---

## 4. 界面与模式

### 4.1 启动页（Startup）

进入条件：无命令行文件参数启动；`:startup` / `:home` 返回。

```
┌──────────────────────────────────────────────────────────────┐
│ ~                                                            │
│ ~          ATOMOTHECA                                        │
│ ~          ─────────────────────────────                     │
│ ~          ATOMIC STRUCTURE & MOLECULE VIEWER                │
│ ~          v0.7.0 · MIT License · C++17 / OpenGL 3.3         │
│ ~                                                            │
│ ~            › Periodic table   :table    18 groups · 118 …  │
│ ~              Molecules        :mol      open .mol / .pdb   │
│ ~              Ionic crystals   :crystal  NaCl · unit cells  │
│ ~              Settings         :set      theme · display    │
│ ~              Help             :help     keys · commands    │
│ ~                                                            │
│ ~          j/k move · Enter open · : command · Esc panels    │
├──────────────────────────────────────────────────────────────┤
│ -- STARTUP --  Atomotheca                           0,0 All  │
│ : Type a command and press Enter                             │
└──────────────────────────────────────────────────────────────┘
```

规格：
- 左侧 `~` 列：`x = 44`，从 `y = 58` 起每 36 px 一个，颜色 `#334154`，20 行；窗口变矮时减少行数（`floor((H-140)/36)`）。
- 标题块水平居中，垂直方向从 `H * 0.14` 开始；标题字号 `clamp(H * 0.115, 48, 104)`，窄屏时缩小。
- 菜单 5 项，宽 660（窄屏 `min(660, W-80)`），行高 46；每项四列：箭头 26 / 名称 232 / 命令 112 / 描述剩余。窄屏（< 900）隐藏描述列。
- 交互：`j/k` 移动；`Enter` 打开；`1–5` 直达；鼠标悬停高亮、点击打开；`:` 直接进 Command 模式（预填为空）；`Esc` 在启动页无操作（面板选择器只在 Normal 下有用）。
- 每个菜单项的目标：

| 菜单 | 动作 | 阶段 |
|---|---|---|
| Periodic table | 打开周期表浮层，进入 Normal | E |
| Molecules | 打开 Molecules 面板（示例分子列表 + `Open .mol / .pdb` + `New molecule`） | E（列表/打开）；`New molecule` → F |
| Ionic crystals | 打开晶体面板（现有 NaCl；多晶体 G） | E（NaCl）；G（更多） |
| Settings | 打开 Settings 浮层（`:set` 的图形化版本） | E |
| Help | 打开 Help 浮层 | E |

- 启动页只是 ImGui 覆盖层，**不阻塞** 3D 渲染循环；此时背景是空的深色视口，不加载分子（或加载默认甲烷但不显示，避免启动闪烁——推荐不加载）。
- 拖拽 `.mol/.pdb` 到窗口：直接加载并进入 Normal（不经过启动页）。
- 命令行带文件参数（`molecule_viewer assets/benzene.mol`）：直接进 Normal，不显示启动页（与 Vim `vim file` 一致）。

### 4.2 Normal（主视图）

```
┌──────────────────────────────────────────────────────────────┐
│                                                              │
│                    3D 视口（占满，无顶栏无侧栏）              │
│                    鼠标拖拽旋转 / 滚轮缩放 / 点击拾取          │
│                                                              │
├──────────────────────────────────────────────────────────────┤
│ -- NORMAL --  benzene.mol · 12 atoms · 12 bonds · C6H6  3D 100% 1,1 │
│ : for commands · Esc for panels · h j k l rotate · Space model │
└──────────────────────────────────────────────────────────────┘
```

- 状态栏三段：模式块；上下文（文件名、原子数、键数；原子模式下改为 `oxygen · Z=8 · charge −2 · shells 2, 8`；编辑模式为 `untitled · 2 atoms · 0 bonds · C1 selected`）；右侧（`3D/2D`、缩放百分比、`1,1` 占位，保持 Vim 的右对齐观感）。
- 命令行行：Normal 下显示灰色提示（不是输入框）；Command 模式下同一行变成输入框。
- 鼠标行为全部保留：拖拽旋转、滚轮缩放、点击选中、Shift+点击、点击空白取消、拖拽文件。
- 无面板。`Esc` → 面板选择器；`: ` → Command；旧快捷键直达面板（见第 7 节）。

### 4.3 Command 模式

- 进入：Normal / Startup / Edit 下按 `:`。输入框自动获得焦点，内容以 `:` 开头。
- 输入：全部可打印字符进入缓冲；Backspace 删除；`Ctrl+U` 清空；`Ctrl+W` 删一个词；`Left/Right/Home/End` 移动光标（可选，先做 Backspace）。
- `Tab`：补全。命令名阶段补全命令；空格后按参数类型补全（元素符号、轨道形状、面板名、晶体名、文件路径）。多个候选时在命令行上方弹出列表（`03-command.png`），`Tab` 循环，`Shift+Tab` 反向，`Enter` 接受当前候选并继续/执行。
- `Up/Down`：命令历史（最近 100 条，进程内）。
- `Esc`：取消，回到进入前的模式，不执行。
- `Enter`：执行；成功则回 Normal（或保持当前模式），失败留在 Command 并显示红色错误。
- 结果呈现：
  - 短消息（≤ 1 行）：显示在命令行行，3 秒后恢复提示；成功绿色、失败红色（沿用现有 `statusMsg` 机制）。
  - 长文本（`:dump*`、`:help`、`:panels`）：打开 **Output 浮层**（`07-output.png`），等宽、可滚动、`Esc` 关闭。
  - 状态变更（`:charge +1`、`:orbital pz`）：立即生效并给一行确认，例如 `O²⁻ → O⁻  (charge −1, 9 e⁻)`。
- 命令执行期间**不响应**相机快捷键（hjkl 等）；命令行焦点存在时，字母只进输入缓冲。

### 4.4 浮层（Overlay）

三类浮层，共用一个 z 序栈：

| 浮层 | 打开方式 | 尺寸 | 关闭 |
|---|---|---|---|
| 面板窗口（Control Panel / Periodic Table / Energy Levels / Orbital Shape / Electron Cloud / Help / Settings / Molecules / Editor） | `Esc` 选择器、`:panel <name>`、旧快捷键 | 见 5.2 | `×`、`Esc`、`:close` |
| Panels & Views 选择器 | `Esc`（Normal）、`/`、`:panels` | `min(680, W−32)` × 自适应 | `Esc`、执行、点击遮罩 |
| Output 缓冲 | `:dump*`、`:help`、`:panels` | `min(780, W−32)` × `min(560, H−140)` | `Esc`、`×` |

规则：
- 每个面板**单实例**；再次打开 = 置顶并聚焦，不重复创建。
- 面板可拖动（标题栏拖动），位置在进程内记住；不记忆到磁盘（保持「默认干净」）。
- 点击面板外的 3D 视口**不会**关闭面板（避免误触），但鼠标事件不穿透：`WantCaptureMouse` 为真时不旋转相机、不拾取原子。
- `Esc` 关闭**最上层**浮层；没有浮层时才打开选择器（见 4.5）。
- 遮罩只给选择器与 Output；普通面板不加遮罩（`05-panels.png` 里三个面板可同时看）。

### 4.5 模式状态机与 Esc 优先级

```
                 : / 菜单              Esc / Enter
   ┌──────────┐ ────────┐   ┌──────────┐ ─────────► ┌────────┐
   │ Startup  │         ├──►│  Normal  │◄───────────┤Command │
   └──────────┘ ◄───────┘   └────┬─────┘  Esc/Enter └────────┘
         ▲  :startup            │  ▲
         │                      │  │ Esc（无浮层、无选中）
         │                 :edit│  ▼
         │                (F)   │ ┌──────────────┐
         └──────────────────────┴─┤PanelSwitcher │（浮层，不是模式）
                                   └──────────────┘
   Normal ⇄ Edit（F 阶段）：:edit / Esc
```

模式只有四个：`Startup`、`Normal`、`Command`、`Edit`（F）。**浮层不是模式**，是 Normal/Startup 之上的叠层。

`Esc` 的判定顺序（从高到低，命中即停）：

| 优先级 | 当前状态 | 行为 |
|---|---|---|
| 1 | Command 输入中 | 取消输入，回上一个模式 |
| 2 | 选择器 / Output / Help 浮层打开 | 关闭最上层浮层 |
| 3 | 有面板浮层打开 | 关闭最上层面板 |
| 4 | 有原子选中 | 取消选中（保留原行为） |
| 5 | Edit 模式 | 回 Normal |
| 6 | Normal | 打开 Panels & Views 选择器 |
| 7 | Startup | 无操作 |

> 这改变了旧行为「Esc 无选中时退出程序」。退出统一改为 `:q`（或 `:qa`）。这是有意的：Vim 里 Esc 从不退出。需要在 README 与 Help 里写明（Q3）。

键盘路由（`app/input`）：
- 每帧先判断 `ImGui::GetIO().WantCaptureKeyboard`：为真时（命令输入、选择器过滤框）GLFW 按键回调**只**交给 ImGui，不触发 hjkl / 快捷键。
- 命令输入用 ImGui `InputText` 的 `EnterReturnsTrue` + `CallbackResize`；`Tab` 与 `Up/Down` 用 `ImGuiInputTextFlags` 或回调拦截（ImGui 1.90 支持 `CallbackHistory` / 自定义 `InputTextCallback`）。
- 鼠标：`WantCaptureMouse` 为真时不旋转、不拾取；选择器遮罩点击空白关闭。

### 4.6 Edit 模式（阶段 F 预告，`06-edit.png`）

- 进入：`:` `edit` / `:new`；启动页 Molecules → `New molecule`；退出：`Esc`（回 Normal，保留编辑内容）、`:w` 导出、`:q`。
- 左侧 EDITOR 浮层（替代旧 Control Panel 的位置）：
  - `ADD ATOM`：`C N O H S` 五个快捷元素（数字键或点击切换当前元素）；点击视口放置；放置平面为过原点且垂直于相机的平面（`screenToWorld` 反投影，与现有拾取共用数学）。
  - `SELECTION`：`Now selecting: C1`、元素、坐标；选中原子显示红圈 + 白底标签 `C1`。
  - `BONDS`：`c` 后依次点两个原子建键；键级 `1/2/3`。
  - `KEYS`：`a` 添加、`x` 删除、`c` 建键、`u` 撤销、`r` 重做、`Esc` 回 Normal。
- 3D 标签沿用现有 `atom_label` 投影；新增「序号标签」（`C1`、`C2`，按原子索引编号）。
- 数据层：`editor/molecule_editor`（纯逻辑，不碰 ImGui/GL），撤销栈；导出走 `molfile_writer`（F 阶段新增）。
- E 阶段只放 `Edit` 状态与 EDITOR 只读面板占位（显示 `editor — available in stage F`），`06-edit.png` 是 F 的目标画面。

---

## 5. 布局与尺寸

### 5.1 三档窗口

| 窗口 | 启动页 | Normal | 面板 / 选择器 |
|---|---|---|---|
| 1440×900（基准） | 标题 104 px，菜单 660，显示描述列 | 状态栏 32 + 命令行 30 | 按 5.2 的初始位置 |
| 800×600 | 标题 56 px，菜单 `W−80`，隐藏描述列 | 同上，状态栏上下文自动截断（`…`） | 面板最大 `min(设计宽, W−24)`，初始位置居中错开 |
| 640×480 | 标题 44 px，菜单全宽，`~` 列只留 8 行 | 命令行提示缩短为 `: commands · Esc panels` | 一次只显示一个面板（新开的置顶，其余最小化到标题栏） |

- 所有尺寸 `float` 计算，禁止写死窗口坐标；`layout.h` 只做纯计算（输入 `W,H` 与 `ShellState`，输出矩形），可单测。
- 状态栏高度不随窗口缩放（32 px）；字号不变；窄屏通过隐藏次要信息（描述、右半段）适配。
- HiDPI：沿用现有 `DisplayFramebufferScale` 检查；所有自绘矩形用 `ImDrawList` 的像素坐标，字体用 ImGui 缩放，不混用。

### 5.2 面板初始位置（1440×900 基准，其他尺寸按比例并 clamp 到可视区）

| 面板 | 宽 | 初始位置 | 备注 |
|---|---|---|---|
| Control Panel | 292 | (30, 54) | 可折叠段；高度自适应内容 |
| Periodic Table | 548 | 右上 (W−578, 54) | 118 格 + 详情 |
| Energy Levels | 292 | 左下 (30, 492) | 与 Control Panel 同列，避免叠 |
| Orbital Shape / Electron Cloud | 300 | 左中 (30, 54) 或接在 Control Panel 下方 | 与 Control Panel 互斥占位（打开时替换其位置，不同时显示） |
| Settings | 420 | 居中 | |
| Help | 560 | 居中 | 内容由命令表生成 |
| Editor（F） | 318 | (36, 60) | |

> 旧 `control_panel` 里包含 Orbital Shape / Electron Cloud 两段；新布局把它们拆成独立浮层，Control Panel 只留 MOLECULE / DISPLAY / ATOM MODEL / IONIC CRYSTAL，避免一个面板过长。

---

## 6. 命令系统（核心）

### 6.1 设计原则

1. **一份实现，两处入口**：README 里的 `--dump`、`--dump-table`、`--dump-levels`、`--dump-orbital`、`--dump-cloud` 与 UI 里的 `:dump`、`:dump-table`、`:dump-levels`、`:dump-orbital`、`:dump-cloud` 共用 `app/cli` 的格式化函数与 `chemistry` 数据层，不复制逻辑。
2. **命令是纯逻辑**：`app/command.*` 不 include ImGui / glad，输入字符串、输出 `CommandResult`，可在 `tests/` 里无窗口单测。
3. **命令表数据驱动**：名称、缩写、参数提示、描述、分类、阶段都放在一张 `CommandSpec` 表里；`:` 补全、`:help`、`:panels` 都从这张表读，不另写一份。
4. **动作与 UI 解耦**：命令处理返回 `CommandAction`（枚举 + 参数），由 `ui/shell` 执行打开面板、改电荷、加载文件等副作用；`app/` 不知道 ImGui 的存在。
5. **失败必须说话**：未知命令、参数缺失、歧义、数据不存在都返回 `E: ...`，不静默失败。

### 6.2 语法与解析

```
:name [arg1 [arg2 ...]][!]
```

| 规则 | 说明 |
|---|---|
| 前导 `:` | 可省略（`open x.mol` 也接受）；解析器统一去掉 |
| 命令名 | 小写；大小写不敏感（`Open` 也接受） |
| 参数 | 空白分割；含空格的路径用双引号 `:open "my file.mol"` |
| 缩写 | 先查**显式缩写**（如 `:o`→open、`:orb`→orbital、`:t`→table），再查**唯一前缀**（`:op`→open、`:lv`→levels）；歧义报错并列出候选 |
| `!` | 强制后缀：`:q!`、`:w!`（F 阶段生效，E 阶段接受但忽略）；`:e!` 等价 `:reload` |
| 数字前缀 / 范围 | 不支持（没有行号） |
| 空行 / 纯空白 | 忽略，回 Normal |
| 未知命令 | `E: unknown command: foo`，留在 Command 模式 |
| 参数不足 | `E: argument required: open <file>` |
| 参数过多 | `E: too many arguments (expected 1)` |

歧义示例：`:pa` 同时匹配 `panel` 与 `panels` → `E: ambiguous command: pa (panel, panels)`；`:p` 因显式缩写绑定 `panel`，不歧义。`:c` 显式绑定 `cloud`，`:cr` 绑定 `crystal`，`:ch` 绑定 `charge`，`:clo` 绑定 `close`，避免一堆 `c` 开头的歧义。

**错误消息格式**（统一 `E:` 前缀，红色，显示在命令行行 3 秒）：

| 场景 | 消息 |
|---|---|
| 未知命令 | `E: unknown command: foo` |
| 歧义 | `E: ambiguous command: pa (panel, panels)` |
| 缺参数 | `E: argument required: open <file>` |
| 文件不存在 | `E: file not found: assets/x.mol` |
| 元素不存在 | `E: unknown element: Xx`（附 `:table` 提示） |
| 形状不存在 | `E: unknown orbital: fz (try s, px, py, pz, dxy, dyz, dxz, dx2-y2, dz2)` |
| 阶段未到 | `E: editor is available in stage F (D50–D56)` |
| 设置键不存在 | `E: unknown option: foo (try :set)` |

### 6.3 命令列表

> 表中「缩写」是**显式绑定**；未列缩写的命令支持唯一前缀。阶段列：E = D43–D49，F = D50–D56，G = D57–D62。

#### A. 文件与会话

| 命令 | 缩写 | 参数 | 作用 | 对应 CLI / 现有功能 | 阶段 |
|---|---|---|---|---|---|
| `:open` | `:o` | `<file>` 或省略 | 打开 `.mol` / `.pdb`；省略时弹系统文件对话框 | `molecule_viewer <file>`、`Ctrl+O`、拖拽 | E |
| `:reload` | — | — | 重新读取当前文件（丢弃当前视角与选中） | — | E |
| `:startup` | `:home` | — | 返回启动页 | — | E |
| `:q` | — | — | 退出程序；F 阶段有未保存修改时拒绝 | 旧 `Esc`（已改） | E |
| `:q!` | — | — | 强制退出（F 阶段丢弃修改） | — | E（接受）/ F（生效） |
| `:qa` | `:qall` | — | 退出全部（当前只有一个视口，等同 `:q`） | — | E |
| `:version` | `:ver` | — | 版本、构建信息（Output） | `--version` | E |
| `:help` | `:h` | `[topic]` | 帮助浮层；`topic` 可为命令名或键名（如 `:help dump`、`:help hjkl`） | `--help` | E |

#### B. 面板与视图

| 命令 | 缩写 | 参数 | 作用 | 对应快捷键 / 控件 | 阶段 |
|---|---|---|---|---|---|
| `:panel` | `:p` | `<name>` | 打开并聚焦面板（单实例）；见下方名称表 | 旧快捷键 | E |
| `:panels` | — | — | 打开 Panels & Views 选择器 | `Esc`（Normal）、`/` | E |
| `:close` | `:clo` | — | 关闭最上层浮层/面板 | `Esc`、`×` | E |
| `:only` | — | — | 关闭除最上层外的所有面板 | — | E |
| `:view` | — | `3d` \| `2d` | 切换 3D 分子 / 2D 原子视图 | `V` | E |
| `:model` | — | `ball` \| `space` | 球棍 / 空间填充 | `Space` | E |
| `:labels` | — | `all` \| `selected` \| `off` | 原子标签显示策略 | 面板勾选 | E |
| `:rotate` | — | `on` \| `off`（省略 = 切换） | 自动旋转 | 面板勾选 | E |
| `:charge` | `:ch` | `<+n>` \| `<-n>` \| `0` | 改变当前元素电荷；`+` 失电子 | `+` / `-` | E |
| `:element` | `:el` | `<sym>` \| `<Z>` | 选中元素（周期表 / 原子模式） | 点击周期表 | E |
| `:table` | `:t` | — | 打开周期表面板 | `P` | E |
| `:levels` | `:lv` | `[sym]` | 打开能级图；可同时切换元素 | `L` | E |
| `:orbital` | `:orb` | `<shape>` | 显示 3D 轨道形状（`s px py pz dxy dyz dxz dx2y2 dz2`） | `O` + 面板下拉 | E |
| `:cloud` | `:cl` | `[n orbital]` | 电子云点云（如 `:cloud 3dz2`、`:cloud 2p`） | `C` + 面板 | E |
| `:crystal` | `:cr` | `[name]` | 显示离子晶体；省略名用当前/默认 `nacl` | `I` | E（NaCl）/ G（更多） |
| `:molecules` | `:mol` | — | 打开 Molecules 面板（示例列表 + 打开 + 新建） | 启动页菜单 | E |
| `:settings` | — | — | 打开 Settings 面板（`:set` 的图形版） | 启动页菜单 | E |

`:panel <name>` 的名称（同时是补全候选）：

| name | 面板 | 旧快捷键 |
|---|---|---|
| `control` | Control Panel | `Tab` |
| `periodic` | Periodic Table | `P` |
| `levels` | Energy Levels | `L` |
| `orbital` | Orbital Shape | `O` |
| `cloud` | Electron Cloud | `C` |
| `molecules` | Molecules（示例 / 打开 / 新建） | — |
| `settings` | Settings | — |
| `help` | Help | `?` / `/` |
| `editor` | Editor（F 阶段占位） | — |

> `atom3d` / `atom2d` / `crystal` 是**视图**不是面板：选择器里选中它们 = 切换视图并打开 Control Panel 到对应段；命令行为 `:view 2d`、`:panel control` + `:crystal`。

#### C. 数据转储（复用 README 命令行）

| 命令 | 参数 | 输出 | 对应 CLI | 阶段 |
|---|---|---|---|---|
| `:dump` | `<sym>` \| `<Z>` | 元素完整报告 → Output 浮层 | `--dump O` | E |
| `:dump-table` | — | ASCII 周期表 → Output | `--dump-table` | E |
| `:dump-levels` | `<sym>` | ASCII 能级图（含中性 + 常见离子）→ Output | `--dump-levels Fe` | E |
| `:dump-orbital` | `[shape]` | 轨道网格自检 + ASCII 剖面 → Output | `--dump-orbital pz` | E |
| `:dump-cloud` | `[n orbital]` | 电子云采样统计 → Output | `--dump-cloud 3dz2` | E |
| `:dump-crystal` | `[name]` | 晶体数据自检 → Output | `--dump-crystal` | E |

**注意两对易混命令**：

| 打开面板 | 输出文本 |
|---|---|
| `:table`（`P`） | `:dump-table` |
| `:levels Fe`（`L`） | `:dump-levels Fe` |
| `:orbital pz`（`O`） | `:dump-orbital pz` |
| `:cloud 3dz2`（`C`） | `:dump-cloud 3dz2` |
| `:crystal nacl`（`I`） | `:dump-crystal nacl` |
| `:dump Fe` | 无对应面板（元素报告） |

**语言问题（重要）**：现有 `--dump` 输出含中文（`元素数据库`、`Iron (Fe) 铁` 等），而 ImGui 默认字体没有中文字形，直接搬进 Output 浮层会显示成方框。做法：
- `app/cli` 的格式化函数加 `Lang` 参数：`formatElement(sym, Lang::Zh)` 给命令行，`Lang::En` 给 UI；
- `--dump*` 继续用 `Lang::Zh`，输出逐字不变（回归要求）；
- `:dump*` 用 `Lang::En`，字段名与数值同源，只是标签英文；
- `:help`、`:panels` 等 UI 文本本来就是英文。

#### D. 设置

| 命令 | 参数 | 作用 | 对应现有控件 | 阶段 |
|---|---|---|---|---|
| `:set` | — | 列出全部可设置项与当前值（Output） | — | E |
| `:set` | `key=value` | 修改一项，立即生效 | 见下表 | E |
| `:colorscheme` | `default`（预留） | 主题；E 阶段只有 `default` | — | E（占位） |

可设置键（映射到 `AppState` 现有字段，不新增状态）：

| key | 取值 | 对应 |
|---|---|---|
| `theme` | `dark` | 主题（预留） |
| `model` | `ball` \| `space` | 球棍 / 填充 |
| `labels` | `all` \| `selected` \| `off` | 标签 |
| `rotate` | `on` \| `off` | 自动旋转 |
| `background` | `#rrggbb` | 背景色 |
| `ambient` | `0.0–1.0` | 环境光 |
| `specular` | `0.0–1.0` | 高光强度 |
| `shininess` | `1–256` | 光泽度 |
| `fill` | `0.0–1.0` | 补光 |
| `radius` | `0.2–2.0` | 原子半径缩放 |

#### E. 编辑器（阶段 F）

| 命令 | 缩写 | 参数 | 作用 | 键位 | 阶段 |
|---|---|---|---|---|---|
| `:edit` | `:e` | `[file]` | 进入 Edit 模式；有文件则加载，无则新建 | — | F |
| `:new` | — | — | 新建空分子并进入 Edit | — | F |
| `:add` | — | `<El>` | 选择待放置元素（`C N O H S` 等） | `a` 后按元素键 | F |
| `:delete` | `:del` | — | 删除选中原子 | `x` | F |
| `:bond` | — | `<1\|2\|3>` | 进入建键 / 设置键级 | `c` | F |
| `:undo` | `:u` | — | 撤销 | `u` | F |
| `:redo` | `:re` | — | 重做 | `r` | F |
| `:write` | `:w` | `[file]` | 导出 `.mol`（V2000） | — | F |
| `:wq` | — | `[file]` | 导出并退出 Edit | — | F |

#### F. 晶体 / 离子化合物（阶段 G）

| 命令 | 缩写 | 参数 | 作用 | 阶段 |
|---|---|---|---|---|
| `:crystal` | `:cr` | `nacl` \| `cscl` \| `diamond` \| `graphite` \| `dryice` | 切换内置晶体 | E（仅 nacl）/ G |
| `:cell` | — | `1` \| `2` \| `3` | 每轴重复次数（1×1×1 … 3×3×3） | G |
| `:ion` | — | `<species>` | 选中离子种类（如 `na+`、`cl-`） | G |
| `:new` | — | `crystal <type>` | 从空白晶胞开始创建 | G |
| `:add` | — | `ion <species>` | 向晶胞添加离子 | G |

### 6.4 与 README 命令行的映射总表

| README 命令行 | UI 等价 | 输出位置 | 备注 |
|---|---|---|---|
| `molecule_viewer` | 启动页 | — | 无参数进 Startup |
| `molecule_viewer assets/benzene.mol` | `:open assets/benzene.mol` | 3D 视口 | 带参数直接进 Normal |
| `--help` | `:help` | Help 浮层 / Output | CLI 输出保持原样 |
| `--version` | `:version` | 命令行消息 / Output | 同一版本号来源 |
| `--dump O` | `:dump O` | Output | UI 用英文标签，数值同源 |
| `--dump-table` | `:dump-table` | Output | 另有 `:table` 面板 |
| `--dump-levels Fe` | `:dump-levels Fe` | Output | 另有 `:levels Fe` 面板 |
| `--dump-orbital pz` | `:dump-orbital pz` | Output | 另有 `:orbital pz` |
| `--dump-cloud 3dz2` | `:dump-cloud 3dz2` | Output | 另有 `:cloud 3dz2` |
| `--dump-crystal nacl` | `:dump-crystal nacl` | Output | 另有 `:crystal nacl` |
| 拖拽文件 | — | 3D 视口 | 直接进 Normal |
| `Ctrl+O` | `:open`（无参） | 系统对话框 | 同一 `filedialog::openMoleculeDialog()` |

实现方式：`app/cli.cpp` 现有 `--dump` 的打印逻辑抽成 `std::string formatElement(const std::string& sym, Lang lang)` 等 5 个函数；`main`/CLI 入口打印返回值（中文）；`:dump` 调同一函数（英文）并把字符串塞进 Output 浮层。CLI 回归测试逐字比对。

### 6.5 补全与历史

| 上下文 | 补全数据源 | 示例 |
|---|---|---|
| 命令名（行首） | `CommandSpec` 表 | `:or` → `orbital` |
| `:panel` 参数 | 面板名表（9 个） | `:panel per` → `periodic` |
| `:element` / `:dump` / `:levels` / `:dump-levels` | `elements.json` 的符号（大小写不敏感，补全成标准写法） | `:dump f` → `Fe` / `F` / `Fl`… |
| `:orbital` / `:dump-orbital` | 9 个形状名 | `:orb dz` → `dz2` |
| `:cloud` / `:dump-cloud` | `n` 1–6 + `s/p/d`（`l ≤ n−1`） | `:cl 3d` → `3dz2`… |
| `:crystal` / `:dump-crystal` | 晶体名表 | `:cr na` → `nacl` |
| `:open` / `:edit` / `:write` | 文件路径（CWD + `assets/`，只列 `.mol` `.pdb`） | `:open benz` → `assets/benzene.mol` |
| `:set` 的 key | 键表 | `:set lab` → `labels=` |
| `:set` 的 value | 枚举值或数值范围提示 | `:set model=` → `ball` / `space` |

- 弹出列表最多 8 行，超出可滚动；`Tab` 循环、`Shift+Tab` 反向、`Enter` 接受并执行、`Esc` 关闭列表但不退出 Command。
- 历史：最近 100 条，`Up/Down` 浏览；不落盘（下次启动清空）。
- 补全函数 `complete(line)` 是纯函数，输入整行、输出候选列表与替换区间，可单测。

### 6.6 接口草案（`app/command.h`）

```cpp
namespace app {

enum class CommandCategory { File, Panel, Dump, Set, Edit, Crystal };
enum class Stage { Now, Edit, Crystal };

// 命令执行后交给 UI 的动作；app 层不直接操作 ImGui / GL
enum class ActionKind {
    None, OpenFile, OpenDialog, OpenPanel, CloseTop, ShowSwitcher,
    SetCharge, SelectElement, SetView, SetModel, SetLabels, SetRotate,
    SetOrbital, SetCloud, SetCrystal, LoadMolecule, Quit, GoStartup,
    Output, EnterEdit, ExitEdit, SetOption, Undo, Redo
};

struct CommandAction {
    ActionKind kind = ActionKind::None;
    int         iarg = 0;          // 电荷、面板 id、电荷数等
    float       farg = 0.0f;
    std::string sarg;              // 路径、元素符号、形状名等
};

struct CommandSpec {
    const char*     name;          // "open"
    const char*     abbrev;        // "o"（可空）
    const char*     args;          // "<file>" / "[shape]"
    const char*     desc;          // 一行英文说明
    CommandCategory category;
    Stage           stage;
};

struct CommandResult {
    bool          ok = true;
    std::string   message;         // 命令行短消息（成功 / E: 错误）
    std::string   output;          // 非空 → Output 浮层
    CommandAction action;
};

class CommandRegistry {
public:
    static const std::vector<CommandSpec>& specs();
    static CommandResult execute(const std::string& line);          // 解析 + 执行
    static std::vector<std::string> complete(const std::string& line); // 补全候选
    static std::string helpText(const std::string& topic);          // 由 specs() 生成
};

} // namespace app
```

- `execute()` 只依赖 `cli` / `chemistry` / `data`，不 include ImGui、glad、GLFW。
- `ui/shell` 拿 `CommandResult`：`output` 非空 → 打开 Output；`action` 非 `None` → 在 UI 层执行（如 `OpenPanel` 查面板注册表、`SetCharge` 改 `AtomState`、`OpenFile` 调 `loadMoleculeFile`）。
- 命令处理表放 `app/command_table.cpp`，每行一个 lambda：`{ "open", "o", "<file>", "open a .mol / .pdb file", CommandCategory::File, Stage::Now, handleOpen }`。
- 单测直接调 `CommandRegistry::execute("dump O")`，断言 `action.kind == Output`、`output` 含 `1s2 2s2 2p4`、`ok`；错误路径断言 `message` 以 `E:` 开头。

### 6.7 帮助与自文档

- `:help` 从 `specs()` 生成分类表，不另写一份；`:help <命令>` 显示单条详情（参数、缩写、对应 CLI）。
- `:panels` 列表与选择器共用 `PanelSpec` 注册表。
- `--help` 的 CLI 输出**保持现状**（不改为命令表生成），避免破坏既有回归；两者描述同源但格式不同。

---

## 7. 面板呼出与现有面板改造

### 7.1 面板注册表

新增 `ui/panel_registry`：一张 `PanelSpec` 表描述每个可呼出对象。

| 字段 | 说明 |
|---|---|
| `id` | 枚举 `PanelId`（`Control`、`Periodic`、`Levels`、`Orbital`、`Cloud`、`Molecules`、`Settings`、`Help`、`Editor`） |
| `name` | 命令与选择器用的短名（`control`、`periodic`…） |
| `title` | 标题栏文案（`CONTROL PANEL`…） |
| `shortcut` | 旧快捷键（`Tab`、`P`、`L`、`O`、`C`、`?`），无则空 |
| `defaultPos` / `defaultSize` | 初始矩形（按 5.2，随窗口 clamp） |
| `draw` | 绘制函数指针（由各面板模块提供） |
| `kind` | `Panel`（窗口）或 `View`（`atom3d` / `atom2d` / `crystal`，选中即切视图） |

状态（`ShellState`）：每个面板 `bool open`、`ImVec2 pos`、`bool focused`；`std::vector<PanelId> zOrder` 作为叠放栈。**默认全部 `open = false`**。

### 7.2 四种呼出方式

| 方式 | 行为 |
|---|---|
| `Esc`（Normal，无浮层无选中） | 打开 Panels & Views 选择器（`04-panel-switcher.png`）；`1–9`、`j/k`、`Enter`、点击，或输入过滤词 |
| `:panel <name>` | 直接打开并置顶指定面板；`name` 可 Tab 补全 |
| 旧快捷键 `Tab P L O C A V I ?` | 直达：打开/关闭对应面板或切换视图（保留既有习惯） |
| 启动页菜单 / 面板内按钮 | `Periodic table` → 周期表；`Molecules` → Molecules 面板；`Settings` → Settings；`Help` → Help |

### 7.3 现有面板怎么改

| 现有文件 | 现状 | 改造 | 阶段 |
|---|---|---|---|
| `ui/control_panel.*` | 一个长面板，含 MOLECULE / DISPLAY / ORBITAL SHAPE / ANIMATION / LIGHTING / BACKGROUND / ELEMENT LEGEND | 拆成 **Control Panel**（MOLECULE / DISPLAY / ATOM MODEL / IONIC CRYSTAL）、**Orbital Shape**、**Electron Cloud** 三个面板；内容与控件 ID 不变，只换外层壳与标题栏 | E（D47） |
| `ui/periodic_table.*` | 独立窗口，可拖动 | 套用统一面板壳（标题栏 + × + 主题），默认关闭；内容不变 | E（D47） |
| `ui/energy_diagram.*` | 独立窗口 | 同上；默认关闭 | E（D47） |
| `ui/orbital_panel.*` / `ui/cloud_panel.*` | 作为 Control Panel 的段落 | 变成独立面板（可单独呼出），由 Control Panel 的折叠段改为面板入口 | E（D47） |
| `ui/atom_view_2d.*` | 2D 玻尔视图（`V`） | 视图，不是面板；选择器里作为 View 项，切换视图并打开 Control Panel | E（D47） |
| 3D 原子模型（`A`）、离子晶体（`I`） | 场景开关 | 保留快捷键；选择器里的 View 项 = 切到该视图 + 打开 Control Panel | E（D47） |
| 新增 `ui/molecules_panel.*` | — | 示例分子列表（`assets/*.mol`、`*.pdb`）、`Open .mol / .pdb…`、`New molecule`（F 占位） | E（D44/D47） |
| 新增 `ui/settings_panel.*` | — | `:set` 的图形版：主题、模型、标签、旋转、背景、光照滑条 | E（D48） |
| 新增 `ui/help_panel.*` | — | 由 `CommandSpec` 表生成的帮助；键位表 | E（D48） |

### 7.4 选择器列表（`04-panel-switcher.png`）

| # | 名称 | 快捷键 | 类型 | 说明 |
|---|---|---|---|---|
| 1 | Control panel | `Tab` | Panel | molecule · display · lighting · background |
| 2 | Periodic table | `P` | Panel | 118 elements · electron configuration · ions |
| 3 | Energy levels | `L` | Panel | orbital boxes · ↑↓ · 4s below 3d |
| 4 | Orbital shape | `O` | Panel | s / p / d meshes · opacity |
| 5 | Electron cloud | `C` | Panel | probability density point cloud |
| 6 | Atom model (3D) | `A` | View | nucleus · shells · electrons |
| 7 | Atom view (2D) | `V` | View | Bohr shells · nucleus · electrons |
| 8 | Ionic crystal | `I` | View | NaCl · repeat · ion radii |
| 9 | Help | `?` | Panel | keys · commands · about |

`/` 在 Normal 下直接打开选择器并把焦点放进过滤框（输入即筛选名称/描述）；`Esc` 清空过滤，再 `Esc` 关闭。选择器底部提示 `1–9 open · j/k move · Enter open · Esc close · or type :panel <name>`。

---

## 8. 键位总表

### 8.1 Normal

| 键 | 动作 | 说明 |
|---|---|---|
| `h` / `l` | 相机水平旋转（±5°） | 对应 Vim 的左右移动；`Shift` 按住时 ±15° |
| `j` / `k` | 相机俯仰（±5°） | 同样支持 Shift 大步 |
| `g g` | 重置视角（相机回到默认球坐标） | 连续两次 `g`；第一次 `g` 后 500 ms 内有效 |
| `G` | 适配视图（按当前分子/原子半径重算相机距离） | |
| `:` | 进入 Command 模式 | |
| `/` | 打开 Panels & Views 选择器并聚焦过滤框 | 原 `/` 帮助改为 `?`（见 8.4） |
| `Esc` | 按 4.5 的优先级：取消选中 → 打开选择器 | 不再退出程序 |
| `Tab` | 开/关 Control Panel | 保留 |
| `P` / `L` / `O` / `C` | 开/关 周期表 / 能级图 / 轨道形状 / 电子云 | 保留 |
| `A` / `V` / `I` | 切换 3D 原子模型 / 2D 视图 / 离子晶体 | 保留 |
| `N` / `E` | 原子核 / 电子壳层开关（原子模型内） | 保留 |
| `+` / `-` | 电荷 +1 / −1 | 保留 |
| `Space` | 球棍 / 空间填充 | 保留 |
| `Ctrl+O` | 打开文件对话框 | 保留 |
| `?` | Help 面板 | 原 `/` 的帮助迁到这里 |
| 鼠标拖拽 / 滚轮 / 点击 | 旋转 / 缩放 / 拾取 | 保留 |

### 8.2 Command

| 键 | 动作 |
|---|---|
| 可打印字符 | 进入命令缓冲（`:` 后） |
| `Backspace` | 删除前一字符 |
| `Ctrl+U` / `Ctrl+W` | 清空 / 删一个词 |
| `Tab` / `Shift+Tab` | 补全下一个 / 上一个候选 |
| `Up` / `Down` | 历史上一条 / 下一条 |
| `Enter` | 执行；成功回 Normal，失败留在 Command |
| `Esc` | 取消输入，回上一个模式 |

### 8.3 Startup / Edit（F）

| 模式 | 键 | 动作 |
|---|---|---|
| Startup | `j` / `k`、`Enter`、`1–5` | 移动 / 打开 / 直达 |
| Startup | `:` | 进 Command |
| Startup | 鼠标点击菜单 | 打开 |
| Edit（F） | `a` | 进入添加原子（随后 `C/N/O/H/S` 或点击面板按钮选元素，点击视口放置） |
| Edit（F） | `x` | 删除选中原子 |
| Edit（F） | `c` | 进入建键（依次点两个原子）；`1/2/3` 设键级 |
| Edit（F） | `u` / `r` | 撤销 / 重做 |
| Edit（F） | `Esc` | 回 Normal（保留编辑内容） |
| Edit（F） | `:` | Command（`:w` 导出、`:q` 退出） |
| Edit（F） | `h j k l` | 仍旋转相机（与 Normal 相同） |

### 8.4 与旧键位的冲突及处理

| 旧行为 | 新行为 | 处理 |
|---|---|---|
| `Esc` 无选中时退出程序 | `Esc` 打开选择器；退出用 `:q` | **有意变更**；README、Help、启动页提示都要写；Q3 确认 |
| `/` 打开帮助 | `/` 打开选择器过滤；`?` 打开帮助 | 变更；Help 里标注 |
| 面板常驻 | 面板默认关闭 | 变更；首次打开后记住（仅进程内） |
| 其余（P/L/O/C/A/V/I/N/E/Tab/Space/+/-/Ctrl+O） | 不变 | 保留，回归测试逐项检查 |

---

## 9. 文件与模块划分

### 9.1 新增

| 文件 | 职责 | 依赖 | 预算（行） |
|---|---|---|---|
| `src/app/mode.h/.cpp` | `Mode` 枚举、`Esc` 决策纯函数、模式转移 | 无（纯逻辑） | ≤ 120 |
| `src/app/command.h/.cpp` | 解析、注册表、执行、补全、帮助文本 | `cli` / `chemistry` / `data` | ≤ 300 |
| `src/app/command_table.cpp` | 命令表（`CommandSpec` + handler） | `command.h` | ≤ 260 |
| `src/app/keymap.h/.cpp` | Normal/Command/Edit 键 → `Action` 纯函数 | 无 | ≤ 120 |
| `src/ui/theme.h/.cpp` | 色板、字体、`applyTheme()`、常用绘制（模式块、标题栏、按钮） | ImGui | ≤ 150 |
| `src/ui/shell.h/.cpp` | 唯一 UI 入口 `drawShell()`：状态栏、命令行、浮层栈、动作执行 | ImGui + `app/command` + 各面板 | ≤ 420 |
| `src/ui/startup.h/.cpp` | 启动页（`~` 列、标题、菜单） | `theme` / `shell` | ≤ 220 |
| `src/ui/panel_registry.h/.cpp` | `PanelId` / `PanelSpec` 表、开关状态、z 序 | `theme` + 各面板 | ≤ 180 |
| `src/ui/panel_switcher.h/.cpp` | Panels & Views 选择器（过滤、键盘） | `panel_registry` | ≤ 160 |
| `src/ui/output_view.h/.cpp` | Output 浮层（滚动文本） | `theme` | ≤ 120 |
| `src/ui/molecules_panel.h/.cpp` | 示例分子列表 + 打开 + 新建 | `theme` / `file_dialog` | ≤ 160 |
| `src/ui/settings_panel.h/.cpp` | `:set` 的图形版 | `theme` | ≤ 160 |
| `src/ui/help_panel.h/.cpp` | 由命令表生成的帮助 | `app/command` | ≤ 140 |
| `tests/test_command.cpp` | 解析 / 缩写 / 歧义 / 错误 / 补全 / dump 文本 | `app/command` | — |
| `tests/test_mode.cpp` | Esc 优先级、模式转移、键位映射 | `app/mode` / `app/keymap` | — |

### 9.2 修改

| 文件 | 改动 | 影响面 |
|---|---|---|
| `src/main.cpp` | 只调 `ui::shell::drawShell(...)`；移除旧的各面板 `Begin/End` 调用 | 行数下降，目标 ≤ 220 |
| `src/app/app_state.h` | 新增 `ShellState`（mode、command buffer、history、panel 状态、output 文本）；不复制已有字段 | 全局状态仍一份 |
| `src/app/input.cpp` | 键位路由：`WantCaptureKeyboard` 优先；Normal 下调用 `keymap`；Command 下不触发相机；`Esc` 交 `mode::decideEsc` | 输入行为，需回归 |
| `src/app/cli.h/.cpp` | 抽 `formatElement/Table/Levels/Orbital/Cloud/Crystal(sym, Lang)` 返回字符串；`--dump*` 打印原中文 | CLI 输出逐字不变 |
| `src/ui/control_panel.*` | 拆段、套壳、默认关闭 | 面板内容不变 |
| `src/ui/periodic_table.*` / `energy_diagram.*` / `orbital_panel.*` / `cloud_panel.*` | 套统一面板壳、默认关闭、尺寸/位置由 layout 给 | 内容不变 |
| `src/ui/atom_view_2d.*` | 套壳（作为 View 打开时） | 内容不变 |
| `CMakeLists.txt` | 加入新 `.cpp` 与 2 个测试目标（`enable_testing` 已有） | 构建 |
| `tests/CMakeLists.txt`（若独立） | 注册 `command` / `mode` 测试 | 测试 |

### 9.3 依赖方向（保持单向）

```
main.cpp
  └─ ui/shell ──► ui/{startup, panel_*, output_view, theme}
                   │
                   ├─► app/command ──► app/cli ──► chemistry / data
                   ├─► app/mode / keymap（纯逻辑）
                   └─► ui/control_panel, periodic_table, energy_diagram, ...
  └─ render（不变）
```

- `app/command`、`app/mode`、`app/keymap` 不 include ImGui、glad、GLFW。
- `ui/*` 不 include glad。
- 命令动作（打开文件、改电荷、切视图）通过 `Shell` 调既有 `app` 函数，不直接碰渲染。

### 9.4 行数预算

| 文件 | E 收口上限 |
|---|---|
| `main.cpp` | ≤ 220（D27 基线 246） |
| `ui/shell.cpp` | ≤ 420 |
| `app/command.cpp` | ≤ 300 |
| `app/command_table.cpp` | ≤ 260 |
| 现有面板文件 | 增长 ≤ 10%（只套壳，不加功能） |

---

## 10. 逐日计划（D43–D49，阶段 E，收口 0.7.0）

> 每天 1–2 小时；没做完顺延，不压缩验收。C、D 阶段（D34–D42）先完成，本表从 D43 起。

### D43 主题、Shell 骨架与底部两行

- **目标**：Normal 画面变成「3D 视口 + 状态栏 + 命令行」，无顶栏、无侧栏、无面板。
- **涉及**：新增 `ui/theme.*`、`ui/shell.*`；改 `main.cpp`、`app/app_state.h`。
- **做法**：`theme` 集中色板/字号/间距，`applyTheme()` 设置 ImGui 样式（方角、细边框、深色）；`shell::drawShell()` 画一个全屏无边框窗口，底部 `ImDrawList` 画 32 px 状态栏（模式块 + 上下文 + 右侧）与 30 px 命令行；3D 视口仍是全屏，ImGui 覆盖在上层；模式先固定 `Normal`。
- **验收**：启动后画面与 `02-normal.png` 一致（无面板）；状态栏显示文件名/原子数/键数；1440×900 与 800×600 都不遮挡 3D；`main.cpp` 行数不增。
- **预估**：1 天

### D44 启动页与 Startup 模式

- **目标**：无文件参数启动时显示 `01-startup.png`；菜单可用。
- **涉及**：新增 `ui/startup.*`、`ui/molecules_panel.*`；改 `shell`、`main.cpp`（参数判断）。
- **做法**：`~` 列、标题（字号按窗口高度 clamp）、版本行、5 项菜单；`j/k/Enter/1–5/点击`；菜单动作：Periodic table → `:table`，Molecules → 打开 Molecules 面板（示例列表可加载），Ionic crystals → 现有 NaCl，Settings/Help → 占位（D48 完成）；`:` 直接进 Command；命令行带文件参数或拖拽文件时跳过启动页。
- **验收**：无参数启动显示启动页；`Enter` 第一项打开周期表并进入 Normal；`:startup` 能返回；带文件参数启动不显示启动页；启动页在 640×480 不溢出。
- **预估**：1 天

### D45 模式状态机、命令解析与命令表（第一批）

- **目标**：`:` 能输入并执行命令；错误有提示；`Esc` 按优先级工作。
- **涉及**：新增 `app/mode.*`、`app/command.*`、`app/command_table.cpp`、`ui/command_line.*`（或并入 shell）、`tests/test_command.cpp`、`tests/test_mode.cpp`。
- **做法**：`Mode { Startup, Normal, Command, Edit }`；`decideEsc(state)` 纯函数；命令解析（名、显式缩写、唯一前缀、引号参数、`!`）；第一批命令：`:open` `:reload` `:startup` `:q` `:qa` `:version` `:help` `:panel` `:panels` `:close` `:view` `:model` `:labels` `:rotate` `:charge` `:element` `:table` `:levels` `:orbital` `:cloud` `:crystal`；命令名补全与历史；命令行 `InputText` 焦点管理。
- **验收**：`:charge +1` 改变电荷并回显；`:open assets/water.mol` 加载；`:foo` 显示 `E: unknown command: foo`；`:pa` 报歧义；`test_command`、`test_mode` 全绿；命令输入时按 `h` 不会旋转相机。
- **预估**：1 天

### D46 参数补全、Output 浮层与 `:dump*`

- **目标**：README 的 5 个 `--dump*` 在 UI 里可用；长输出有地方看。
- **涉及**：改 `app/cli.*`（`Lang` + 字符串化）；新增 `ui/output_view.*`；改 `app/command.*`（补全参数）；`tests/test_command.cpp` 增用例。
- **做法**：`:dump` `:dump-table` `:dump-levels` `:dump-orbital` `:dump-cloud` `:dump-crystal` → `Output` 浮层（英文标签）；参数补全（元素、形状、面板名、晶体名、文件路径）；Output 可滚动、`Esc` 关闭。
- **验收**：`:dump O` 输出含 `1s2 2s2 2p4`、`shells 2, 6`；`:dump-levels Fe` 与 `--dump-levels Fe` 数值一致；`--dump*` 命令行输出与 D33 基线逐字相同（脚本比对）；`:open benz<Tab>` 补全到 `assets/benzene.mol`。
- **预估**：1 天

### D47 面板注册表、Esc 选择器与现有面板套壳

- **目标**：面板全部默认关闭，`Esc`/`:panel`/快捷键都能呼出；画面与 `04`、`05` 一致。
- **涉及**：新增 `ui/panel_registry.*`、`ui/panel_switcher.*`；改 `ui/control_panel.*`（拆段）、`periodic_table.*`、`energy_diagram.*`、`orbital_panel.*`、`cloud_panel.*`、`atom_view_2d.*`、`shell`。
- **做法**：`PanelSpec` 表；z 序栈；标题栏拖动；统一 `×`；选择器 9 项 + 过滤；`1–9`/`j/k`/`Enter`；旧快捷键开关；Control Panel 拆成三段独立面板；`05-panels.png` 的三面板可同时打开且不重叠（初始位置见 5.2）。
- **验收**：启动后无面板；`Esc` 打开选择器，`1` 打开 Control Panel；`P` `L` 打开周期表与能级图；三个面板同开与 `05-panels.png` 一致；面板上点击不旋转相机；`Esc` 逐层关闭。
- **预估**：1 天

### D48 Vim 键位、Help、`:set` 与响应式

- **目标**：hjkl 旋转、`gg`/`G`、Help 由命令表生成、`:set` 可用、三档窗口不破。
- **涉及**：新增 `app/keymap.*`、`ui/help_panel.*`、`ui/settings_panel.*`；改 `app/input.cpp`、`ui/shell.*`、`ui/startup.*`。
- **做法**：`keymap::normal(key, state) -> Action`；`h/j/k/l` 旋转、`gg` 重置、`G` 适配；`?` Help；`:set` 键表与 Settings 面板；窄屏隐藏描述列、面板 clamp；DPI 检查。
- **验收**：Normal 下 `hjkl` 每次 5°（Shift 15°）；Command 输入时 `hjkl` 只进文本；`:help` 列出全部分类命令（与 `specs()` 数量一致）；`:set labels=off` 立即隐藏标签；640×480 下启动页/选择器/面板不溢出；`--dump*` 回归通过。
- **预估**：1 天

### D49 收口（0.7.0）

- **目标**：清理、回归、文档、发版准备。
- **涉及**：`main.cpp`、`CMakeLists.txt`（版本 0.7.0）、`devlog`（principles / releasenotes）、`README`（只给建议）、`milestone.md`。
- **做法**：删除旧面板 `Begin/End` 残骸与重复状态；确认只有一份 `ShellState`；逐项过功能保全清单与第 11 节验收；`ctest` 全绿、0 告警、glad include 3 行；写 `principles/day43-49-Vim式UI.md` 与逐日原理、`releasenotes/day43-*.md`~`day49-*.md` 回填 0.7.0。
- **验收**：7 张视觉稿对应的画面逐张人工核对；`main.cpp` ≤ 220；`ctest` 5 组全绿（element_data / crystal_data / chemistry_data / command / mode）；`--dump*` 逐字回归；`v0.7.0` tag 由用户打。
- **预估**：1 天

### 10.1 阶段 F：Vim 式分子编辑器（D50–D56，0.8.0）

| 天 | 内容 | 验收锚点 |
|---|---|---|
| D50 | `editor/` 数据层：`MoleculeEditor`（原子/键/选中/撤销栈，纯逻辑） | 单测：放置 20 个、撤销 20 次，状态哈希回到初始 |
| D51 | Edit 模式骨架与 EDITOR 面板（`06-edit.png` 布局、`add atoms`、`Now selecting`） | `:edit` 进入；左侧面板与视觉稿一致；`Esc` 回 Normal |
| D52 | 放置、选择、删除、移动（过原点垂直相机的放置平面） | 点视口放置 C1/C2；`x` 删除；标签与红圈正确 |
| D53 | 建键、删键、键级（单/双/三键渲染） | `c` 点两个原子生成键；键级 2 显示双线 |
| D54 | 撤销 / 重做与键盘全流程（`a x c u r`） | 连续操作 50 步后撤销到初始一致 |
| D55 | `molfile_writer` 导出 `.mol`（V2000）并回读校验 | `:w out.mol` 后重新 `:open`，原子数/键数/坐标一致 |
| D56 | 收口 0.8.0 | 回归、文档、`ctest` 绿 |

### 10.2 阶段 G：晶体 / 晶胞与离子化合物（D57–D62，0.9.0）

| 天 | 内容 | 验收锚点 |
|---|---|---|
| D57 | 晶体 JSON 扩展（晶格矢量、分数坐标、电荷、多晶体索引） | `--dump-crystal` 覆盖 5 种 |
| D58 | 晶胞线框与坐标轴（`GL_LINES`） | 线框与离子位置对齐 |
| D59 | 位点渲染、周期边界、离子半径比例 | NaCl 最近 Na–Cl 282 pm |
| D60 | 多晶胞（`cell 1..3`）与实例化 | 3×3×3 NaCl 216 离子 ≥ 60 fps |
| D61 | 内置晶体库（NaCl / CsCl / 金刚石 / 石墨 / 干冰）与切换 | `:crystal cscl` 切换；菜单可用 |
| D62 | 创建晶胞 / 添加离子（`new crystal`、`add ion`）与收口 0.9.0 | 空白晶胞放置 2 个离子并显示 |

---

## 11. 验证

### 11.1 单测（无窗口、无 GL）

`tests/test_command.cpp`：

| 用例 | 期望 |
|---|---|
| `execute("dump O")` | `ok`，`output` 含 `1s2 2s2 2p4`、`shells 2, 6` |
| `execute("dump 26")` | 同 Fe |
| `execute("o assets/benzene.mol")` | `action.kind == OpenFile`，`sarg == "assets/benzene.mol"` |
| `execute("pa")` | `ok == false`，`message` 含 `ambiguous` 与 `panel, panels` |
| `execute("foo")` | `E: unknown command: foo` |
| `execute("open")` | `action.kind == OpenDialog` |
| `execute("charge +2")` | `action.kind == SetCharge`，`iarg == 2` |
| `execute("set labels=off")` | `action.kind == SetOption` |
| `execute("edit")`（E 阶段） | `E: editor is available in stage F` |
| `complete("orb")` | 含 `orbital`；`complete("open benz")` 含 `assets/benzene.mol` |
| 全部 `--dump*` 对应命令 | `action.kind == Output` 且 `output` 非空 |

`tests/test_mode.cpp`：

| 用例 | 期望 |
|---|---|
| Command + Esc | 回上一个模式，缓冲清空 |
| Output 打开 + Esc | 关闭 Output，模式仍 Normal |
| 面板打开 + Esc | 关闭最上层面板 |
| 有选中原子 + Esc | 取消选中 |
| Normal + Esc（无浮层、无选中） | 打开选择器 |
| Normal + `:` | 进 Command |
| `h/j/k/l` 映射 | 返回对应旋转动作；Shift 大步 |
| `gg` 两次 | 重置视角；单次 `g` 不触发 |

### 11.2 回归（每个 UI 天都跑）

```bash
# D43 开工前把 D33 的 8 条输出存成基线：tests/baseline/dump_*.txt（随仓库提交）
cmake --build build -j$(nproc)          # 0 告警
ctest --test-dir build --output-on-failure
for cmd in "--dump O" "--dump Fe" "--dump-table" "--dump-levels Fe" "--dump-orbital pz" "--dump-cloud 3dz2" "--dump-crystal nacl" "--version"; do
  ./build/molecule_viewer $cmd > /tmp/now.txt
  diff -u tests/baseline/$(echo $cmd | tr ' /' '__').txt /tmp/now.txt
done
grep -rnE "^[[:space:]]*#[[:space:]]*include[[:space:]]*<glad" src/ | wc -l   # 3
wc -l src/main.cpp                                                          # ≤ 220
```

### 11.3 手工验收（对照视觉稿）

| 画面 | 检查点 |
|---|---|
| `01-startup.png` | `~` 列数量随高度变化；标题居中；菜单 5 项；`j/k/Enter` 与鼠标；底部两行 |
| `02-normal.png` | 无任何面板；状态栏三段；命令行提示；鼠标旋转/缩放/拾取正常 |
| `03-command.png` | `:` 进入；输入 `orb` 弹补全；Tab 补全；Up/Down 历史；Esc 取消 |
| `04-panel-switcher.png` | Esc 打开；9 项；过滤；1–9；背景变暗但分子隐约可见 |
| `05-panels.png` | Control Panel / Periodic Table / Energy Levels 同时打开不重叠；点击面板不转相机；Esc 逐层关 |
| `06-edit.png`（F） | EDITOR 面板；C1/C2 标签；红圈；`Now selecting: C1` |
| `07-output.png` | `:dump Fe` 英文报告；滚动；Esc 关闭 |

尺寸矩阵：1440×900、1280×720、800×600、640×480 各过一遍启动页、Normal、选择器、三面板同开。

### 11.4 明确不做

- 不做像素级截图 diff（驱动差异会制造假阳性）；视觉稿只做人工对照。
- 不做 UI 自动化点击（ImGui 无稳定测试接口）；逻辑尽量下沉到 `app/` 单测。

---

## 12. 风险与对策

| # | 风险 | 概率 | 影响 | 对策 |
|---|---|---|---|---|
| R1 | `Esc` 语义变更破坏旧习惯（用户按 Esc 想退出） | 高 | 中 | 启动页/Help/README 写明 `:q` 退出；D49 收口时检查提示文案 |
| R2 | 命令输入时 `hjkl` 同时触发相机旋转 | 高 | 中 | 统一走 `WantCaptureKeyboard`；Command 模式下 `input.cpp` 直接 return；单测覆盖 |
| R3 | ImGui `InputText` 与 Tab/Up/Down 冲突 | 中 | 中 | 用 `InputTextCallback` 拦截；Tab 在补全列表打开时由我们处理，不交给 ImGui 焦点切换 |
| R4 | 中文字体缺失导致中文输出方框 | 高 | 中 | `:dump*` 用英文标签；CLI 保持中文；不把中文放进 UI（Q1 若改再处理字体） |
| R5 | 命令表与 CLI 逻辑漂移 | 中 | 中 | 共用 `cli::format*`；单测比对 `:dump` 与 `--dump` 的关键数值；CLI 逐字回归 |
| R6 | 面板浮层位置重叠/丢焦点 | 中 | 低 | 注册表 + 初始位置表 + clamp；单实例；z 序栈 |
| R7 | 启动页在 Web/小屏不可用 | 中 | 低 | 启动页纯 ImGui、不依赖 GL；尺寸 clamp；Web 阶段再实测 |
| R8 | 行数膨胀（新 UI 文件堆到 shell） | 中 | 中 | 第 9 节预算；`shell.cpp` 只做调度与两行，面板各自成文件 |
| R9 | 拖拽文件与启动页冲突 | 低 | 低 | drop 回调直接加载并切 Normal；启动页状态清掉 |
| R10 | 主题色与现有 3D 场景不协调 | 低 | 低 | 色板沿用现有背景/CPK 强调色；`05` 已按现有画面配色模拟 |

---

## 13. 待确认问题

| # | 问题 | 我的建议 | 影响 |
|---|---|---|---|
| Q1 | UI 文案中文还是英文？中文需打包字体（+3–4 MB，Web 也背） | **英文 ASCII**（符合现有约束；图 2 中文视为草图） | 若选中文，E +0.5 天，Web 首屏变大 |
| Q2 | 等宽字体：内置 JetBrains Mono（~300 KB，OFL）还是 ImGui 默认 ProggyClean | **JetBrains Mono**（大标题与状态栏质感更好） | 仓库多一个字体文件；许可证需附 OFL |
| Q3 | Normal 下 `Esc` 改为打开面板选择器、退出改 `:q`，确认？ | **确认**（按你的设想） | README/Help 行为变更 |
| Q4 | 旧快捷键 `Tab P L O C A V I N E Space +/-` 保留？ | **全部保留**（默认面板关闭，但快捷键直达） | 功能保全清单更容易过 |
| Q5 | 启动页每次启动都显示，还是仅首次 / 无文件时？ | **无文件参数时显示**；带文件直接进 Normal；`:startup` 可回 | 与 Vim 行为一致 |
| Q6 | 命令名用 Vim 风格（`:e` `:q` `:w`）还是直白名（`:open` `:quit` `:write`）？ | **两者都注册**：正式名 + 显式缩写 | 命令表稍大，但两边都顺手 |
| Q7 | 阶段 E 仍按 7 天（D43–D49，0.7.0），F/G 提前、Web 后移，确认？ | **确认** | 影响 `milestone.md` / `dailyplan.md` / `backlog.md` |

---

## 14. 与现有文档的衔接

| 文档 | 需要改什么 |
|---|---|
| `devlog/dailyplan.md` | 阶段 E（D43–D49）整段替换为本文档第 10 节；D50+ 改为 F/G；Web 移到 H |
| `devlog/milestone.md` | 阶段 E 目标改为「Vim 式 Shell」；完成定义改为本文档第 10 节 D49 验收；版本表不变（0.7.0）；新增 F（0.8.0）/G（0.9.0）行 |
| `devlog/backlog.md` | 「分子编辑器」「晶体与晶胞迭代」从 D50+ 顺延项移到 F/G；Web 保持但后移 |
| `devlog/generalplan.md` | 补一条 UI 约定：模式/浮层/命令表在 `app/`，面板注册表在 `ui/`；Esc 语义；命令与 CLI 共用格式化函数 |
| `README.md`（只给建议，不直接改） | 操作段：`Esc` 改为面板选择器、`:q` 退出、`hjkl` 旋转、`/` 选择器、`?` 帮助；新增「命令模式」表（第 15 节速查）；命令行段不变；截图区补 7 张视觉稿或程序截图 |
| `AGENTS.md` | 当前进度更新到 D43；补「UI 文案英文 ASCII」「命令表单一来源」两条约定 |

---

## 15. 附：命令速查（可贴进 README）

```text
文件/会话   :open <file>  :o      :reload   :startup   :q   :qa   :version   :help [topic]
面板/视图   :panel <name> :p      :panels   :close     :view 3d|2d   :model ball|space
            :table :t   :levels [sym] :lv   :orbital <shape> :orb   :cloud [n orbital] :cl
            :crystal [name] :cr     :molecules :mol   :settings   :element <sym|Z> :el
            :charge <+n|-n|0> :ch   :labels all|selected|off   :rotate [on|off]
数据转储    :dump <sym|Z>   :dump-table   :dump-levels <sym>   :dump-orbital [shape]
            :dump-cloud [n orbital]   :dump-crystal [name]
设置        :set   :set key=value   （key: theme model labels rotate background ambient
                                     specular shininess fill radius）
编辑 (F)    :edit [file] :e   :new   :add <El>   :delete :del   :bond <1|2|3>
            :undo :u   :redo :re   :write [file] :w   :wq
晶体 (G)    :crystal <name>   :cell 1|2|3   :ion <species>   :new crystal <type>   :add ion <species>

Normal 键位  h j k l 旋转（Shift 大步）   g g 重置   G 适配   : 命令   / 选择器   ? 帮助
             Esc 逐层退出/面板选择器      Tab 控制面板   P 周期表   L 能级图   O 轨道
             C 电子云   A 原子模型   V 2D 视图   I 离子晶体   N 核   E 壳层
             + / - 电荷   Space 球棍/填充   Ctrl+O 打开
Command 键位 Tab/Shift+Tab 补全   Up/Down 历史   Enter 执行   Esc 取消   Ctrl+U 清空
```

---

> 下一步：确认第 13 节 7 个问题（尤其 Q1 中文、Q3 Esc 语义、Q7 排期）后，本计划升 v1.1 冻结接口；C、D 阶段完成到 D42 后，从 D43 开始按第 10 节逐日交付。


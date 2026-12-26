# 第 43 天实现原理：主题与 Shell 骨架（阶段 E 第 1 天）

阶段 E（D43–D49，Vim 式 Shell）第 1 天。目标只有一件事：**把画面的外壳先立起来**——
去掉顶栏、侧栏和一排面板窗口，3D 视口重新占满整个窗口，底部固定两行：
32 px 状态栏（模式块 + 上下文 + 右侧视图信息）和 30 px 命令行（Normal 提示）。
今天不做启动页、不做命令输入、不做选择器、不改任何化学 / 渲染逻辑；
先把「长什么样」和「怎么不打扰旧交互」这两件事做对。

---

## 1. 今天改了什么

| 文件 | 改动 | 为什么 |
|---|---|---|
| `src/ui/theme.h`（新，73 行） | `namespace ui::theme`：尺寸常量（`kStatusBarH = 32`、`kCommandLineH = 30`、`kPanelTitleH = 30`、`kPadX = 12`）、`constexpr ImU32 rgba(r,g,b,a)`、整套色板（底 `#0D1118`/`#090C11`、面板 `rgba(16,21,29,244)`、标题 `#1B2533`、边框 `#2D3A4B`、文字三档 `#DBE5F0` / `#9FB0C5` / `#6B7C91`、强调青/琥珀/红/绿/蓝、四个模式块底色、状态栏/命令行底、选中/激活填充）、`toVec4` / `applyTheme` / `drawModeBlock` 声明 | 同一个蓝以前在四个面板里各写一次 `IM_COL32`，换皮时必然走样；色板只定义一次（对应 Vim UI 计划 §3） |
| `src/ui/theme.cpp`（新，103 行） | `applyTheme()` 把 ImGui 的圆角全部清 0、窗口/控件边框设 1 px、调内边距、把色板灌进 `ImGuiStyle::Colors`；`drawModeBlock()` 填底色 + 居中白字 | ImGui 默认是圆角、灰色暗色主题；主题只改 `ImGuiStyle`，不改任何面板逻辑，也不碰 GL |
| `src/ui/shell.h`（新，22 行） | 只声明 `void drawShell();` | 调用方（`main.cpp`）只需要知道「画壳」这一件事 |
| `src/ui/shell.cpp`（新，208 行） | 唯一一个全屏无边框壳窗口；用 `ImDrawList` 画底部两行；模式文案与底色映射；上下文文本、右侧视图文本、窄屏截断；`fitText` 按宽度裁剪加 `...` | 见下面 §2–§4 |
| `src/app/app_state.h` | 新增 `struct ShellState { int mode = 1; }` 与 `inline ShellState g_shell;`（`0 Startup / 1 Normal / 2 Command / 3 Edit`，D43 固定 Normal）；`UiState::bgColor` 默认值改为 `#0D1118`（`13/255, 17/255, 24/255`） | 壳的模式跨帧状态只放一处；不复制文件名 / 原子 / 视图（仍读 `g_app` / `g_atom` / `g_ui`）；背景色只改初始值，渲染层照旧纯色清屏 |
| `src/main.cpp`（246 → 230 行） | `renderFrame()` 里原来的控制面板 + 周期表 + 能级图 + 2D 视图四段绘制删掉，换成 `ui::drawShell();`；`main()` 在 `initImGui` 后加一行 `ui::theme::applyTheme();`；include 换成 `ui/shell.h` / `ui/theme.h`（`ui/control_panel.h` 仍保留，`scene` / 文件对话框仍要用它的入口） | 调度变薄；D43 起画面只有 3D 视口 + 底部两行 |
| `CMakeLists.txt` | 源列表加 `src/ui/theme.cpp`、`src/ui/shell.cpp`（2 行） | 新文件入编译；未动 Web 段落 |

**没有改**：`src/app/input.cpp`（冻结）、`web/`、`.github/workflows/web.yml`、任何 `chemistry/` / `data/` / `scene/` / `orbital/` 代码；`CMakeLists.txt` 的 `project(VERSION)` 在 D43 收尾时为 `0.6.0`；随后按用户先打预览 tag 的决定改为 `0.7.0` + `MV_VERSION_SUFFIX "-alpha1"`（`--version` → `v0.7.0-alpha1`，见 §10 补记），阶段 E 收口日 D49 仍升 `1.0.0`（后缀清空）。

---

## 2. 为什么用 `ImDrawList` 自己画底部两行

ImGui 的常规写法是往窗口里放 `ImGui::Text` / `ImGui::Button`，让布局引擎自动排。
状态栏和命令行跟那些面板不一样：

- 它们是**固定几何**的横条：高度写死 32 px / 30 px，宽度永远等于窗口宽，永远贴在窗口底部；
- 左侧有固定宽度的模式块，右侧有一组右对齐的信息，中间是「剩余多少就放多少」的上下文——
  剩余不够时应该截断加 `...`，而不是换行或把右侧挤走；
- 它们不属于任何一个浮层，也不该被面板的拖动 / 折叠影响。

如果交给 ImGui 布局流，就得靠 `SameLine`、`SetCursorPosX`、算宽度，遇到窄窗口还是容易挤成两行。
自己拿 `ImDrawList` 画反而更直接：

```
drawShell()
 ├─ SetNextWindowPos((0,0)) / SetNextWindowSize(W,H)   全屏
 ├─ Begin("##atomotheca-shell", flags...)               唯一壳窗口
 ├─ GetWindowDrawList()
 │   ├─ drawStatusBar()    y ∈ [H-62, H-30)
 │   └─ drawCommandLine()  y ∈ [H-30, H)
 └─ End()
```

每帧从 `io.DisplaySize` 取 `W / H`，所有坐标都由它们推出来，没有写死任何屏幕分辨率。
这样 1440×900、800×600、640×480 都只是 `W` / `H` 变小，两行始终贴着底部、高度不变。

`drawStatusBar` 里的排版顺序是「先算右侧，再截中间」：

1. 模式块宽 `blockW = clamp(W * 0.18, 96, 124)`，从 `x = 0` 画到 `blockW`；
2. 右侧文本先量宽度 `rightW`，起点 `rightX = max(blockW + 8, W - 14 - rightW)`；
3. 中间上下文可用宽 `ctxMaxW = rightX - (blockW + 14) - 12`，`fitText()` 超出就逐字符退到
   `ImGui::CalcTextSize(text + "...") <= ctxMaxW` 为止再加 `"..."`。

`fitText()` 直接按 `char` 退，是因为 UI 文案约定全 ASCII（D26）——没有多字节 UTF-8 被拦腰截断的问题。

---

## 3. 为什么壳窗口必须带 `NoInputs`

D43 还没有 D45 的模式状态机，也没有 D47 的面板路由：鼠标拖拽旋转、滚轮缩放、左键拾取
仍由旧的 `input.cpp` + 相机代码处理。如果壳窗口像普通 ImGui 窗口那样吃输入，
一个铺满全屏的窗口会把所有鼠标事件都截走，3D 视口直接「死掉」。

所以壳窗口的 flags 是：

| flag | 作用 |
|---|---|
| `NoDecoration` | 无标题栏、无关闭按钮 |
| `NoBackground` | 不画窗口自己那块矩形，让 3D 画面透出来（底部两行是我们自己填的实色） |
| `NoMove` | 不可拖动 |
| `NoSavedSettings` | 不往 `imgui.ini` 写位置 |
| `NoFocusOnAppearing` / `NoBringToFrontOnFocus` | 不抢键盘焦点，不改变窗口叠放 |
| **`NoInputs`** | **整个窗口对 ImGui 的输入系统不可见：不截鼠标、不截键盘** |

`NoInputs` 是关键：它让「画一层壳」和「旧输入照常工作」可以同时成立，
D43 因此不需要动冻结的 `input.cpp`。等 D45 要输入 `:` 命令时，做法是把命令行那一小段
改成真正的输入控件（或单独一个可交互窗口），其余区域继续保持不拦截——不是把整个壳变成可交互。

顺带说明：`NoBackground` 是「壳窗口自己不画底」，不代表整个程序背景变了；
3D 场景每帧开头仍然由渲染层 `glClearColor` 清屏，D43 只是把 `g_ui.bgColor` 的**初始值**
从 `{0.08, 0.08, 0.13}` 换成主题深色 `#0D1118`。渐变背景（`#0D1118 → #090C11`）留到后续，
今天不改 `renderer`。

---

## 4. 主题：为什么是「方角 + 1 px 细边框」

Vim 式界面的视觉语言是终端感的：直角、细线、低饱和背景 + 少量强调色。
ImGui 默认样式是圆角卡片 + 偏灰的暗色，所以 `applyTheme()` 里先做三件事：

- 所有 `*Rounding`（Window / Child / Frame / Popup / Scrollbar / Grab / Tab）清 0；
- `WindowBorderSize = 1`、`FrameBorderSize = 1`；
- 把 `ImGuiStyle::Colors` 全部换成 `theme.h` 的色板。

`rgba(r, g, b, a)` 是一个 `constexpr` 小函数，因为 ImGui 的 `ImU32` 是 `0xAABBGGRR`（小端 RGBA），
和平时写的 `#RRGGBB` 顺序不同。统一从 `rgba()` 出，之后要改某个颜色只改一处；
`toVec4()` 反向拆开给 `ImGuiStyle::Colors`（那个数组要 `ImVec4`）。

关于字体（计划 Q2 待确认）：仓库目前没有字体文件，`theme.h` 留了注释——先用 ImGui 内置 ASCII 字体，
以后要把 JetBrains Mono（或备选 ProggyClean）加载进来，只需要在 `applyTheme()` 前补一行
`io.Fonts->AddFontFromFileTTF(...)`，其它代码不用动。中文界面文案本就禁止进 UI（D10 / D26），
所以当前字体不影响任何显示。

---

## 5. 状态栏右侧的「缩放百分比」怎么算

状态栏右侧显示形如 `3D  100%  1,1`：

- `3D` / `2D` 来自 `g_atom.view`（`app::ViewMode::Atom2D`）；
- `100%` 是相对「刚打开这个文件时的贴合距离」的缩放比例；
- `1,1` 是后续功能（多模型 / 选中计数）的占位，D43 固定这个字符串。

为什么是 `100%`？相机初始距离由 `camera.h` 的 `fitToRadius` 定：
距离 = 分子半径 / tan(FOV/2) × 1.55，让整个分子刚好装进视口并留 55% 余量。
滚轮缩放改的是 `g_radius`（相机距离）。于是

```
base    = g_app.molR / tan(FOV_DEG/2 * π/180) * 1.55   // 刚加载时的距离
zoomPct = base / g_radius * 100
```

刚加载时 `g_radius == base` → 100%；滚轮拉近（距离变小）→ 百分比变大；拉远 → 变小。
这只是一个展示数值，不参与任何相机计算。

窄窗口处理：`W < 560` 时右侧只留 `3D` / `2D`，否则百分比和占位会把中间的文件名 / 原子数挤没；
`W < 700` 时命令行提示换成短版 `": commands  |  Esc panels"`。
（这两条阈值按计划稿 640 档预留，实际 1440 / 800 都走完整版。）

---

## 6. 今天的实际行为与临时限制（务必知道）

**能看到 / 正常工作的**

- 启动（带分子参数）后：全屏 3D 画面 + 底部 32 px 状态栏 + 30 px 命令行；没有任何面板窗口。
- 状态栏左侧 `-- NORMAL --` 蓝底白字；中间 `文件名  |  N atoms  |  M bonds`（未加载文件时 `untitled`）；
  右侧 `3D  100%  1,1`。
- 鼠标拖拽旋转、滚轮缩放、点击拾取、Space 切球棍/填充、`+/-` 电荷、拖拽文件、`Ctrl+O` 打开文件等
  既有输入逻辑仍然照旧执行（因为它们只改状态，状态照常被渲染 / 场景同步读取）。
- 背景清屏色变成主题深色 `#0D1118`。

**临时不可见（D43 起的计划内过渡，不是 bug）**

- 控制面板、周期表、能级图、轨道面板、2D 玻尔视图这些窗口 D43 不再绘制，直到 D47 把它们注册进
  `PanelSpec` 并由 Shell 统一套壳呼出；D44 启动页、D45 命令输入、D46 Output 浮层依次接上。
- 因此按 `Tab / P / L / O / C / V / A / I` 等旧快捷键仍然会改状态，但**画面上暂时看不到对应面板**
  （按 `V` 切到 2D 也不会有 2D 图形，只有状态栏右侧变成 `2D`）。
- `--version` 打印 `v0.7.0-alpha1`（预览版后缀，见 §10）；阶段 E 收口日 D49 升 `1.0.0` 并清空后缀。
- Shell 状态目前固定 Normal（`g_shell.mode = 1`），模式块只是占位；真正的模式机在 D45。

---

## 7. GUI 预期结果自查清单（无显示服务器，未自动截屏）

以下由用户启动 `./build/molecule_viewer <文件>` 后自行核对：

1. **1440×900，带文件启动**（如 `./build/molecule_viewer assets/benzene.mol`）：
   - 画面：无标题栏面板、无侧栏，分子占满窗口；
   - 底部第一行：左侧蓝底 `-- NORMAL --`（白字居中），中间 `benzene.mol  |  12 atoms  |  12 bonds`，
     右侧灰色 `3D  100%  1,1`；状态栏顶部有一条 1 px 浅边线；
   - 底部第二行：深色底，左对齐灰色提示 `: for commands  |  Esc for panels  |  h j k l rotate  |  Space model`。
2. **800×600**：两行仍贴底、高度不变；中间上下文与右侧信息不重叠；命令行提示仍为完整版（W ≥ 700）。
3. **640×480**：命令行提示变为短版 `: commands  |  Esc panels`；窗口宽 < 560 时右侧只剩 `3D`。
4. **拖拽旋转 / 滚轮缩放 / 点击原子**：旋转、缩放、选中（原子高亮 / 标签）与 D42 一样工作；
   滚轮拉近后右侧百分比 > 100%，拉远 < 100%，重新打开文件回到约 100%。
5. **按 `V`**：状态栏右侧 `3D` 变 `2D`（画面仍是 3D 视口——2D 视图 D47 才接回）；
   按 `Space` 模型切换在 3D 视口上仍然生效。
6. **背景**：未被分子覆盖处是均匀深蓝黑（`#0D1118`），没有渐变。
7. **缩放窗口**：两行始终贴底，无闪烁 / 不随窗口大小写死坐标。

---

## 8. 验证记录（本沙箱实跑）

- `cmake --build build --clean-first -j$(nproc)`：0 warning（GNU 14.2.0）。
- `ctest --test-dir build --output-on-failure`：3/3 通过（`element_data` 6457、`crystal_data` 48、`chemistry_data` 28170 checks）。
- 30 条 `--dump*` 逐字节回归（对比 D41/D42 基线 `build/regress/d41`）：30/30 一致，0 差异；`--dump-cache-stats` 退出码 0。
- `python3 ~/.cache/mv-scripts/scan_zh.py`：`TOTAL 0`（源码字符串字面量无非 ASCII）。
- `grep -rnE "^[[:space:]]*#[[:space:]]*include[[:space:]]*<glad" src/`：恰好 3 行（`shader.h`、`render/renderer.cpp`、`main.cpp`）。
- `wc -l src/main.cpp`：230 行（D27 基线 246；D49 目标 ≤ 220）。
- `./build/molecule_viewer --version`：`Molecule Viewer v0.7.0-alpha1`（预览版；D49 收口升 `1.0.0`）。
- GUI 画面无法在无显示服务器环境核对，预期结果见 §7，由用户自查。

---

## 9. 可复制的 commit 建议

代码提交（main）：

```
feat(ui): stage E day 43 theme and Vim-style shell skeleton

- add ui/theme.{h,cpp}: palette, ImGui style (square corners, 1px borders), drawModeBlock
- add ui/shell.{h,cpp}: single NoInputs full-screen shell window drawing the 32px status
  bar and 30px command line via ImDrawList (mode block, context, 3D/2D zoom right side)
- app_state.h: ShellState (fixed Normal) + default bgColor #0D1118
- main.cpp: replace old panel/2D draw calls with ui::drawShell(); apply theme at startup
- CMakeLists.txt: register theme.cpp and shell.cpp (version stays 0.6.0)
```

文档提交（main，可与代码同提交或分开）：

```
docs(devlog): day 43 principles, release notes and progress update
```

devlog 分支提交：

```
docs(day43): theme and shell skeleton principles + pending release notes
```
---

## 10. 补记（2026-12-26）：预览 tag `v0.7.0-alpha1` 与版本后缀机制

用户决定在阶段 E 第 1 天（D43）后先发一次预览 tag `v0.7.0-alpha1`（"试试水"），之后继续 D44–D49；阶段 E 收口日 D49 仍按既定版本线升 `1.0.0`。

- **CMake 不接受带后缀的 `VERSION`**：`project(MoleculeViewer VERSION 0.7.0-alpha1 ...)` 直接报
  `VERSION "0.7.0-alpha1" format invalid.`（`project(VERSION)` 只收点分整数）。因此 `project(VERSION)` 写
  `0.7.0`，同文件新增 `set(MV_VERSION_SUFFIX "-alpha1")` 与
  `set(MV_VERSION_STRING "${PROJECT_VERSION}${MV_VERSION_SUFFIX}")`；`APP_VERSION` 与 configure 摘要改用
  `MV_VERSION_STRING`。正常发布把后缀留空，收口 `1.0.0` 时清掉 `-alpha1`。
- **验证**：`./build/molecule_viewer --version` → `Molecule Viewer v0.7.0-alpha1`；重建 0 warning、ctest 3/3。
- **Release 说明匹配**：`build.yml` 的 release job 先把 tag 去掉 `v`，再截掉第一个 `-` 及之后的后缀
  （`TAG_VERSION="${TAG_VERSION%%-*}"`），所以 `v0.7.0-alpha1` 按 `version: 0.7.0` 找 `releasenotes/*.md`；
  本篇因此填 `version: 0.7.0`（D49 收口统一回填 `1.0.0` 时再改）。一篇都没匹配到会退回自动生成的 commit 清单。
- **预发布标记的限制**：`build.yml` 只把 tag 名含 `-beta` / `-rc` 的 Release 标为 prerelease；`-alpha1` 不匹配，
  Release 会以正式（Latest）状态创建，需在 GitHub Release 页面手动勾选 "Set as a pre-release"（按约束不改 `build.yml`）。
- **打 tag 顺序**：先 push `main`（含版本后缀提交）与 `origin/devlog`（含本篇），再由用户
  `git tag v0.7.0-alpha1`（main HEAD）并 `git push origin v0.7.0-alpha1`。


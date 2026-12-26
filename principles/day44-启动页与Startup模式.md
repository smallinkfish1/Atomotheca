# 第 44 天实现原理：启动页与 Startup 模式（阶段 E 第 2 天）

阶段 E（D43–D49，Vim 式 Shell）第 2 天。D43 把外壳立起来了（底部状态栏 + 命令行），
但程序启动仍默认加载 `assets/methane.mol`，没有首页。今天做**启动页**：

- 不给文件参数启动 → 进入 **Startup 模式**，画面是一页 `ATOMOTHECA` 首页（左侧 `~` 列、
  大标题、副标题、版本行、5 项菜单、底部键位提示），不加载任何分子；
- 给文件参数启动（如 `./molecule_viewer assets/benzene.mol`）→ 仍然直接进 **Normal**，
  不显示启动页，和以前一样；
- 启动页菜单可以用键盘 `j / k`、`Enter`、`1–5`、`:` 或鼠标选择并打开；
- 顺手补一个**最小 Command 态**：Normal 下按 `;`（即 `:` 键位）进 Command，`Esc` 回到原模式，
  这样启动页底部的 `:` 提示不是一句空话；真正的输入框 / 解析 / 补全留给 D45–D46。

今天**不改**任何化学 / 数据 / 渲染逻辑，也**不碰**冻结的 `input.cpp`。

---

## 1. 今天改了什么

| 文件 | 改动 | 为什么 |
|---|---|---|
| `src/ui/startup.h`（新，30 行） | `enum class StartupAction { None, PeriodicTable, Molecules, IonicCrystal, Settings, Help, Command }`；`drawStartup(ImDrawList* dl, float W, float H, int& cursor)` | 启动页只负责「画 + 收集输入」，返回一个**动作枚举**，由 Shell 决定动作落到哪；D45 命令表可以复用同一套动作 |
| `src/ui/startup.cpp`（新，290 行） | `computeLayout` / `drawStartupPage` / `drawStartup`；所有坐标由 `W / H` 推导；键盘 / 鼠标输入；设置 `WantCaptureKeyboard/Mouse` | 见 §2–§4 |
| `src/ui/molecules_panel.h/.cpp`（新，22 / 131 行） | `MoleculesPanelState { visible, scanned, samples }` + `drawMoleculesPanel`：扫 `assets/` 下的 `.mol / .pdb`（Web 用固定 10 项清单），`Selectable` 列表点击调 `scene::loadMoleculeFile(path)`，另有 `Open .mol / .pdb ...`（复用 `filedialog::openMoleculeDialog`）与 `New molecule` 占位按钮 | 启动页的 `Molecules` 菜单需要一个落点；示例列表与 Ctrl+O / 拖拽共用同一个加载入口；新建属于阶段 G |
| `src/ui/shell.cpp`（重写，208 → 319 行） | 改用 `ImGui::GetForegroundDrawList()`；`modeLabel` / `modeBlockColor` 接 `ShellMode`；`contextText` / `rightText` 在 Startup 或「从 Startup 进 Command」时显示 `Atomotheca` 与 `0,0 All`；命令行按模式显示提示 / 活跃状态消息（绿 / 红） / 琥珀色 `:`；`applyStartupAction` 过渡接线；非 Startup 时调用 `drawPeriodicTable` 与 `drawMoleculesPanel` | 见 §5–§7 |
| `src/ui/theme.h`（73 → 74 行） | 新增 `kWave = rgba(51,65,84)`（`#334154`，启动页 `~` 列） | 新颜色只加在色板一处 |
| `src/ui/periodic_table.h` | `PeriodicTableState::visible` 默认值 `true → false` | D44 起所有面板默认关闭；周期表由启动页菜单或 `P` 键打开 |
| `src/app/app_state.h`（254 → 267 行） | 新增 `enum class ShellMode : int { Startup=0, Normal=1, Command=2, Edit=3 }`；`ShellState { mode=Startup, startupIndex=0, commandReturn=Normal }`；`inline ui::MoleculesPanelState g_molecules` | 模式从 D43 的 `int mode = 1` 变成有类型的枚举；启动页光标与 Command 返回目标跨帧保存；不复制文件名 / 原子 / 视图 |
| `src/app/cli.h` / `cli.cpp` | `Options::moleculePath` 默认值改为空字符串；`--help` 文案 `defaults to assets/methane.mol when omitted` → `omitted opens the startup page (no molecule loaded)` | 「有没有给文件」用空串表达，不再用默认甲烷冒充 |
| `src/main.cpp`（230 → 239 行） | 仅当 `opt.moleculePath` 非空时 resolve / 加载 / 打印摘要，并在加载成功后设 `g_shell.mode = ShellMode::Normal`；无参数时不加载、不打印、留在 Startup | 见 §8 |
| `CMakeLists.txt` | 源列表加 `src/ui/startup.cpp`、`src/ui/molecules_panel.cpp`；`MV_VERSION_SUFFIX` 由 `-alpha1` 改 `-alpha2` | 新文件入编译；准备 `v0.7.0-alpha2` 预览 tag（§10） |

**没有改**：`src/app/input.cpp`（冻结）、`web/`、`.github/workflows/web.yml`、`build.yml`、`chemistry/` / `data/` / `render/` / `orbital/`。

---

## 2. 启动页长什么样、坐标怎么推

计划稿 `01-startup.png` 给了视觉参考，但窗口尺寸会变（1440×900、800×600、640×480），
所以启动页不写死任何像素位置，全部由 `W / H` 推导（`computeLayout`）：

| 元素 | 位置 / 尺寸 | 说明 |
|---|---|---|
| `~` 列 | `x = 44`，`y = 58 + i * 36`，字号 14，颜色 `#334154` | 行数 `clamp((H - 140) / 36, 0, 20)`，最多 20 个，矮窗口自动变少 |
| 主标题 `ATOMOTHECA` | 水平居中，`titleY = H * (compact ? 0.085 : 0.14)`，字号 `clamp(H * 0.115, 48, 104)`（compact 时再压到 ≤ 44） | 字距 = `0.13em`（`titleSize * 0.13`）；文字太宽时（> `W - 80`）按比例缩到装得下，最小 30 |
| 细分隔线 | `y = titleY + titleSize + gap`，半宽 `clamp(W * 0.16, 110, 260)` | 颜色 `kBorder` |
| 副标题 | `ATOMIC STRUCTURE & MOLECULE VIEWER`，字号 `clamp(H * 0.021, 10, 14)`，字距 `0.26em` | |
| 版本行 | `v<APP_VERSION>  |  MIT License  |  C++17 / OpenGL 3.3 / Dear ImGui`，字号 `clamp(H * 0.016, 9, 12)` | `APP_VERSION` 来自 CMake（当前 `0.7.0-alpha2`）；未定义时兜底 `"dev"` |
| 菜单 | 宽 `min(660, max(200, W - 80))` 水平居中；行高 46（`compact` 时 38） | `compact = H < 560 || W < 760` |
| 菜单列 | 箭头 28 px + 名称列 232 px + 命令列 112 px + 描述列 | `W < 900` 隐藏描述列；菜单太窄时按剩余宽度缩名称列（≥ 96） |
| 底部键位提示 | 居中，`hintY = H - 32 - 30 - 22` | `j / k  move   |   Enter  open   |   :  command   |   :q quit` |

**选中行**：整行填 `kSelectedBg`（`#17343A` 系）+ 左侧 3 px 青色竖条 + 箭头列画 `>`；
名称文字用亮色 `kText`，未选中的名称用 `kSubText`，命令列始终青色提示可输入的命令名。

五个菜单项与命令名：

| # | 名称 | 命令 | 描述（`W ≥ 900` 才显示） |
|---|---|---|---|
| 1 | Periodic table | `:table` | 18 groups \| 118 elements \| ions |
| 2 | Molecules | `:mol` | open .mol / .pdb \| browse examples |
| 3 | Ionic crystals | `:crystal` | NaCl \| unit cells \| lattice |
| 4 | Settings | `:set` | theme \| display \| lighting |
| 5 | Help | `:help` | keys \| commands \| about |

**带字距的文字怎么画**：ImGui 的 `AddText` 没有 letter-spacing 参数，所以 `startup.cpp` 里
自己写了一个小循环：逐字符取 `ImFont::CalcTextSizeA(size, ..., p, p+1)` 得到单字宽，
每画一个字前加上 `tracking`。宽度先用同样的方法累加（`trackedWidth`）来居中；
最后不加尾字距，否则视觉中心会偏左。ASCII 文案逐字节遍历即可（UI 约定全 ASCII，D26）。

**版本文案里的 `|`**：视觉稿用的是 Unicode 中点 `·`，但 ImGui 内置字体只有 ASCII 字形（D10 / D26），
所以全篇用 ASCII `|` 代替，和 D43 状态栏一致。

---

## 3. 启动页怎么收输入、怎么不打扰旧交互

`drawStartup` 每帧做四件事：

1. **挡输入**：先设 `io.WantCaptureKeyboard = true; io.WantCaptureMouse = true;`。
   为什么必须这样做？旧的 `src/app/input.cpp`（已冻结）直接读 GLFW 按键 / 鼠标：
   `P` 切周期表、`V` 切 2D、`I` 切晶体、`Esc` 在没有选中时**直接关窗口**、
   按住左键会拖相机。如果启动页不管，用户在首页按一下 `Esc` 程序就退了，点菜单还会顺便转视角。
   `WantCapture*` 是 ImGui 暴露给调用方的「被 UI 吃掉」标志，约定俗成的输入分发都先看它——
   所以只要启动页每帧把它置 `true`，旧快捷键和相机拖拽就被静默忽略，完全不用改 `input.cpp`。
2. **算布局**：`computeLayout(W, H, ImGui::GetFont())`。
3. **收输入**：
   - `j` / `k`：光标下 / 上移一项（循环回绕，`(i ± 1 + 5) % 5`）；
   - `Enter` 或小键盘 `Enter`：激活当前项；
   - 数字键 `1`–`5`：直接跳到该项并激活（`static_cast<ImGuiKey>(ImGuiKey_1 + i)`，枚举连续）；
   - `;`（即 `:` 所在键位 `ImGuiKey_Semicolon`）：返回 `StartupAction::Command`；
   - 鼠标悬停：指针在菜单矩形内时算出 `hovered`，但**只有 `io.MouseDelta != 0` 时才改光标**——
     否则鼠标停在某个菜单项上不动时，键盘按 `j / k` 会每帧被停住的鼠标拉回同一项；
   - 左键点击菜单项：光标跳到该项并激活。
   
   注意优先级：`:` 优先于激活（`if Semicolon ... else if activate ...`），
   避免同一帧里既按 `:` 又触发菜单项动作。
4. **画**：`drawStartupPage(dl, L, W, H, cursor, ...)` 只读状态不改状态。

`StartupAction::None` 表示这一帧没有动作；其他值由 `shell.cpp` 的 `applyStartupAction` 消费。

---

## 4. 启动页菜单动作的临时落点（D44 过渡接线）

D45 才会有真正的命令表与 `app::Mode` 状态机，所以今天的 `applyStartupAction` 是一段明确的临时接线：

| 动作 | 做了什么 | 结果 |
|---|---|---|
| `PeriodicTable` | `g_periodic.visible = true`；`g_shell.mode = Normal` | 旧周期表独立窗口打开（D47 再套壳） |
| `Molecules` | `g_molecules.visible = true`；`g_shell.mode = Normal` | 新的 Molecules 浮层打开 |
| `IonicCrystal` | 晶体库为空则红字状态 `Crystal database is not loaded`；否则 `setIonicVisible(true)` + 绿字 `Ionic crystal view enabled` + 进 Normal | 3D 场景直接显示离子晶体（和旧 `I` 键同一个入口 `setIonicVisible`，与 3D 原子模型互斥） |
| `Settings` | 状态消息 `Settings panel is not available yet` | 留在启动页；D48 做 `:set` |
| `Help` | 状态消息 `Help panel is not available yet` | 留在启动页；D48 做 `:help` |
| `Command` | `g_shell.commandReturn = Startup`；`g_shell.mode = Command` | 从首页进入 Command，Esc 回启动页 |

**为什么 `Settings / Help` 给状态消息而不是静默无反应**：界面上的行必须都「点得动」，
哪怕功能还没做，也要给一句英文明确说明是「还没做」，而不是像坏掉的按钮。
这与 Molecules 面板里的 `New molecule` 按钮（提示 `New molecule is planned for stage G`）是同一个做法。

**Molecules 面板细节**：

- 首次打开时扫一次 `assets/`（`pathutil::resolveResource("assets")`），收 `.mol / .pdb`，
  按**文件名**排序（不按完整路径：同目录下按 basename 稳定，跨目录也不受前缀影响）；
  `state.scanned` 保证只扫一次，不会每帧遍历目录（readdir 有系统开销）；
- 列表项是 `ImGui::Selectable(name.c_str(), current)`，当前打开的文件（按 `scene::baseName(g_app.filePath)` 比对）
  显示为选中态；点击直接调 `scene::loadMoleculeFile(path)`——和 Ctrl+O、拖拽是同一个入口，
  所以相机适配、选中清理、状态栏文件名更新都只有一份实现；
- `Open .mol / .pdb ...` 走 `filedialog::openMoleculeDialog`，取消且无错误时什么都不做，有错误则红字显示；
- Web（`__EMSCRIPTEN__`）没有系统文件对话框，列表固定为预加载的 10 个示例路径，且不显示 `Open ...` 按钮；
- `New molecule` 提示 `New molecule is planned for stage G`（阶段 G 的分子编辑器）。

---

## 5. 模式状态：从 D43 的 `int` 到 `ShellMode`

D43 只有 `int mode = 1` 占位。今天新增：

```cpp
enum class ShellMode : int
{
    Startup = 0,
    Normal  = 1,
    Command = 2,
    Edit    = 3
};

struct ShellState
{
    ShellMode mode          = ShellMode::Startup;  // 无文件参数启动默认 Startup
    int       startupIndex  = 0;                   // 启动页光标 0..4
    ShellMode commandReturn = ShellMode::Normal;   // 最小 Command 态的返回目标
};
```

- 枚举带 `: int` 是为了显式底层类型（模式块 / 后续存档 / 调试打印都按数字走）；
- `startupIndex` 跨帧保存，所以 `j / k` 移动、鼠标悬停都持有在同一个地方，不在 `startup.cpp` 里开 `static`；
- `commandReturn` 目前只区分 `Normal` / `Startup` 两种情况，D45 的状态机统一处理 `Esc` 优先级后会替换。

**今天的最小 Command 态**（`shell.cpp`）：

- `Normal` 下按 `ImGuiKey_Semicolon` → `commandReturn = Normal`、`mode = Command`；
- `Command` 下按 `Esc` → `mode = commandReturn`；
- `Command` 每帧设 `WantCaptureKeyboard = true`，挡住旧快捷键（特别是 `Esc` 原本会关窗口）；
- **没有输入框、没有解析**：命令行在 Command 态只显示一个琥珀色 `:`，等待 D45 把输入行接上。
  这部分在已知限制里写明。

**状态栏在 Startup 下的显示**：

- 左侧模式块 `-- STARTUP --`（底色用主题的 `kModeStartup`）；
- 中间上下文 `Atomotheca`；
- 右侧 `0,0 All`；
- 从启动页按 `:` 进 Command 时仍按「类启动页」显示（`mode == Command && commandReturn == Startup`），
  这样不会突然冒出 `untitled  |  0 atoms  |  0 bonds` 和 `3D  100%`。

**命令行在 Startup 下的显示**：`g_app.statusMsg` 还在有效期（`glfwGetTime() < g_app.statusTime`）时
优先显示状态消息（成功绿 / 失败红，`fitText` 截断到窗口宽），否则显示灰色提示
`: Type a command and press Enter`；Normal 仍显示 D43 的两档提示；Command 显示琥珀色 `:`。

---

## 6. 为什么底部两行改用前景 DrawList

D43 用壳窗口自己的 `GetWindowDrawList()` 画底部两行。到 D44，画面上出现了**独立 ImGui 窗口**：
旧的周期表窗口（`ImGui::Begin("Periodic table", ...)`）和新的 Molecules 浮层。
独立窗口在壳窗口**之后**提交绘制，会盖在壳窗口的 DrawList 上——把面板拖到底部，状态栏和命令行就被压住了。

解决方式：`shell.cpp` 改用 `ImGui::GetForegroundDrawList()`。前景 DrawList 由 ImGui 在
所有普通窗口绘制完之后最后提交，天然压住任何面板窗口，不需要给每个面板改 `Begin / End`
或手动抬 `ImGuiWindowFlags_NoBringToFrontOnFocus`。全屏壳窗口仍然保留（仍带 `NoInputs`），
它负责维持「唯一全屏壳窗口 + 主题样式」的结构约定，只是绘制目标换成了前景列表。

启动页也画在前景 DrawList 上：首页覆盖全屏，同样不能被浮动面板压住（D44 阶段面板默认关闭，
但即使用户按了 `P` 把它们呼出来，切换回启动页逻辑上也不会出现——当前没有回到 Startup 的命令，
`:startup` 属 D45——这里先保证结构上正确）。

---

## 7. 启动页与 3D 场景 / 旧面板的绘制关系

`drawShell()` 的每帧顺序：

```
drawShell()
 ├─ 唯一全屏 NoInputs 壳窗口 Begin("##atomotheca-shell")
 ├─ dl = GetForegroundDrawList()
 ├─ Command/Esc 与 Normal `;` 的最小处理
 ├─ if mode == Startup: drawStartup(dl, W, H, startupIndex) → applyStartupAction(action)
 ├─ drawStatusBar(dl, W, H, textH, mode)
 ├─ drawCommandLine(dl, W, H, textH, mode)
 └─ if mode != Startup:
        drawPeriodicTable(...)      // 旧独立窗口
        drawMoleculesPanel(g_molecules)  // 新浮层
```

- **Startup 期间**：3D 场景每帧仍被渲染层画（清屏色 `#0D1118` + 空场景，因为没有加载分子），
  启动页的文字与菜单直接叠加在视口上——未加载分子时视口就是纯深色背景，视觉上等价于一页实底首页；
  面板窗口不会画出来（`mode != Startup` 才画）。
- **Normal 期间**：3D 视口 + 底部两行 + 用户主动打开的面板。周期表和 Molecules 已经接回；
  控制面板 / 能级图 / 轨道面板 / 电子云 / 2D 视图仍由旧的 `input.cpp` 快捷键改状态但**不绘制**，
  等 D47 面板注册表统一套壳时接回。
- **Molecules 面板加载文件**：`scene::loadMoleculeFile` 会清选中、适配相机、更新 `g_app.fileName`，
  底部状态栏中间上下文自动从 `Atomotheca` 变成 `benzene.mol  |  12 atoms  |  12 bonds`
  （从 Configure 进入 Normal 后上下文文本读的是 `g_app`，不再走 `startupLike` 分支）。

---

## 8. 无参数 / 带文件参数两条启动路径

```cpp
// cli.h:  Options::moleculePath 默认空
std::string molPath;
if (!opt.moleculePath.empty())          // 只有显式给了文件才 resolve
{
    molPath = pathutil::resolveResource(opt.moleculePath);
    if (molPath.empty()) { ... 报错 return -1; }
}

// ... 建窗口 / initImGui / applyTheme ...

if (!molPath.empty())
{
    if (!scene::loadMoleculeFile(molPath)) { ... }
    scene::printMoleculeSummary();
    g_shell.mode = ShellMode::Normal;
}
```

- **不带参数**：`Options::moleculePath` 为空 → 不解析资源路径、不加载任何文件、不打印 summary
  → `g_shell.mode` 保持默认的 `Startup` → 首页；
- **带文件参数**：加载成功才切 `Normal`；加载失败和以前一样打印错误后退出（`return -1`），
  不会退化成进启动页糊弄用户；
- `--dump*` / `--version` / `--help` 等打印完就退出的分支在更早处已经返回，不受影响；
- **Web 分支（冻结，未改）**：`__EMSCRIPTEN__` 下 `cli::Options` 默认构造同样是空
  `moleculePath` → 网页版加载后也会进 Startup（预加载示例可从 Molecules 面板里点）。
  本次未验证 Web 构建（Web 改动冻结），行为变化在已知限制里注明。

**帮助文案**同步改了：`[molecule file] .mol (V2000) or .pdb` 下面一行从
`defaults to assets/methane.mol when omitted` 改为 `omitted opens the startup page (no molecule loaded)`，
`--version` 和 `--help` 都带版本号 `v0.7.0-alpha2`。

---

## 9. 今天的实际行为与已知限制

**能看到 / 正常工作的**

- **无参数启动**：显示启动页（`~` 列、`ATOMOTHECA`、副标题、版本行 `v0.7.0-alpha2 | MIT License | C++17 / OpenGL 3.3 / Dear ImGui`、
  5 项菜单、底部键位提示）；底部状态栏 `-- STARTUP --`、`Atomotheca`、`0,0 All`；命令行
  `: Type a command and press Enter`。
- `j / k` 移动菜单光标（首尾循环）；`Enter` / 小键盘 `Enter` 激活；`1`–`5` 直接打开对应项；
  鼠标悬停移动光标（需真的移动鼠标），左键点击打开；`.`/`;`（`:` 键位）从首页进入 Command（Esc 回首页）。
- 菜单 `Periodic table`：打开周期表窗口并进入 Normal；`Molecules`：打开 Molecules 浮层并进入 Normal；
  `Ionic crystals`：切到 NaCl 晶体视图并进入 Normal（库未加载则红字提示并留在首页）；
  `Settings` / `Help`：底部命令行显示 `... not available yet` 状态消息，留在首页。
- 带文件参数启动（如 `./build/molecule_viewer assets/benzene.mol`）：直接 Normal，不显示启动页，
  与 D43 相同（3D 分子 + 底部两行）。
- 启动页期间按旧快捷键（`P` / `L` / `O` / `C` / `V` / `A` / `I` / `Space` / `Esc`）**不会**生效、不会关窗口、
  不会旋转相机（被 `WantCapture*` 挡住）。
- Normal 下按 `;`（`:` 键位）进 Command（命令行显示琥珀色 `:`），按 `Esc` 回 Normal；
  Command 下旧快捷键被挡住，`Esc` 不会关窗口。
- Molecules 面板点击示例文件名立即加载分子（状态栏上下文随之更新）；
  桌面版 `Open .mol / .pdb ...` 打开系统文件对话框；`New molecule` 显示
  `New molecule is planned for stage G`。
- 窗口缩放（1440×900 / 800×600 / 640×480）：启动页不溢出，`W < 900` 隐藏描述列，
  `W < 760` 或 `H < 560` 进入 compact（菜单行高 38、标题更小、标题区更靠上）。

**已知限制（计划内）**

- **Command 态没有输入框与解析**：按 `:` 后只能看到琥珀色 `:` 和 `Esc` 返回；键入字符 / 命令 / 补全 / 历史 /
  `:q` 退出都在 D45–D46。`Molecules` 的命令名 `:mol`、HOME 里的 `:q quit` 提示是下一阶段的接口预告。
- **`Settings` / `Help` 只是状态提示**，对应面板 D48 上线。
- **`PeriodicTable` 仍是旧独立 ImGui 窗口**（标题栏 / 关闭按钮是 ImGui 默认样式），D47 面板注册表统一套壳；
  周期表默认 `visible = false`，由启动页菜单或 `P` 键打开。
- 控制面板 / 能级图 / 轨道面板 / 电子云 / 2D 视图仍未绘制（D47 接回）。
- 启动页没有从 Normal 回到 Startup 的命令（`:startup` 属 D45）；也没有真正「退出」入口
  （`:q` 属 D45）。
- Web 分支未构建验证；Web 下无参数也会进 Startup，示例来自预加载 10 项。
- 没有显示服务器，GUI 画面未自动截屏；预期结果见 §10，由用户自查。

---

## 10. GUI 预期结果自查清单（无显示服务器，未自动截屏）

以下由用户启动程序后自行核对：

**A. 无参数启动**（`./build/molecule_viewer`，建议先 `cd` 到项目根目录或 `build/` 均可，资源三级回退）

1. 1440×900：
   - 左侧一列 `~`（约 20 行，颜色偏暗的灰蓝），从标题左上方开始向下排；
   - 中央上方 `ATOMOTHECA`（大号、字距明显、白色）、一条细横线、副标题
     `ATOMIC STRUCTURE & MOLECULE VIEWER`、版本行
     `v0.7.0-alpha2  |  MIT License  |  C++17 / OpenGL 3.3 / Dear ImGui`（小号灰字）；
   - 其下 5 行菜单居中（宽约 660 px 的隐形列）：第一行 `>` 青色箭头 + 青色竖条 + 淡青色底，
     名称 `Periodic table` 亮色，命令列 `:table` 青色，描述列 `18 groups | 118 elements | ions` 灰字；
     其余四行无底色、名称灰字；
   - 底部两行上方居中一行提示：`j / k  move   |   Enter  open   |   :  command   |   :q quit`；
   - 状态栏：左端深青色块 `-- STARTUP --`，中间 `Atomotheca`，右侧 `0,0 All`；
   - 命令行：灰色 `: Type a command and press Enter`。
2. 按 `j` / `k`：亮色选中行在 5 项间上下移动、首尾循环；按 `k` 从第 1 项跳到第 5 项；
3. 按 `2` 或选中 `Molecules` 按 `Enter`：进入 Normal，左上角出现 `Molecules` 浮层，列出
   `benzene.mol` / `benzene.pdb` / … 10 个示例；状态栏模式块变成 `-- NORMAL --`；
   点击 `water.mol`：3D 视口显示水分子，状态栏中间变成 `water.mol  |  3 atoms  |  2 bonds`，右侧 `3D  100%  1,1`；
   点击 `New molecule`：命令行显示 `New molecule is planned for stage G`；
4. 重新无参数启动，按 `1` 或选 `Periodic table` + `Enter`：周期表窗口出现并进入 Normal；
5. 重新无参数启动，选中 `Ionic crystals` 按 `Enter`：3D 视口显示 NaCl 晶体（需已加载晶体库），
   命令行显示 `Ionic crystal view enabled`，进入 Normal；
6. 重新无参数启动，选 `Settings` / `Help`：命令行显示 `Settings panel is not available yet` /
   `Help panel is not available yet`，仍在启动页；
7. 启动页按 `Esc`、`P`、`V`、`Space`、鼠标拖拽、滚轮：画面不变、窗口不关闭、相机不转；
8. 鼠标在菜单上移动：高亮行跟随指针；停住鼠标按 `j / k`：高亮行按键盘走、不被停住的指针拉回；
9. 启动页按 `;`（即 `:` 键）：状态栏变 `-- COMMAND --`、中间仍 `Atomotheca`、右侧 `0,0 All`、
   命令行显示琥珀色 `:`；按 `Esc` 回到 `-- STARTUP --` 首页。

**B. 带文件参数启动**（`./build/molecule_viewer assets/benzene.mol`）

10. 直接显示 3D 分子与 Normal 底部两行，**不显示**启动页；状态栏中间 `benzene.mol  |  12 atoms  |  12 bonds`，
    右侧 `3D  100%  1,1`（与 D43 一致）；
11. 按 `;`（`:`）：命令行变 `:`、模式块 `-- COMMAND --`、中间仍是文件名上下文；
    按 `Esc` 回到 `-- NORMAL --`，窗口**不会**关闭；
12. 按 `P`：周期表（默认关闭）打开/关闭；按 `Tab` / `V` 等旧键：状态改变但对应旧面板不绘制（D47 接回）。

**C. 尺寸**

13. 800×600：不进入 compact（`H=600 ≥ 560` 且 `W=800 ≥ 760`），菜单行高 46；
    但 `W < 900` 隐藏描述列，菜单只剩名称 + 命令两列，布局仍不溢出。
14. 640×480：compact 生效（W < 760 且 H < 560），标题缩小、菜单行高 38、隐藏描述列，
    菜单与底部提示不重叠；底栏窄屏逻辑同 D43（W < 560 时右侧仅 `3D`）。
15. 缩放到 1440×900 以外的窗口尺寸：所有元素随 W/H 重新排版，不出现越界 / 重叠。

---

## 11. 验证记录（本沙箱实跑）

- 构建（GNU 14.2.0，`cmake --build build -j2`）：0 warning。
- `ctest --test-dir build --output-on-failure`：3/3 通过（`element_data` 6457、`crystal_data` 48、`chemistry_data` 28170 checks）。
- 30 条 `--dump*` 逐字节回归（对比 D41/D42 基线 `build/regress/d41`）：30/30 一致，0 差异；
  `--dump-cache-stats` 退出码 0，输出 `pointers: stable` / `results : all valid`。
- `python3 ~/.cache/mv-scripts/scan_zh.py`：`TOTAL 0`（源码字符串字面量无非 ASCII）。
- `grep -rnE "^[[:space:]]*#[[:space:]]*include[[:space:]]*<glad" src/`：恰好 3 行。
- `wc -l src/main.cpp`：239 行（D27 基线 246；D49 目标 ≤ 220）。
- `./build/molecule_viewer --version`：`Molecule Viewer v0.7.0-alpha2`。
- `./build/molecule_viewer --help` 第 3 行起文件名说明为 `omitted opens the startup page (no molecule loaded)`。
- GUI 画面无法在无显示服务器环境核对，预期结果见 §10，由用户自查。

---

## 12. 可复制的 commit 建议

代码提交（main）：

```
feat(ui): stage E day 44 startup page and Startup mode

- add ui/startup.{h,cpp}: responsive startup page (~ column, tracked title, 5-item menu,
  key hints); j/k, Enter, 1-5, semicolon and hover/click; sets WantCaptureKeyboard/Mouse
  to shield legacy shortcuts (input.cpp untouched)
- add ui/molecules_panel.{h,cpp}: sample .mol/.pdb list (Web: fixed 10), open dialog,
  New molecule placeholder; reuses scene::loadMoleculeFile
- shell.cpp: draw on foreground draw list (bottom bars always above panels); ShellMode
  wiring; minimal Command state (`;` enters, Esc returns); Startup contexts/status texts;
  applyStartupAction routes menu to periodic table / molecules / ionic crystal / placeholders
- app_state.h: ShellMode enum, ShellState{mode=Startup, startupIndex, commandReturn}, g_molecules
- theme.h: kWave #334154; periodic_table.h: default visible=false
- cli.h/cli.cpp: moleculePath default empty; help text updated
- main.cpp: no file arg stays in Startup; with file arg loads then sets Normal
- CMakeLists.txt: add startup.cpp / molecules_panel.cpp; MV_VERSION_SUFFIX "-alpha2"
```

文档提交（main，可与代码同提交或分开）：

```
docs(devlog): day 44 startup page principles, release notes and progress update
```

devlog 分支提交：

```
docs(day44): startup page and Startup mode principles + 0.7.0 release notes
```

---

## 13. 预览 tag 节奏：`-alpha2`、`-beta` / `-rc` 与 `v0.7.0` / `v1.0.0`

用户会在 D44 后打 `v0.7.0-alpha2`（本文件写完、push 后由用户打 tag）。

- 与 `-alpha1` 一样，`project(VERSION)` 保持 `0.7.0`，同文件 `MV_VERSION_SUFFIX` 改为 `"-alpha2"`，
  `--version` 与启动页版本行均为 `v0.7.0-alpha2`；
- CI 匹配发布说明时把 tag 截掉后缀按 `0.7.0` 找 `releasenotes/*.md`；
  D43 篇与 D44 篇都填 `version: 0.7.0`，所以 `v0.7.0-alpha2` 的 Release 正文由
  D43（主题与 Shell 骨架）+ D44（启动页与 Startup）两节拼成（`v0.7.0-alpha1` 时 D44 尚不存在，只含 D43）。
- `build.yml` 只把 tag 名含 `-beta` / `-rc` 的 Release 自动标为 prerelease，`-alpha*` 仍需在 GitHub
  Release 页面手动勾选 "Set as a pre-release"（按约束不改 `build.yml`）。
- D45–D49 仍是阶段 E 收口前的开发日；D49 收口日把 D43–D49 全部 `releasenotes` 的 `version`
  统一回填 `1.0.0`，并清理 `MV_VERSION_SUFFIX`（空串），打 `v1.0.0`（UI 完成即 1.0.0）。
- 阶段 E 内部如果要提前发预览，建议节奏（详见交付回复）：
  - D45（命令输入 / 第一批命令）后：`v0.7.0-alpha3`；
  - D48（Vim 键位、Help、`:set`、响应式都齐）后：`v0.7.0-beta1` 或 `v0.7.0-rc1`；
  - D49 收口：`v0.7.0`（如想先验证再正式，可先 `v0.7.0-rc1` 再打 `v0.7.0`）或直接 `v1.0.0`。

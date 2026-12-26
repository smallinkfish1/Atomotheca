# 第 45 天实现原理：模式状态机、命令解析与命令表（阶段 E 第 3 天）

阶段 E（D43–D49，Vim 式 Shell）第 3 天。D43 立起外壳，D44 做了启动页和「最小 Command 态」
（按 `:` 只能看到一个琥珀色冒号，不能输入）。今天把**命令行真正接通**：

- 按 `;`（`:` 键位）进入 Command，底部命令行动手输入，`Enter` 执行；
- 一条命令经过「解析 → 查表 → 处理器校验 → 动作列表 → UI 执行」四步，**命令表只有一份**；
- 第一批 **27 条命令** 可用：打开 / 重载文件、回启动页、退出、查询版本、开关面板、
  切换视图 / 模型 / 标签 / 旋转、改电荷、选元素、打开周期表 / 能级图 / 轨道 / 电子云 / 晶体 / Molecules；
- Command 输入支持 **Tab 补全命令名**（多候选弹窗循环）、**Up/Down 历史**（最近 100 条）、
  `Ctrl+U` 清空、`Ctrl+W` 删词、`Backspace` 连删、`Esc` 逐层退出；
- `Esc` 优先级集中到纯函数 `app::decideEsc`，**Normal 下 Esc 不再退出程序**（清选中 → 关最上层
  面板 → 打开选择器占位；退出改用 `:q` / `:qa`）；
- 旧面板开始由 Shell 接回绘制：控制面板、周期表、能级图、2D 玻尔视图、Molecules（其余等 D47 套壳）；
- 启动页 5 项菜单改为**复用命令表**执行，和 `:table` / `:settings` 等共用同一套动作与错误消息。

今天**不改**任何化学 / 数据 / 渲染逻辑，也**不碰**冻结的 `src/app/input.cpp`（靠
`WantCaptureKeyboard` 接管按键路由）。

---

## 1. 今天改了什么

| 文件 | 改动 | 为什么 |
|---|---|---|
| `src/app/mode.h`（新，60 行） | `enum class Mode { Startup=0, Normal=1, Command=2, Edit=3 }`；`enum class EscAction { None, CloseCompletion, CancelCommand, CloseOverlay, ClosePanel, ClearSelection, ExitEdit, OpenSwitcher }`；`struct EscContext { mode, completionOpen, overlayOpen, panelOpen, hasSelection }`；`decideEsc(ctx)`、`modeName(mode)` 声明 | 模式与 Esc 判定是纯逻辑，不 include ImGui / GLFW / GL / glm，可在无窗口测试里逐条断言（§2） |
| `src/app/mode.cpp`（新，49 行） | `decideEsc` 7 级优先级；`modeName` 返回 `"Startup"` / `"Normal"` / `"Command"` / `"Edit"` | 把「按 Esc 之后做什么」从按键回调的 if/else 迷宫里抽成一个可读的决策表（§2） |
| `src/app/command.h`（新，122 行） | `CommandCategory`（File / Panel / Dump / Set / Edit / Crystal）、`Stage`（Now / Edit / Crystal）、`ActionKind`（OpenFile / OpenDialog / Reload / GoStartup / Quit / OpenPanel / CloseTop / CloseOthers / ShowSwitcher / SetCharge / SelectElement / SetView / SetModel / SetLabels / SetRotate / SetOrbital / SetCloud / SetCrystal / SetOption / Output …）、`CommandAction`、`CommandResult { ok, message, output, action }`、`CommandSpec { name, abbrev, args, desc, category, stage, handler }`、`CommandRegistry::{specs, execute, complete, helpText}` | 命令层的公共接口：解析 / 表 / 补全 / 帮助文本全走一个类；`commands` 不 include ImGui / GLFW / glad / glm |
| `src/app/command.cpp`（新，352 行） | `parseLine`（去前导 `:`、末尾 `!`、空白分割、双引号含空格与 `\"` / `\\`、未闭合引号报错）；`resolveCommand`（完整名 → 显式缩写 → 唯一前缀；多命中报歧义并列出候选）；`execute` 中 `!` 时 `e` 等价 `reload`，其余 `!` 先接受并忽略；`complete` 只补命令名（保留尾随空格，进入参数位就返回空）；`helpText` 按分类由表生成、带 topic 给单条详情 | 解析与查表是纯函数；新增命令只改表，不改解析器（§3–§4） |
| `src/app/command_table.cpp`（新，445 行） | **唯一命令表** `kSpecs`（27 条 `CommandSpec`）+ 各 `handleXxx` 处理器；处理器只校验参数个数 / 格式 / 数据层存在性，返回 `CommandAction`，不碰 UI / 全局状态 | 命令表 = 唯一事实来源：执行、补全、帮助、测试都读同一张表；副作用留给 `ui/shell_actions`（§4–§5） |
| `src/ui/command_line.h`（新，51 行） | `struct CommandLineState { buffer, history, historyPos, draft, candidates, candidateIndex, candidateStart }`；`enum class CommandLineEvent { None, Submit, Cancel }`；`resetCommandLine`、`pushCommandHistory`、`handleCommandLineInput(st, edited)`、`drawCommandInput(dl, W, H, textH, st)` | 输入缓冲 / 历史 / 补全 / 弹窗从 Shell 拆出，一份状态跨帧（§6） |
| `src/ui/command_line.cpp`（新，326 行） | 键位处理（Esc、Enter / 小键盘 Enter、Tab / Shift+Tab、Up/Down、Ctrl+U、Ctrl+W、Backspace 连删、可打印字符）；从 `io.InputQueueCharacters` 读字符并清空队列；绘制 `:` + 输入文本（过长只显尾部）+ 闪烁块光标 + 最多 8 行候选弹窗 | 不借助 ImGui `InputText`，不改冻结的 `input.cpp`；输入状态和绘制全在这个模块（§6） |
| `src/ui/shell_actions.h`（新，39 行） | `namespace ui::shell_actions`：`openPanel / togglePanel / notifyPanelOpened / notifyPanelClosed / syncPanelOrder / anyPanelOpen / closeTopPanel / closeOtherPanels`；`applyCommandAction(action, nextMode, message)` | 把 `CommandAction` 落成真实副作用（加载文件、开面板、改电荷、切视图）的唯一位置；和 `CommandAction` 一一对应（§5） |
| `src/ui/shell_actions.cpp`（新，417 行） | 各 `ActionKind` 的执行（见 §5 表）；旧面板可见性映射（`control→g_ui.showPanel`、`periodic→g_periodic.visible`、`levels→g_energy.visible`、`molecules→g_molecules.visible`）；`panelOrder` 临时栈的维护；`OpenFile` 走 `pathutil::resolveResource` + `scene::loadMoleculeFile`；`Quit` 调 `glfwSetWindowShouldClose`（Web 忽略）；`OpenDialog` 桌面弹对话框、Web 报错；`SetCharge` 生成 `X charge +n (Z p, E e-)` / `X neutral (Z p, E e-)` 回显 | 全部副作用集中，命令层可以完全无窗口测试；D47 面板注册表上线后这组面板函数会被替换（§5） |
| `src/ui/shell.h/.cpp`（24 / 508 行，重写） | `drawShell(const orbital::CloudStats&)`；`modeLabel` / `modeBlockColor` 改吃 `app::Mode`；`drawStatusBar` 的 `Startup` / 从 Startup 进 Command 仍显示 `Atomotheca` / `0,0 All`；`drawCommandRow` 状态消息优先 → Startup 提示 → Command 调 `drawCommandInput` → Normal 提示；`executeCommandLine(line, returnMode)`；`applyStartupAction` 改为调命令表；`handleEscNormal`（读 `decideEsc`）；`handleNormalKeys`（接管旧快捷键：`;`、Space、Tab、P、L、O、C、V、A、I、N、E、`=`/`+`、`-`）；`handleCommandMode`；`drawShell` 中接回旧面板绘制 | Shell 只做「模式转发 + 底部两行 + 面板调用」；状态机在 `app/mode`、命令在 `app/command`、输入在 `ui/command_line`、副作用在 `ui/shell_actions`（§7） |
| `src/app/app_state.h`（254 → 269 行） | `using ShellMode = app::Mode;`；`ShellState` 增 `ui::CommandLineState commandLine;` 与 `std::vector<std::string> panelOrder;`；include `app/mode.h`、`ui/command_line.h` | D44 的 `enum ShellMode` 并入 `app::Mode`，旧写法 `ShellMode::Startup` 作为别名继续编译；`panelOrder` 是 D47 前的临时栈（§5） |
| `src/main.cpp`（239 行） | `ui::drawShell()` → `ui::drawShell(render::cloudStats());` | 控制面板仍需要云统计参数（D44 前从控制面板读）；Shell 承接面板绘制后由渲染层传进来 |
| `CMakeLists.txt` | 版本后缀 `-alpha2` → `"-alpha3"`；app 层加 `mode.cpp`、`command.cpp`、`command_table.cpp`；ui 层加 `command_line.cpp`、`shell_actions.cpp` | 新文件入编译；准备 `v0.7.0-alpha3` 预览 tag（§13） |
| `tests/CMakeLists.txt` | 新增 `test_command`（`test_command.cpp` + `command.cpp` + `command_table.cpp` + `mode.cpp` + `orbital/shape.cpp` + `orbital/cloud.cpp`，链 `mv_data`，定义 `MV_SOURCE_DIR` / `APP_VERSION`）与 `test_mode`（`test_mode.cpp` + `mode.cpp`）；`add_test(NAME command ...)`、`add_test(NAME mode ...)` | 命令表 / 解析 / 补全 / 帮助文本与 Esc 优先级全部单测，不链 ImGui / GLFW / glad（§8） |
| `tests/test_mode.cpp`（新，104 行） | 18 条断言：7 级 Esc 优先级（含 Command 补全优先、浮层 > 面板 > 选中、Edit 在选中之后、Normal 开选择器、Startup 无操作）、`modeName`、枚举值 0..3 | 把 §4.5 优先级写成可回归的测试 |
| `tests/test_command.cpp`（新，451 行） | 675 条断言：表完整性（name / handler / desc 非空、name 唯一）、解析（冒号 / 空白 / 大小写 / 唯一前缀 / 显式缩写 / 歧义 / 未知 / `!` / 双引号 / 未闭合引号 / 参数过多）、每个命令的动作与错误消息、补全（前缀 / 缩写 / 尾随空格 / 空输入）、`helpText()` 与单条详情 | 命令层可无窗口测试；新命令/新错误消息改动先在这里红再修（§8） |

**没有改**：`src/app/input.cpp`（冻结）、`web/`、`.github/workflows/web.yml`、`build.yml`、`chemistry/` / `data/` / `render/` / `orbital/`（只调用 `parseShapeKind` / `parseOrbitalSpec` / `shapeName` / `cloudLabel`）。

---

## 2. 模式状态机与 Esc 优先级：为什么写成纯函数

阶段 E 只有四种模式：

```cpp
enum class Mode : int
{
    Startup = 0,   // 启动页（无文件参数启动 / :startup）
    Normal  = 1,   // 3D 视口 + 底部两行
    Command = 2,   // 底部命令行输入
    Edit    = 3    // 阶段 G 的分子编辑器（今天只保留枚举值）
};
```

浮层（Output、Panels & Views 选择器、Help）**不是模式**，是叠层；它们由 `EscContext` 的
`overlayOpen` / `panelOpen` / `completionOpen` 表达。模式决定「按键往哪送」，叠层决定
「Esc 先关谁」。

按 Esc 之后该做什么，按 Vim UI 计划 §4.5 写成 7 级、命中即停：

| 优先级 | 条件 | `EscAction` | 说明 |
|---|---|---|---|
| 1 | `mode == Command` 且补全弹窗打开 | `CloseCompletion` | 先收弹窗，仍在 Command |
| 1' | `mode == Command` 无弹窗 | `CancelCommand` | 取消输入，回 `commandReturn` |
| 2 | `overlayOpen`（Output / 选择器） | `CloseOverlay` | 关最上层浮层（D46–D47 接线） |
| 3 | `panelOpen`（任意普通面板可见） | `ClosePanel` | 关最上层面板 |
| 4 | `hasSelection`（`g_selected` 非空） | `ClearSelection` | 保留旧行为：先取消选中 |
| 5 | `mode == Edit` | `ExitEdit` | Edit → Normal（阶段 G） |
| 6 | `mode == Normal`（无叠层无选中） | `OpenSwitcher` | 打开 Panels & Views 选择器 |
| 7 | `mode == Startup` | `None` | 启动页 Esc 不关窗不退出 |

`decideEsc` 就是这张表的一遍顺序 `if`：

```cpp
if (ctx.mode == Mode::Command)
    return ctx.completionOpen ? EscAction::CloseCompletion : EscAction::CancelCommand;
if (ctx.overlayOpen) return EscAction::CloseOverlay;
if (ctx.panelOpen)   return EscAction::ClosePanel;
if (ctx.hasSelection) return EscAction::ClearSelection;
if (ctx.mode == Mode::Edit) return EscAction::ExitEdit;
if (ctx.mode == Mode::Normal) return EscAction::OpenSwitcher;
return EscAction::None;   // Startup
```

**风格说明（和 Vim 的关系）**：这张表的顺序是有意「**数据先于模式**」的——浮层 / 面板 / 选中
放前面，所以哪怕在 Normal 里还选着原子，Esc 也是先关最上面的层、再清选中、最后才轮到
「开选择器」。Command 永远排最前：输入到一半按 Esc 不应该把下面的面板或选中一起捎带关掉。
**Normal 下 Esc 不再退出程序**：以前 `input.cpp` 在无选中时直接 `glfwSetWindowShouldClose`，
今天起由 `:q` / `:qa` 负责退出；这也是为什么必须先把旧 `input.cpp` 的 Esc 挡住。

**今天 Shell 里真正执行的只有 3 个分支**（其余是保留给 D46–D48 / 阶段 G 的接口）：

- `ClearSelection` → `g_selected.clear()`（旧行为）；
- `ClosePanel` → `shell_actions::closeTopPanel()`（关 `panelOrder` 栈顶）；
- `OpenSwitcher` → 写一条提示 `Panels & Views switcher is coming on day 47`
  （D47 才接真正的选择器；给提示是为了避免用户以为 Esc 失灵）。

Command 的 `Cancel` 不走 `decideEsc` 的执行分支，而是在 `handleCommandLineInput` 里
先于 Esc 判断：有候选就关弹窗返回 `None`，没有候选才返回 `Cancel`，Shell 把模式还原成
`g_shell.commandReturn`。也就是说**同一条 Esc 优先级同时在输入层和决策层保持**：
弹窗先关、整行后取消。`test_mode` 验证决策层，`test_command` 里另有输入层的等价验证（设计上）。

---

## 3. 命令行语法与解析（`app/command.cpp`）

语法遵循 Vim UI 计划 §6.2：

```
:name [arg1 [arg2 ...]][!]
```

- **前导 `:` 可有可无**：`parseLine` 先 `trim`，再剥掉首个 `:`，再 `trim` 一次；
  所以 `:charge +1`、`charge +1`、`:  charge +1` 都能解析。
- **大小写不敏感**：命令名统一转小写查表；参数由各处理器决定是否转小写
  （`view 3D`、`model BALL`、元素符号 `fe` / `FE` 都接受）。
- **空白分割**：任何连续空白（空格 / 制表符）都作为分隔；空行与纯空白行视为「忽略」，
  `execute` 返回默认 `ok` 结果，Shell 见到空行会**直接回到进入前的模式**（不写消息）。
- **双引号含空格**：在引号内，空格属于当前 token；`\"` 与 `\\` 是转义；
  其他反斜杠原样保留。闭合引号后可以紧跟其他字符（如 `"a"b` 拼成一个 token）。
  未闭合引号整行判错：`E: unterminated quote`。
- **末尾 `!`**：只对整行最后一个非空白字符生效；先剥掉 `!` 再做引号 / 空白分割
  （所以 `q!` / `qa!` / `e!` / `open foo!` 的 `!` 都不会混进参数）。阶段 E **先接受并忽略**
  强制语义：`:q!` 与 `:q` 相同（不会跳过未保存提示——阶段 E 还没有编辑态）。
  **特例**：`:e!` 等价 `:reload`（计划 §6.2），`e` 单独是 `edit` 的缩写（阶段 G 占位）。
- **命令名解析顺序**（`resolveCommand`）：
  1. **完整名**精确匹配（`table` → `table`）；
  2. **显式缩写**精确匹配（`t` → `table`、`ch` → `charge`、`cl` → `cloud`、`clo` → `close`、
     `cr` → `crystal`、`p` → `panel`、`o` → `open`、`home` → `startup`、`qall` → `qa` …）；
  3. **唯一前缀**（只对命令 `name` 找）：`op` → `open`；若命中多条，报
     `E: ambiguous command: pa (panel, panels)`（括号内按表顺序列出候选）；一条都不中报
     `E: unknown command: foo`（显示的是转小写后的名字）。
- **为什么显式缩写优先于前缀**：既有计划里的 `:cl`（cloud）与 `:close` 共享前缀，
  又有 `:p`（panel）这种一眼可读的缩写；如果按前缀优先，`cl` 会同时命中 `close` / `cloud`
  变成歧义。把常用缩写显式登记在表里，既简短又不会撞车；同时保留 `op` / `ta` 这类
  未登记前缀的唯一匹配，方便 Tab 补全与手输。
- **参数个数校验**（`command_table.cpp::checkArity`）：缺参报
  `E: argument required: <usage>`（usage 取 `CommandSpec::args`，如 `open <file>`）；
  参数过多报 `E: too many arguments (expected N)`。
- **错误消息统一 `E: ` 前缀**：`CommandResult.ok == false` 时 `message` 必以 `E: ` 开头；
  Shell 用红色状态消息显示，并**保持当前模式不变**（Command 留在 Command、Startup 留在 Startup），
  用户改一个字，旧错误立刻收起。

**解析器不知道任何具体命令**：`command.cpp` 里没有「`table`」字符串，只有通用的解析 /
查表 / 补全 / 帮助文本生成；新增命令只往 `command_table.cpp` 的 `kSpecs` 加一行 +
一个 handler。

---

## 4. 单一命令表与「处理器 / 动作」分层（`command_table.cpp`）

### 4.1 三块数据结构

```cpp
struct CommandSpec {
    const char*     name;      // "open"
    const char*     abbrev;    // "o"（无缩写写 ""）
    const char*     args;      // "<file>" / "[shape]" / ""
    const char*     desc;      // 一行英文（补全 / 帮助 / 测试共用）
    CommandCategory category;  // File / Panel / Dump / Set / Edit / Crystal
    Stage           stage;     // Now / Edit / Crystal
    CommandHandler  handler;   // CommandResult (*)(const std::vector<std::string>&)
};

struct CommandAction { ActionKind kind = None; int iarg = 0; float farg = 0; std::string sarg; };
struct CommandResult { bool ok = true; std::string message; std::string output; CommandAction action; };
```

**处理器只做三件事**：① 参数个数校验；② 参数格式 / 数据层校验（元素是否存在、轨道名是否合法、
晶体是否在库、电荷是否可解析）；③ 返回 `CommandAction`（和可选回显 `message` / 长文本 `output`）。
处理器**不调用** `scene::loadMoleculeFile`、**不改** `g_atom` / `g_ui` / `g_orbital` / `g_ionic`、
**不开关窗口**。所有副作用由 `ui/shell_actions::applyCommandAction` 执行。

这样分层的直接好处：`tests/test_command.cpp` 只链纯逻辑源文件（含 `mv_data` 数据层）就能
验证「表里每条命令都能被解析、每个错误消息都准确、每个动作都被产出」，不需要 ImGui / GLFW / glad；
而「动作怎么落到状态上」集中在 `shell_actions.cpp`，对照 `ActionKind` 枚举逐个检查即可。

### 4.2 第一批 27 条命令（表按分类顺序）

| 分类 | 命令 | 缩写 | 参数 | 处理器产出的动作 / 回显 |
|---|---|---|---|---|
| File | `:open` | `o` | `[file]` | 无参 `OpenDialog`；有参 `OpenFile`（sarg = 路径） |
| | `:reload` | — | — | `Reload` |
| | `:startup` | `home` | — | `GoStartup`（回启动页；D44 验收顺延项今天接上） |
| | `:q` | — | — | `Quit`（桌面关窗，Web 忽略） |
| | `:qa` | `qall` | — | `Quit`（同 `:q`） |
| | `:version` | `ver` | — | 消息 `Atomotheca v<APP_VERSION>  |  C++17 / OpenGL 3.3 / Dear ImGui` |
| | `:help` | `h` | `[topic]` | 占位错误 `E: help panel is available from day 48`（D48） |
| Panel | `:panel` | `p` | `<name>` | `OpenPanel`（合法名 `control` / `periodic` / `levels` / `orbital` / `cloud` / `molecules`；`settings` / `help` → `... available from day 48`；`editor` → `E: editor is available in stage G`；未知 → `E: unknown panel: x (try control, periodic, levels, orbital, cloud, molecules)`） |
| | `:panels` | — | — | `E: Panels & Views switcher is available from day 47` |
| | `:close` | `clo` | — | `CloseTop`（关最上层面板） |
| | `:only` | — | — | `CloseOthers`（只留最上层面板） |
| | `:view` | — | `<3d\|2d>` | `SetView`；非法 `E: expected 3d or 2d: <arg>` |
| | `:model` | — | `<ball\|space>` | `SetModel` iarg 0 / 1；非法 `E: expected ball or space: <arg>` |
| | `:labels` | — | `<all\|selected\|off>` | `SetLabels`；非法 `E: expected all, selected or off: <arg>` |
| | `:rotate` | — | `[on\|off]` | `SetRotate` iarg -1（切换）/ 0 / 1；非法 `E: expected on or off: <arg>` |
| | `:charge` | `ch` | `<+n\|-n\|0>` | `SetCharge`：裸 `0` → iarg 0 + sarg `"reset"`；`+1` / `-2` / `3` → iarg = 增量；非法 `E: invalid charge: <arg>`（`±1000` 以外也拒绝） |
| | `:element` | `el` | `<sym\|Z>` | `SelectElement` iarg = Z；消息 `Fe  (Z=26)`；非法 `E: unknown element: <arg> (try :table)` |
| | `:table` | `t` | — | `OpenPanel` `periodic` |
| | `:levels` | `lv` | `[sym]` | `OpenPanel` `levels`；带 sym 时 iarg = Z（同时选元素）；非法元素同上 |
| | `:orbital` | `orb` | `<shape>` | `SetOrbital` iarg = `ShapeKind`、sarg = 标准名（如 `p_z`）；非法 `E: unknown orbital: <arg> (try s, px, py, pz, dxy, dyz, dxz, dx2-y2, dz2)` |
| | `:cloud` | `cl` | `[n orbital]` | 无参 `SetCloud` iarg 0（只开不改）；`3dz2` / `2p` → iarg = n、sarg = 形状名；非法 `E: invalid orbital: <arg> (try 2p, 3dz2)` |
| | `:crystal` | `cr` | `[name]` | 库空 → `E: crystal database is not loaded`；无参 `SetCrystal` sarg 空（当前 / 默认）；有名则查库，未知 `E: unknown crystal: <arg> (try nacl)` |
| | `:molecules` | `mol` | — | `OpenPanel` `molecules` |
| | `:settings` | — | — | `E: settings panel is available from day 48`（D48） |
| Set | `:set` | — | `[key=value]` | 占位错误 `E: :set is available from day 48`（D48） |
| Edit（阶段 G） | `:edit` | `e` | `[file]` | `E: editor is available in stage G` |
| | `:write` | `w` | `[file]` | `E: write is available in stage G` |

> **占位命令为什么也放进表**：`desc`、`args` 已经写全，Tab 补全 / `helpText` / 选择器（D47）
> 直接就能列出来；用户敲了不会变成 `unknown command`，而是明确告知「第几天 / 哪个阶段才有」。
> 加上 `stage != Stage::Now` 时 `helpText()` 会追加 `(later stage)` 标记。

**几个细节**

- `:charge +1` 是**增量**（不是设定值）：`g_atom.addCharge(+1)` 沿用旧 `+` / `-` 键的语义；
  裸 `0` 用 `sarg == "reset"` 单独走归零（因为 `+0` / `-0` 只是增量 0，不该被当成重置）。
- `:levels [sym]` 的「选元素」副作用放在 `shell_actions` 里：`handleLevels` 只产出
  `OpenPanel{ iarg = z, sarg = "levels" }`；执行时若 `iarg > 0` 先 `g_atom.select(z)` 再开面板。
  这样处理器不需要写 `g_atom`，也复用 `:table` 同一个 `OpenPanel` 动作。
- 元素 / 晶体存在性校验需要数据层：`command_table.cpp` 读 `g_elements`（`chemistry/`）与
  `g_crystals`（`data/`），两者都是纯数据全局，不涉及 GL / ImGui；测试通过 `mv_data` 就能加载
  （`test_command` 启动时加载 `assets/data/` 的两个库与元素库）。
- `:orbital` / `:cloud` 复用 `orbital/shape.cpp` 的 `parseShapeKind`（对大小写、下划线、`^`、
  连字符容错）与 `orbital/cloud.cpp` 的 `parseOrbitalSpec`（前导数字 + 形状，且校验 `l < n`），
  不另写一套名字表；回显用标准名 `shapeName` / `cloudLabel`（`p_z`、`3d_z2`）。
- `:crystal` 无参时取 `std::clamp(g_ionic.crystalIndex, 0, size-1)`：当前刚好在某个晶体就开它，
  否则开第 0 个（内置 NaCl）；随后 `setIonicVisible(true)` 与其他入口（旧 `I` 键 / 启动页菜单）
  共用同一函数。

---

## 5. 动作怎么落到状态上（`ui/shell_actions.cpp`）

`executeCommandLine(line, returnMode)` 在 Shell 里干的事：

```
result = CommandRegistry::execute(line)
if !result.ok:                 红字 result.message，模式不变，返回
nextMode = returnMode
if result.action.kind != None:
    if !applyCommandAction(result.action, nextMode, actionMessage):
        红字 actionMessage，模式不变，返回
if actionMessage 非空:          绿字 actionMessage（动作回显优先）
else if result.message 非空:    绿字 result.message
g_shell.mode = nextMode
```

**为什么 `actionMessage` 优先**：像 `:charge +1` 的成功回显来自 `shell_actions`（它知道改完电荷后的
`p / e-` 文本），而有些命令的 `result.message` 是处理器就给出的（`:version`、`:element`）。
两者都为空（如 `:table`、`:close`）就不写状态，命令行立即回到当前模式的提示；之前若有旧消息，
进入 Command / 提交时已经清掉。

### 5.1 `ActionKind` 执行表

| 动作 | `shell_actions` 做什么 | 成功消息 / 失败消息 | 模式 |
|---|---|---|---|
| `OpenFile` | `pathutil::resolveResource(sarg)` → `scene::loadMoleculeFile(path)` | 找不到 `E: file not found: <arg>`；加载失败 `E: cannot load: <base>`；成功交给 `loadMoleculeFile` 自带的 `Loaded ...` 消息 | → Normal |
| `OpenDialog` | 桌面调 `filedialog::openMoleculeDialog`，取消且无错误 → 成功无消息；选了文件 → `loadMoleculeFile`；Web → `E: file dialog is not available in the Web build` | 对话框错误 `E: <lastError>`；加载失败 `E: cannot load: <base>` | → Normal |
| `Reload` | 无当前文件 → `E: no file to reload`；有则重新 `loadMoleculeFile(g_app.filePath)` | 失败 `E: cannot reload <base>`；成功交给加载消息 | → Normal |
| `GoStartup` | 只改模式 | — | → Startup |
| `Quit` | 桌面 `glfwSetWindowShouldClose(g_app.window, true)`；Web 忽略 | — | 不变（窗口关闭） |
| `OpenPanel` | `orbital` / `cloud` 过渡映射到 `control`（D47 前它们仍是控制面板里的段）；`levels` 且 iarg > 0 先 `g_atom.select(iarg)`；映射不存在 → `E: unknown panel: <arg>`；`openPanel(id)` | 无 | → Normal |
| `CloseTop` | `closeTopPanel()`（关 `panelOrder` 栈顶） | 无 | 不变 |
| `CloseOthers` | `closeOtherPanels()`（只留栈顶，其余全关） | 无 | 不变 |
| `ShowSwitcher` | 占位 `E: Panels & Views switcher is available from day 47` | 失败 | 不变 |
| `SetCharge` | `sarg == "reset"` → `charge = 0`；否则 `g_atom.addCharge(iarg)`；构造 `X charge +n (Z p, E e-)` 或 `X neutral (Z p, E e-)` | 成功回显 | → Normal |
| `SelectElement` | `g_elements.findByZ(iarg)` → `g_atom.select(iarg)` | 无元素 `E: unknown element: Z=<n>`；成功用处理器消息 `Fe  (Z=26)` | → Normal |
| `SetView` | `g_atom.view = sarg=="2d" ? Atom2D : Atom3D` | `View: 2D` / `View: 3D` | → Normal |
| `SetModel` | `g_ui.renderMode = (iarg == 0) ? 0 : 1` | `Model: ball-and-stick` / `Model: space-filling` | → Normal |
| `SetLabels` | `all` → 选中与全部标签都开；`selected` → 只开选中；`off` → 都关 | `Labels: <mode>` | → Normal |
| `SetRotate` | iarg < 0 切换 `g_ui.autoRotate`，否则设为 `iarg != 0` | `Auto rotate: on` / `off` | → Normal |
| `SetOrbital` | 校验 `0 ≤ iarg < SHAPE_COUNT` → 设 `g_orbital.kind`；`g_orbital.visible = true` | `Orbital: p_z` | → Normal |
| `SetCloud` | iarg > 0 时再解析 sarg 设 `g_cloud.n / angular`；`g_cloud.visible = true` | `Cloud: 3d_z2` | → Normal |
| `SetCrystal` | 库空 → 失败；空 sarg 用当前索引，否则按名字查；设 `g_ionic.crystalIndex`、`setIonicVisible(true)` | `Crystal: nacl`；未知 `E: unknown crystal: <arg>`（处理器已拦） | → Normal |
| `SetOption` / `Output` | 预留（D46 / D48） | `E: action is not available yet` | 不变 |

> 注意除 `CloseTop` / `CloseOthers` / `ShowSwitcher` / `Quit` 外，多数动作都会把
> `nextMode` 置为 `Normal`——这就是为什么在启动页输入 `:charge +1` 或 `:table`，执行成功后会
> **离开启动页进入 Normal**（空 3D 视口 + 底部两行），而 `:foo` 这样的错误或 `:close` 这类
> 面板命令不会离开当前模式。

### 5.2 旧面板的临时注册与 `panelOrder`

D47 才做面板注册表（`PanelId` 枚举 + `PanelSpec` 表 + z 栈）；今天只把**已经画得出来的**
四个面板窗口接回来，并用一个临时的字符串栈维持「最近打开的在最上面」：

| 面板 id | 可见性标志 | 绘制函数（`drawShell` 末尾） |
|---|---|---|
| `control` | `g_ui.showPanel` | `drawControlPanel(cloudStats)`（含轨道 / 电子云控制段） |
| `periodic` | `g_periodic.visible` | `drawPeriodicTable(g_elements, g_configEngine, g_atom, g_periodic)` |
| `levels` | `g_energy.visible` | `drawEnergyDiagram(..., current->Z, g_atom.charge, g_energy)` |
| `molecules` | `g_molecules.visible` | `drawMoleculesPanel(g_molecules)` |

`g_shell.panelOrder` 是 `std::vector<std::string>`：打开 / 已开的面板 `pushOpened` 到末尾
（先把旧的同 id 删掉），关掉就从栈里删；`syncPanelOrder()` 每帧过滤掉不再可见的项
（用户点窗口的 `×` 关掉时也能自动清理）。`closeTopPanel()` 关栈顶并弹栈；
`closeOtherPanels()` 只留栈顶。Esc 的 `panelOpen` 由 `anyPanelOpen()`（先 sync）给出。

**2D 玻尔视图不是面板**：它由 `g_atom.view == Atom2D` 驱动，`drawShell` 直接画
`drawAtomView2D(g_elements, g_atom)`，不进 `panelOrder`，`Esc` 也不会关它（切回 `3D` 用 `:view 3d` / `V`）。
**能级图在元素库为空时不画**；`levels` 带元素参数时先 `g_atom.select`。

**启动页期间不画任何面板**：`drawShell` 末尾的面板绘制整体包在 `mode != Startup` 里，
D44 的「菜单打开周期表后进入 Normal 才显示」语义保持不变。

### 5.3 启动页菜单改为复用命令表

D44 的 `applyStartupAction` 自己写了一套状态改动（`g_periodic.visible = true` 等）。今天它变成
命令表的薄封装：

```cpp
PeriodicTable  → executeCommandLine("table",   app::Mode::Startup)
Molecules      → executeCommandLine("molecules", app::Mode::Startup)
IonicCrystal   → executeCommandLine("crystal", app::Mode::Startup)
Settings       → executeCommandLine("settings", app::Mode::Startup)
Help           → executeCommandLine("help",    app::Mode::Startup)
Command        → commandReturn = Startup; mode = Command; resetCommandLine; clearStatus
```

这样启动页菜单项与 `:` 命令**只有一份行为**：例如晶体库未加载时两处都显示
`E: crystal database is not loaded`，Settings / Help 两处都显示
`E: settings panel is available from day 48` / `E: help panel is available from day 48`
（**文案从 D44 的 `Settings panel is not available yet` 变成了统一的 `E: ...` 错误**，见 §9 行为变化）。
`StartupAction::Command` 仍是直接切模式（还没输入任何命令，不需要过命令表）。

---

## 6. Command 输入框：手感、历史与补全（`ui/command_line.cpp`）

### 6.1 为什么不使用 ImGui `InputText`

Command 输入看起来像普通文本框，但没有用 `ImGui::InputText`：

1. **焦点问题**：`InputText` 依赖 ImGui 窗口 / 控件焦点；Shell 壳窗口是 `NoInputs`，
   面板窗口又可能抢焦点。D45 还**不能改**冻结的 `src/app/input.cpp`，也不希望在面板里点一下
   就丢掉命令行焦点。
2. **Esc / Tab / 历史要自己定语义**：`InputText` 的 Esc 取消、Tab 切换下一控件都不是我们要的
   「先关补全、再取消命令」「Tab 循环候选」。
3. **为了无窗口可测**：按键处理在 `handleCommandLineInput` 里只依赖 `ImGuiIO`
   （`IsKeyPressed`、`KeyCtrl` / `KeyShift`、`InputQueueCharacters`）；绘制在 `drawCommandInput`
   里只用 `ImDrawList::AddText / AddRectFilled`，和 `startup.cpp` 同一套自绘思路。

字符直接从 `io.InputQueueCharacters` 取：GLFW 的字符回调（ImGui 后端）已把这一帧按下的可打印
字符放进去，我们过滤到 ASCII 32..126 后 `push_back` 到 `buffer`，然后 `resize(0)` 清空队列，
避免同帧后续控件再收到。**非 ASCII / 中文输入被忽略**（ImGui 默认字体只有 ASCII 字形，
UI 文案与输入约定都是 ASCII）。

### 6.2 状态与键位

```cpp
struct CommandLineState {
    std::string buffer;             // `:` 之后的文本
    std::vector<std::string> history;   // 已执行的命令，旧 → 新，最多 100 条
    int historyPos = -1;            // -1 = 正在编辑新行；否则 history 下标
    std::string draft;              // 浏览历史前暂存的当前输入
    std::vector<std::string> candidates;
    int candidateIndex = -1;
    std::size_t candidateStart = 0; // 补全替换的起点（跳过前导空白）
};
```

| 键 | 行为 |
|---|---|
| **可打印字符** | 追加到 `buffer` 末尾；同时关掉补全弹窗、退出历史浏览态（`historyPos = -1`） |
| **Backspace**（按住连发） | 删末尾一个字符；若 `buffer` 空则无动作；会关掉补全弹窗 |
| **Enter / 小键盘 Enter** | 返回 `Submit`；Shell 把 `buffer` 交给 `executeCommandLine` |
| **Esc** | 有候选弹窗 → 只清弹窗；没有弹窗 → 返回 `Cancel`，Shell 回 `commandReturn` 并清状态 |
| **Tab**（无弹窗时） | 调 `CommandRegistry::complete(buffer)`：无候选无动作；**唯一候选直接填入（末尾补一个空格）并关弹窗**；多个候选才显示弹窗 |
| **Tab / Shift+Tab**（弹窗显示中） | 在候选间正向 / 反向循环；选中项立刻替换到 `buffer`（同样补一个尾随空格） |
| **Up / Down** | 浏览历史：Up 首次把当前输入存 `draft`、跳到最新一条；再 Up 向前翻；Down 向后翻，越过最新一条回到 `draft` 并结束浏览 |
| **Ctrl+U** | 清空当前整行（`buffer.clear()`） |
| **Ctrl+W** | 删除末尾一个「词」（先跳过尾部空白，再删到前一个空白） |

- **清状态与保留历史**：`resetCommandLine` 清空 `buffer`、`historyPos`、`draft`、候选，
  **不动 `history`**。进入 Command、提交后、取消后都会调用它，所以历史能跨多次 Command 保留。
  历史是**进程内**的，不落盘（不写任何文件）。
- **历史入栈时机**：提交且非空白行才 `pushCommandHistory`；相邻重复不重复记；
  超过 100 条从头部裁掉。空行提交不入历史（也不算一条命令）。
- **`edited` 输出**：任何改动（打字、删字、历史切换、补全）都置 `edited = true`；
  Shell 在 `edited && statusActive()` 时清掉旧的状态消息——用户一开始改字，旧的红色错误或
  绿色回显立即收起，命令行回到输入框样子。
- **补全只补命令名**（计划 D45 范围）：`complete(line)` 先去掉前导空白与可选 `:`；
  **不 trim 尾随空格**——一旦输入中出现空白（已经进入参数位），直接返回空候选
  （参数补全在 D46）。匹配规则：命令 `name` 前缀或显式 `abbrev` 前缀（大小写不敏感），
  按命令表顺序去重返回完整名字。空输入返回全部命令名（27 条，Tab 弹窗按 8 行滚动）。

### 6.3 画法（`drawCommandInput`）

- 命令行行底（`y0 = H - 30`）由 Shell 先画底色 / 顶部分隔线（`drawCommandRow` 在状态消息
  优先的分支之后调本函数，所以状态消息激活时根本不画输入框）。
- 冒号 `:` 画在 `kPadX`，颜色 `kAccentAmber`；文本起点 `colonX + ":"宽 + 4`，最大到 `W - kPadX`。
- **文本过长只显示尾部**：从头部逐字符剥掉并累计 `skip`，用 `PushClipRect` 裁在 `[textX, maxX]`，
  再把完整尾部画在 `textX - skip` 的位置；`buffer` 本身完整保留（不丢字符）。
- **块状光标**：闪烁周期 1 秒，亮 0.65 秒；位置 `min(textX + shownW, maxX - 6)`，宽 6 px，
  高等于行高，颜色 `kText`。（完全没有左右移动光标的键，光标永远在末尾——见已知限制。）
- **候选弹窗**：只有 `candidates.size() >= 2` 才画（唯一候选已直接填入并清空弹窗）。
  位置在命令行行上方 4 px，宽度取最长候选宽 + 26 px（下限 160，上限 `W - 2*kPadX`），
  最多显示 8 行；当选中下标超出可见 8 行时用 `first = candidateIndex - rows + 1` 滚动，
  并夹在 `[0, total - rows]`。背景 `kPanelBg`、外框 `kBorder` 1 px；选中行底色 `kSelectedBg`
  + 左侧 3 px 青色竖条，选中文字 `kAccentCyan`，其余 `kSubText`。

### 6.4 `handleCommandMode`（Shell 侧）

```
每帧：WantCaptureKeyboard = true; WantCaptureMouse = true
ev = handleCommandLineInput(g_shell.commandLine, &edited)
if edited && statusActive(): clearStatus()
if ev == Cancel: reset; mode = commandReturn; clearStatus(); return
if ev == Submit:
    line = buffer; empty = 全空白？
    if !empty: pushCommandHistory(line)
    returnMode = commandReturn
    reset; clearStatus()
    if empty: mode = returnMode; return
    executeCommandLine(line, returnMode)   // 成功改 nextMode；失败留在 Command + 红字
```

`WantCaptureMouse = true` 让 Command 期间鼠标不拖相机、不拾取原子；
`WantCaptureKeyboard = true` 挡住旧快捷键（以及冻结 `input.cpp` 的 Esc 关窗）。
**输入命令时按 `h` 只会把 `h` 放进 `buffer`**，不会触发任何相机旋转或快捷键——验收项之一。

---

## 7. Shell 按键路由：怎么在不改 `input.cpp` 的前提下接管

`src/app/input.cpp` 是冻结文件（Web 相关），它直接读 GLFW 键：
`Tab / P / L / O / C / V / A / N / E / 空格 / +/-`、`Esc` 在无选中时关窗口，以及
`imguiWantsKeyboard()` 的判断。阶段 E 要重新定义部分键（尤其 Esc 不再退出、`: ` 进命令、
Command 中字母只进输入框），又不能改它——于是沿用 D44 启动页的做法：

> **Shell 每帧在相应模式里先把 `io.WantCaptureKeyboard = true`（Command 另设 `WantCaptureMouse = true`）写下去**。
> 冻结的 `input.cpp` 下一次轮询看到 `imguiWantsKeyboard()` 为真就跳过整套旧键处理与 Esc 关窗。
> 唯一例外是 `Ctrl+O`：它在 `input.cpp` 里排在 capture 判断**之前**，所以仍能打开文件对话框
>（与 `:`、`;` 不冲突；`;` 是 `:` 键位，不需要 Shift）。

然后 Shell 自己用 `ImGui::IsKeyPressed` 复刻 Normal 下的旧快捷键，**语义与原 `input.cpp` 一致**：

| 键 | Normal 下做的事 | 备注 |
|---|---|---|
| `Esc` | `decideEsc` → 清选中 / 关最上层 / 占位选择器提示 | 不再退出程序 |
| `;`（`ImGuiKey_Semicolon`，即 `:` 键位） | 进 Command（`commandReturn = Normal`，清空输入、保留历史） | 无 Ctrl/Alt 时才触发 |
| `Space` | `g_ui.renderMode` 0 ↔ 1（球棍 / 空间填充） | |
| `Tab` | `togglePanel("control")` | 旧控制面板开关 |
| `P` / `L` | `togglePanel("periodic")` / `togglePanel("levels")` | |
| `O` / `C` | 切换 `g_orbital.visible` / `g_cloud.visible` | 旧行为直接翻可见标志 |
| `V` | `g_atom.view` 在 Atom2D / Atom3D 切换 | |
| `A` | `setAtomModelVisible(!g_atom.showAtom3D)` | 与晶体互斥 |
| `I` | 晶体库非空时 `setIonicVisible(!g_ionic.visible)` | 与原子模型互斥 |
| `N` / `E` | 切换 `showNucleus` / `showShells` | |
| `+` / `=` 与 `-` / 小键盘加减 | `g_atom.addCharge(±1)` | 不要求 Shift（与旧一致） |

**输入焦点优先**：`handleNormalKeys` 第一件事设 `WantCaptureKeyboard = true`，随后
`if (io.WantTextInput) return;`——面板里的 ImGui 文本输入框（如光照滑条的手动输入）需要打字时，
Normal 快捷键让路，避免边输入数字边改状态。

**启动页 / Command 的按钮扫描**：`drawShell` 每帧按 `g_shell.mode` 分派：

```
mode == Startup → drawStartup(dl, W, H, startupIndex) → applyStartupAction(action)
mode == Command → handleCommandMode()
否则（Normal / Edit）→ handleNormalKeys()
```

所以 Normal 下不会误触启动页的 `j / k`；Startup 下不会触发 Normal 快捷键；
Command 下只走输入处理。`drawShell` 最后调旧面板绘制函数（仅非 Startup），再
`syncPanelOrder()` 清掉被窗口 `×` 关掉的面板。

**为什么 Normal 下 `h` 现在还没反应**：`hjkl` 视角旋转是 D48 的 `app/keymap.*`；今天
Normal 下 `h / j / k / l` 无动作（也不会有文本输入），`;` 之外的字母基本无动作（旧按键表保留）。
D48 会加 `h/l` 水平 ±5°、`j/k` 俯仰 ±5°、`gg` / `G`，并保证 Command 里不触发。

---

## 8. 测试与验证

新增两组 CTest，均不链 glad / GLFW / ImGui：

### 8.1 `test_mode`（18 checks）

只链 `app/mode.cpp`。逐条断言 §2 的 7 级优先级，包括几个容易写反的组合：

- Command 下 `completionOpen` 优先于 `panelOpen` / `hasSelection`（优先级 1 最高）；
- `overlayOpen` > `panelOpen` > `hasSelection`（2 > 3 > 4）；
- Edit 下还有选中时先 `ClearSelection`（4 > 5）；无选中无叠层 → `ExitEdit`；
- Normal 无叠层无选中 → `OpenSwitcher`（不是退出）；
- Startup → `None`；
- `modeName` 四个字符串；`static_cast<int>(Mode::Startup/Normal/Command/Edit)` 为 0/1/2/3。

### 8.2 `test_command`（675 checks）

链 `command.cpp` + `command_table.cpp` + `mode.cpp` + `orbital/shape.cpp` + `orbital/cloud.cpp`
+ `mv_data`（元素库 / 晶体库），定义 `MV_SOURCE_DIR` 与 `APP_VERSION`（来自 CMake 的
`MV_VERSION_STRING`，测试 `:version` 的字符串与构建版本一致）。覆盖：

1. **表完整性**：27 条 `CommandSpec`；每条 `name` 非空、`handler` 非空、`desc` 非空、`name` 不重复；
2. **解析基础**：无冒号 / 带冒号 / 前后空白 / 大小写混合 / 唯一前缀 `op` → `OpenDialog`（无参 `open`）或
   `OpenFile`（有参）/ 显式缩写 `cl 3dz2` → `SetCloud`、`clo` → `CloseTop`、`t` → 打开周期表；
   歧义 `pa` 精确消息 `E: ambiguous command: pa (panel, panels)`；`v` 歧义；未知 `zzz` / `foo`；
   `:q!` / `:qa!` → `Quit`；`e!` → `Reload`；双引号 `open "my file.mol"` 保持参数整体；
   未闭合引号 `E: unterminated quote`；参数过多 `E: too many arguments (expected N)`；
3. **A / B 各组命令**的动作与错误消息：`open` / `reload` / `startup` / `q` / `qa` / `version` / `help`；
   `panel` 合法名与 `settings` / `help` / `editor` / 未知；`panels` / `close` / `only` / `view` 合法非法 /
   `model` / `labels` / `rotate`（无参 / on / off / 非法）/ `charge`（`+1` / `-2` / `0` / `+0` / 非法）/
   `element`（符号、小写、原子序数、非法）/ `table` / `levels`（无参、带元素、非法）/
   `orbital`（9 种与容错写法、非法）/ `cloud`（无参、`2p`、`3dz2`、非法 `2d`）/ `crystal`（无参、`nacl`、未知）/
   `molecules` / `settings`；`set` / `edit` / `write` 的占位消息；
4. **补全**：`ta` → `{table}`；`op` → `{open}`；`:pa` → `{panel, panels}`；`home` → `{startup}`；
   `"table "` → 空（已进参数位）；`"zzz"` → 空；空串 → 全部 27 个命令名（按表顺序）；
5. **帮助文本**：`helpText()` 含每条 `:name`、每条 `desc`、六个分类标题；`helpText("open")` 含
   `:open  (abbrev :o)` 与参数说明；缩写 `helpText("o")` 同样命中；`helpText("nosuch")` 为
   `E: unknown command: nosuch\n`；`(later stage)` 标记出现在 `edit` / `write` 行。

### 8.3 实跑记录（本沙箱）

- 构建（GNU 14.2.0，`cmake --build build --clean-first -j2`）：**0 warning**；
- `ctest --test-dir build --output-on-failure`：**5/5 通过**——
  `element_data` 6457、`crystal_data` 48、`chemistry_data` 28170、`command` 675、`mode` 18 checks；
- 30 条 `--dump*` 对 D41 基线 `build/regress/d41` 逐字节回归：**30/30 matched，0 diff**；
  `--dump-cache-stats` 退出码 0（`pointers: stable` / `results : all valid`）；
- `python3 ~/.cache/mv-scripts/scan_zh.py`：`TOTAL 0`；
- `grep -rnE "^[[:space:]]*#[[:space:]]*include[[:space:]]*<glad" src/`：恰好 3 行；
- `./build/molecule_viewer --version` → `Molecule Viewer v0.7.0-alpha3`；
  `--help` 首行同名，`omitted opens the startup page (no molecule loaded)` 文案未变；
- 行数：`main.cpp` 239（未变；D49 目标 ≤ 220）、`ui/shell.cpp` 508（预算 ≤ 420，见 §9）、
  `app/command.cpp` 352（预算 ≤ 300）、`app/command_table.cpp` 445（预算 ≤ 260）、
  `app/command.h` 122、`app/mode.h/.cpp` 60 / 49、`ui/command_line.h/.cpp` 51 / 326、
  `ui/shell_actions.h/.cpp` 39 / 417、`app/app_state.h` 269 行。

---

## 9. 今天的实际行为、行为变化与已知限制

**能看到 / 正常工作的**

- 无参数启动 → 启动页；按 `;`（`:` 键位）→ 模式块变 `-- COMMAND --`、命令行显示琥珀色 `:`
  与闪烁块光标；打字逐字出现在 `:` 后；`Enter` 执行、`Esc` 回启动页。
- 带文件启动 / Normal → 按 `;` 进 Command，状态栏中间保留 `文件名 | N atoms | M bonds`；
  Command 中输入 `h / j / k / l / P / L / Esc` 等**不会**触发旧快捷键、不会转相机、
  Esc 不会关窗口；`Esc` 空行回 Normal。
- Command 输入：
  - `:charge +1` → 执行后回 Normal，绿色状态消息 `Fe  charge +1  (26 p, 25 e-)`（默认看的是 Fe；
    当前看别的元素会显示对应符号与计数），电荷与周期表 / 能级图 / 2D / 3D 模型同步；
    `:charge 0` → `Fe  neutral  (26 p, 26 e-)`；`-2` 同理；
  - `:open assets/water.mol` → 加载水分子并回 Normal（状态栏上下文变成 `water.mol  |  3 atoms  |  2 bonds`）；
    路径找不到 → 红色 `E: file not found: <arg>`，留在 Command；
  - `:foo` → 红色 `E: unknown command: foo`，留在 Command；接着打字时红字立刻消失；
  - `:pa` → 红色 `E: ambiguous command: pa (panel, panels)`；
  - `:edit` → 红色 `E: editor is available in stage G`；`:write` 同理；
  - `:table` → 打开周期表窗口并回 Normal；`:molecules` → 打开 Molecules 浮层并回 Normal；
    `:crystal` / `:crystal nacl` → 进入 NaCl 晶体视图并回 Normal，绿色回显 `Crystal: nacl`；
    `:orbital pz` → 显示 p_z 轨道形状并回显 `Orbital: p_z`；`:cloud 3dz2` → 显示 3d_z2 电子云并回显
    `Cloud: 3d_z2`；`:levels` / `:levels U` → 打开能级图（带 U 时同时选中铀）；
    `:element Au` → 选中金并回显 `Au  (Z=79)`；
  - `:view 2d` / `:model space` / `:labels all|selected|off` / `:rotate on|off` → 对应状态切换并回显；
  - `:startup` / `:home` → 回启动页（模式块 `-- STARTUP --`、上下文 `Atomotheca` / `0,0 All`）；
  - `:q` / `:q!` / `:qa` → 桌面版关闭窗口（Web 上忽略）。
- 补全与历史：
  - `:ta` 后 `Tab` → `table `（唯一候选直接填入、不弹窗）；`:pa` 后 `Tab` → 命令行上方弹出
    候选框，列出 `panel` / `panels`，选中行有青色竖条与底色；继续 `Tab` / `Shift+Tab` 循环，
    输入文本跟着替换为当前候选 + 空格；`Esc` 先关候选框（仍在 Command），再按 `Esc` 退出 Command；
  - 执行过几条命令后，Command 里按 `Up` 依次取回最近的历史，越界回到进入浏览前暂存的输入；
    Command 里 `Ctrl+U` 清空整行、`Ctrl+W` 删掉最后一个词、`Backspace` 连续删字；
    历史最多 100 条、相邻重复不重复记。
- Normal 旧快捷键全部仍可达：`Space` 模型、`Tab` 控制面板、`P` 周期表、`L` 能级图、`O` 轨道、
  `C` 电子云、`V` 2D / 3D、`A` 3D 原子模型、`I` NaCl、`N` / `E` 核 / 壳层、`+/-` 电荷；
  `Ctrl+O` 仍能弹打开文件对话框。
- `Esc` 逐级：选中原子 → 取消选中；有面板（控制面板 / 周期表 / 能级图 / Molecules 中按打开顺序最上层）
  → 关最上层；再无叠层无选中 → 绿色状态消息 `Panels & Views switcher is coming on day 47`
  （D47 接真正选择器）；启动页 Esc 无操作。
- 面板接回绘制：`Tab` / `:panel control` 控制面板（含轨道 / 电子云控制段、光照、晶体、选择测量等）、
  `P` / `:table` 周期表（118 格 + 详情 + 氧化态）、`L` / `:levels` 能级图（含点击跃迁）、
  `V` 2D 玻尔视图、`:molecules` / 启动页 Molecules 列表；启动页打开菜单先进 Normal 再显示对应内容。

**行为变化（有意）**

- **Normal 下 `Esc` 不再退出程序**：改为 `decideEsc` 逐层处理，退出用 `:q` / `:qa`。
- **启动页 Settings / Help 的提示文案**：从 D44 的 `Settings panel is not available yet` /
  `Help panel is not available yet` 统一成 `E: settings panel is available from day 48` /
  `E: help panel is available from day 48`（红色错误，与命令表一致）。
- **状态栏 / 命令行状态消息**：`:charge` 等执行成功会在命令行显示绿字回显，几秒后恢复模式提示；
  `Esc` 开选择器的占位消息也是绿字。
- **`:q!` / `:w!` 的 `!`** 暂时没有额外效果（阶段 E 无编辑态，`!` 先接受并忽略）；
  `:e!` 按计划 §6.2 等价于 `:reload`。

**已知限制 / 顺延**

- **补全只到命令名**：参数补全（元素符号、面板名、形状、`n + 轨道`、晶体名、文件路径、`:set` 键）
  是 D46；`:open benz<Tab>` 目前不会补成 `assets/benzene.mol`。
- **Output 浮层未接**：`:help` / `:panels` / `:version` / `:dump*` 的长文本还没有落点（D46）；
  今天 `:help` 与 `:panels` 直接给占位错误，`:version` 是单行短消息（可以进命令行行）。
- **`:set` 全表、Help 面板 / Settings 面板** 在 D48；**Panels & Views 选择器** 在 D47。
- **Edit 模式**只是枚举值，`:edit` / `:write` 返回阶段 G 占位；Normal 下 `h/j/k/l` 尚无旋转动作（D48）。
- **命令行没有左右光标移动 / 中间插入**：输入只能追加与末尾删除，历史浏览也不能改中间；
  `Home/End/Delete/方向键左右` 未处理。输入只接受 ASCII 32..126（非 ASCII 直接丢弃）。
- **`:` 键位按 `ImGuiKey_Semicolon` 识别**：标准 US 布局的 `:` 是 Shift+`;`；`;` 本身也能进 Command。
  非 US 键盘若 `:` 在别的物理键上（且不是 `;` 键位）可能无法用该键触发（D44 启动页同理）。
- **行数超预算**：`ui/shell.cpp` 508 行（计划预估 ≤ 420）、`app/command.cpp` 352 行（≤ 300）、
  `app/command_table.cpp` 445 行（≤ 260）——第一批 27 条命令与输入 / 历史 / 弹窗一次落地，
  注释占比高；功能无碍，计划 D46 / D47 拆分整理（例如 handler 按分类拆文件、Shell 绘制辅助外移）。
- **Web（冻结，未构建验证）**：`open` 无参走 `OpenDialog` 会报
  `E: file dialog is not available in the Web build`；`:q` 在 Web 下不关页面（无 `glfwSetWindowShouldClose`）；
  其余命令与桌面同源。
- **面板仍可能是旧独立 ImGui 窗口**（默认标题栏 / 关闭按钮），D47 统一套壳；
  点旧面板窗口 `×` 关掉后 `panelOrder` 在下一帧 `syncPanelOrder` 自动清理。
- 无显示服务器，GUI 画面未自动截屏；预期结果见 §10，由用户自查。

---

## 10. GUI 预期结果自查清单（无显示服务器，未自动截屏）

以下由用户启动程序后自行核对：

**A. Command 输入与执行**（建议 `./build/molecule_viewer` 无参数启动，或带 `assets/benzene.mol`）

1. 启动页按 `;`：状态栏模式块变 `-- COMMAND --`（琥珀底色），中间仍 `Atomotheca`、右侧 `0,0 All`，
   命令行行出现琥珀色 `:`，后面有白色闪烁块光标；按 `Esc` 回 `-- STARTUP --` 首页。
2. Normal 下按 `;`：模式块 `-- COMMAND --`，中间仍是 `benzene.mol | 12 atoms | 12 bonds`，
   右侧 `3D  100%  1,1`；`Esc` 回 `-- NORMAL --`，窗口不关闭。
3. 输入 `foo` 回车：命令行红字 `E: unknown command: foo`；再按一个字母，红字立刻消失并显示输入框。
4. `Esc` 清掉当前输入回 Normal/Startup（输入到一半按 `Esc` 也应退回，而不是留下文本）。
5. 重新进 Command 输入 `pa` 回车：红字 `E: ambiguous command: pa (panel, panels)`。
6. 输入 `edit` 回车：红字 `E: editor is available in stage G`；`:set` → `E: :set is available from day 48`；
   `:help` → `E: help panel is available from day 48`；`:panels` →
   `E: Panels & Views switcher is available from day 47`。
7. 输入 `charge +1` 回车：模式回 `-- NORMAL --`，命令行绿字 `Fe  charge +1  (26 p, 25 e-)`
   （若当前不是 Fe，则显示当前元素符号与 p / e- 数）；`:charge 0` → `Fe  neutral  (26 p, 26 e-)`。
8. `:open assets/water.mol` 回车：3D 视口显示水分子，状态栏中间变
   `water.mol  |  3 atoms  |  2 bonds`；`:open assets/nosuch.mol` → 红字
   `E: file not found: assets/nosuch.mol`；`:open`（不带参数）桌面版弹系统文件对话框。
9. `:table` → 周期表窗口出现并回 Normal；`:molecules` → Molecules 浮层出现；
   `:crystal nacl` → NaCl 晶体显示并绿字 `Crystal: nacl`；`:orbital pz` → 轨道形状并绿字
   `Orbital: p_z`；`:cloud 3dz2` → 电子云并绿字 `Cloud: 3d_z2`；`:levels U` → 能级图显示铀并选中 U；
   `:element Au` → 绿字 `Au  (Z=79)`；`:view 2d` → 2D 视图并 `View: 2D`；`:model space` →
   空间填充并 `Model: space-filling`；`:rotate` → 切换自动旋转并 `Auto rotate: on/off`；
   `:labels off` → 标签隐藏并 `Labels: off`。
10. `:startup`（或 `:home`）回车：回到启动页（`-- STARTUP --`、`Atomotheca`、`0,0 All`）。
11. `:q` 回车（桌面版）：窗口关闭；`:q!` / `:qa` 效果相同。

**B. 补全与历史**

12. 进 Command 输入 `ta` 按 `Tab`：文本变成 `table `（后面带空格），不弹候选框；回车打开周期表。
13. 输入 `pa` 按 `Tab`：命令行上方弹出候选框（两行 `panel` / `panels`），第一行有青色竖条 + 淡青底；
    再按 `Tab` 选中 `panels`，文本变成 `panels `；`Shift+Tab` 退回 `panel `；
    按 `Esc` 只关候选框（模式块仍 `-- COMMAND --`），再按 `Esc` 才退出 Command。
14. 空输入按 `Tab`：弹窗列出命令名（最多 8 行，可用 Tab / Shift+Tab 循环滚动）；
    随便输入 `zzz` 按 `Tab`：无变化。
15. 执行几条命令后，在 Command 空行按 `Up`：依次出现最近执行过的命令行；按 `Down` 回到新的空行；
    连续按 `Up` 超过条数停在最早一条；历史不重复相邻项。
16. 输入一长串再按 `Ctrl+U`：整行清空；输入 `open assets/water.mol` 按 `Ctrl+W`：删掉最后一个词
    （`mol`）——若在词尾有空格先删空格，再删整个词；按住 `Backspace` 连续删字；
    输入很长一行时文字只显示尾部，开头的字符仍保存在缓冲里（提交后按 `Up` 能看到完整命令）。

**C. Normal 快捷键与 Esc 优先级**

17. Normal 下按 `Tab` / `P` / `L` 分别开关控制面板 / 周期表 / 能级图；按 `Space` 切换球棍 / 空间填充；
    `V` 切 2D / 3D；`O` / `C` 开关轨道 / 电子云（配合 `:orbital pz` / `:cloud 2p` 有内容可见）；
    `A` 开 3D 原子模型；`I` 开 NaCl；`N` / `E` 开关核 / 壳层；`+/-` 改电荷。
18. 打开周期表后点某个原子（或 Shift+点第二个）选中，按 `Esc`：
    第一次取消选中（选中的原子高亮消失），第二次关最上层周期表窗口，第三次命令行绿字
    `Panels & Views switcher is coming on day 47`；再按 `Esc` 仍是这条提示（不会退出程序）。
19. 同时打开控制面板与周期表（`Tab` 打开控制面板，再 `P` 打开周期表）：
    `Esc` 先关最近打开的那个（周期表），再按 `Esc` 关控制面板；`:only` 只留最上层，`:close` 关最上层。
20. 在 Command 输入 `h` / `j` / `k` / `l` / `P` / `L`：字母只进入命令行文本，相机不变、面板不开关；
    输入 `:` / `;` / `Space` 也只会进文本（不会重复进 Command 或切模型）。
21. 在 Normal 下拖动鼠标旋转 / 滚轮缩放 / 点击原子拾取仍正常；Command 模式中拖鼠标不旋转、不拾取。

**D. 启动页菜单复用命令表**

22. 无参数启动启动页，选 `Settings` 按 `Enter`：命令行红字 `E: settings panel is available from day 48`，
    仍在启动页；选 `Help`：红字 `E: help panel is available from day 48`，仍在启动页。
23. 选 `Periodic table` / `Molecules` / `Ionic crystals`：分别打开周期表 / Molecules 浮层 / 进入 NaCl
    晶体视图并回到 Normal（与 `:table` / `:molecules` / `:crystal` 行为一致）。

**E. 版本**

24. `./build/molecule_viewer --version` 输出 `Molecule Viewer v0.7.0-alpha3`；
    启动页版本行也是 `v0.7.0-alpha3`。

---

## 11. 验证记录（本沙箱实跑）

- `cmake --build build --clean-first -j2`（全量重编，GNU 14.2.0）：EXIT=0、`0 warning`；
- `ctest --test-dir build --output-on-failure`：5/5 passed（`element_data` 6457、`crystal_data` 48、
  `chemistry_data` 28170、`command` 675、`mode` 18 checks）；
- 30 条 `--dump*` 逐字节回归（对比 D41 基线 `build/regress/d41`）：30/30 matched，0 diff；
- `--dump-cache-stats` exit 0（`misses 118`、`pointers: stable`、`results : all valid`）；
- `--version` → `Molecule Viewer v0.7.0-alpha3`；`--help` 首行一致；
- `scan_zh.py` → `TOTAL 0`；glad include 计数 3；
- GUI 无法在无显示服务器环境自动核对，预期见 §10，由用户自查。

---

## 12. 可复制的 commit 建议

代码提交（main）：

```
feat(ui): stage E day 45 mode state machine, command parser and command table

- add app/mode.{h,cpp}: Mode enum (Startup/Normal/Command/Edit), EscAction /
  EscContext and 7-level decideEsc priority (pure logic, unit tested)
- add app/command.h + command.cpp: line parser (leading ':', trailing '!',
  quotes with spaces, explicit abbrev before unique prefix, ambiguity errors),
  command-name completion, helpText generated from the single table
- add app/command_table.cpp: 27-command single CommandSpec table + pure handlers
  returning CommandAction (file/session, panels/views/atoms, placeholders)
- add ui/command_line.{h,cpp}: CommandLineState, key handling via
  InputQueueCharacters (Tab completion popup, Up/Down history, Ctrl+U/Ctrl+W,
  Backspace repeat, Esc closes popup then cancels), custom input row renderer
- add ui/shell_actions.{h,cpp}: applyCommandAction effects (open/reload file,
  panels, charge, element, view/model/labels/rotate/orbital/cloud/crystal),
  transient panelOrder stack for :close / :only / Esc
- shell.cpp: route Normal keys while shielding frozen input.cpp with
  WantCaptureKeyboard; startup menu reuses command table; draw control panel /
  periodic table / energy diagram / 2D view / molecules again outside Startup
- app_state.h: using ShellMode = app::Mode; ShellState gains commandLine and
  panelOrder; main.cpp passes render::cloudStats() to drawShell
- CMakeLists.txt: add new sources; MV_VERSION_SUFFIX "-alpha3"
- tests: add test_mode (18 checks) and test_command (675 checks) to CTest
```

文档提交（main，可与代码分开）：

```
docs(devlog): day 45 mode state machine and command table principles + progress
```

devlog 分支提交：

```
docs(day45): mode state machine and command table principles + 0.7.0 release notes
```

---

## 13. 预览 tag 节奏：`v0.7.0-alpha3` 及后续建议

- 今天完成后建议用户打 **`v0.7.0-alpha3`**：`CMakeLists.txt` 已是 `project(VERSION 0.7.0)` +
  `MV_VERSION_SUFFIX "-alpha3"`，`--version` 与启动页版本行均为 `v0.7.0-alpha3`；
  `tag` 指向本次 main 的提交（代码 + 文档提交之后的 HEAD）。
- CI 对预发布 tag 会截掉 `-alpha3` 后缀按 `0.7.0` 匹配 `releasenotes/*.md`；D43 / D44 / D45
  三篇的 `version` 都是 `0.7.0`，所以 `v0.7.0-alpha3` 的 Release 正文会**依次拼上 D43 + D44 + D45
  三节**（D43/D44 已随 `v0.7.0-alpha2` 发过一次，属于同一预览版本的累积说明）。
- `build.yml` 只自动把 `-beta` / `-rc` 标为 pre-release，**`-alpha3` 创建后仍需在 GitHub Release
  页面手动勾选 "Set as a pre-release"**（按约束不改 `build.yml`）。
- 后续节奏建议：
  - **D46**（参数补全、Output 浮层、`:dump*`）后：`v0.7.0-alpha4`；
  - **D47**（面板注册表、`Esc` 选择器、旧面板套壳）后：`v0.7.0-alpha5`；
  - **D48**（`hjkl` 旋转、Help / `:set`、响应式）后：功能面基本齐了，适合 `v0.7.0-beta1`
    或 `v0.7.0-rc1`（`-beta` / `-rc` CI 会自动标 prerelease）；
  - **D49 收口**：阶段 E 收口日按现计划把 D43–D49 全部 `releasenotes` 的 `version` 统一回填
    `1.0.0`、清空 `MV_VERSION_SUFFIX`，打 **`v1.0.0`**（UI 完成即 1.0.0）；
    若想先验证再正式，可在 D49 先 `v0.7.0` 再切 `v1.0.0`（但计划口径是直接 1.0.0，由用户拍板）。

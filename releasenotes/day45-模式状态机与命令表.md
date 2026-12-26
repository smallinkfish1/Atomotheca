---
version: 0.7.0
day: 45
title: 第 45 天 · 模式状态机与命令表
---

## 新增

- 新增 `app/mode.{h,cpp}`：`Mode` 四态（Startup / Normal / Command / Edit）与 `Esc` 优先级纯函数
  `decideEsc`（Command 补全 → 取消命令 → 浮层 → 面板 → 取消选中 → Edit 回 Normal → Normal 开选择器 →
  Startup 无操作），**Normal 下 `Esc` 不再退出程序**。
- 新增 `app/command.{h,cpp}` + `app/command_table.cpp`：命令行真正可输入与执行，**单一命令表 27 条**——
  `:open` / `:reload` / `:startup`(`:home`) / `:q` / `:qa` / `:version` / `:help`、`:panel` / `:panels` /
  `:close` / `:only` / `:view` / `:model` / `:labels` / `:rotate` / `:charge` / `:element` / `:table` /
  `:levels` / `:orbital` / `:cloud` / `:crystal` / `:molecules` / `:settings`、`:set`、`:edit` / `:write`（阶段 G 占位）。
  支持前导 `:` 省略、大小写不敏感、双引号含空格、末尾 `!`（`:q!` / `:e!` 等价 `:reload`）、
  显式缩写优先（`o` / `p` / `t` / `lv` / `orb` / `cl` / `cr` / `ch` / `el` / `clo` …）、唯一前缀、
  歧义报错 `E: ambiguous command: pa (panel, panels)`、未知 `E: unknown command: foo`。
- 新增 `ui/command_line.{h,cpp}`：Command 输入框（自绘 `:` + 文本 + 闪烁块光标 + 候选弹窗），
  支持 ASCII 输入、`Backspace` 连删、`Tab` / `Shift+Tab` 命令名补全循环（唯一候选直接填入）、
  `Up/Down` 历史（最近 100 条，相邻去重、进程内不落盘）、`Ctrl+U` 清空、`Ctrl+W` 删词、
  `Esc` 先关补全弹窗再取消整行。
- 新增 `ui/shell_actions.{h,cpp}`：命令动作落地的唯一位置——打开 / 重载文件、文件对话框、
  回启动页、退出（Web 忽略）、开 / 关面板、改电荷（`Fe  charge +1  (26 p, 25 e-)` 回显）、选元素、
  视图 / 模型 / 标签 / 自动旋转、轨道 / 电子云 / 晶体切换；旧面板的临时 `panelOrder` 栈供 `:close` / `:only` / `Esc`。
- 启动页 5 项菜单改为复用命令表执行（与 `:table` / `:molecules` / `:crystal` / `:settings` / `:help` 同一套动作与消息）。
- Shell 每帧按模式路由：Normal 下由 Shell 接管旧快捷键（`Space` / `Tab` / `P` / `L` / `O` / `C` / `V` / `A` / `I` /
  `N` / `E` / `+/-` / Esc），Command 下字母只进输入缓冲、不转相机不拾取；冻结的 `input.cpp` 通过
  `WantCaptureKeyboard` 屏蔽，`Ctrl+O` 仍可用。`app_state.h` 用 `using ShellMode = app::Mode` 兼容旧写法，
  `ShellState` 增 `commandLine` 与 `panelOrder`。
- 控制面板、周期表、能级图、2D 玻尔视图、Molecules 面板重新接回绘制（启动页不画）；
  `main.cpp` 改传 `render::cloudStats()` 给 `drawShell`。
- 新增 CTest 两组：`test_mode`（18 checks，Esc 优先级 / 模式名 / 枚举值）与
  `test_command`（675 checks，表完整性、解析、各命令动作与错误消息、补全、`helpText`）。

## 改进

- Command 从 D44 的「只能看到琥珀色 `:`」升级为真正可用输入框：执行成功绿字回显 / 失败红字
  `E: ...` 并留在当前模式；开始改字自动收起旧消息；空行回车直接回原模式。
- `Esc` 逐层可预期：取消选中 → 关最上层普通面板 → 无叠层无选中时打开选择器占位
  （命令行显示 `Panels & Views switcher is coming on day 47`），启动页 `Esc` 无操作。
- 版本后缀改 `-alpha3`：`--version` 与启动页版本行均为 `v0.7.0-alpha3`（预览 tag `v0.7.0-alpha3` 待用户打）。

## 修复

- 无。

## 已知限制

- 补全只到命令名，参数补全（元素 / 面板 / 形状 / 文件路径 / `:set` 键）属 D46；Output 浮层与 `:dump*` 属 D46。
- `:help`、`:panels`、`:set`、`:settings` 与 Help / Settings 面板、`Panels & Views` 选择器分别占位到 D47–D48；
  `:edit` / `:write` 返回 `E: editor is available in stage G`；Normal 下 `h/j/k/l` 旋转在 D48。
- 命令行无左右光标移动 / 中间插入，仅支持 ASCII 32..126；`:` 键位按 US 布局的 `;` 键识别。
- 文件行数超出计划预估：`ui/shell.cpp` 508 行（预算 ≤ 420）、`app/command.cpp` 352 行（≤ 300）、
  `app/command_table.cpp` 445 行（≤ 260），功能无碍，D46 / D47 继续拆分整理。
- Web 改动仍冻结未构建验证；Web 下 `:open` 无参提示不支持文件对话框、`:q` 不关页面。
- 本次 tag `v0.7.0-alpha3` 仍为阶段 E 预览（`version` 填 `0.7.0`，Release 正文含 D43 + D44 + D45 三节），
  阶段 E 收口日 D49 统一回填 `1.0.0`；`-alpha3` 需在 GitHub Release 页面手动勾选 Pre-release。
- 无显示服务器环境未自动截屏，GUI 预期结果见原理文档 §10，请自行启动核对。

# Atomotheca

用 C++17 + OpenGL 3.3 实现的结构化学、原子与有机化合物分子 3D 可视化程序。内置 **Atomotheca 原子典**：
收录 118 种元素（H–Og，1–7 周期），支持元素周期表、电子排布、2D 能级图 / 玻尔视图、3D 原子模型、
离子晶体与电子跃迁演示；分子模型支持**球棍模型**与**空间填充模型**切换，可从 `.mol` / `.pdb` 文件加载分子，
并支持点击原子查看键长与键角。

元素静态数据来自 `assets/data/elements.json`（schema v2，118 个元素 + 20 个元素的基态排布例外补丁），
电子排布、常见离子与跃迁参考由 `src/chemistry/` 的纯化学规则引擎按 Aufbau 顺序计算，不把排布式硬编码进代码。

> 打算改代码或接手这个项目？先读 **[AGENTS.md](AGENTS.md)**（文档地图与开工规则）与
> **[HANDOVER_REPORT.md](HANDOVER_REPORT.md)**：构建命令、架构铁律、当前状态、技术债与踩过的坑从那里进入；
> 旧计划原文归档在 `devlog/archive/`。每日实现原理、截图与发布说明在 **[devlog 分支](https://github.com/smallinkfish1/Atomotheca/tree/devlog)**。

## 功能

- 球棍模型 / 空间填充模型，一键切换
- 轨道相机：鼠标拖拽旋转、滚轮缩放
- CPK 元素配色 + Blinn-Phong 光照（双光源）
- 读取 `.mol`（V2000）与 `.pdb` 文件，无键表时按共价半径自动推断
- 自动居中、按分子大小自动适配相机
- Dear ImGui 控制面板：模型、半径、光照、背景实时调节
- **Vim 式 Shell（阶段 E 进行中，D43–D45；预览版 `0.7.0-alpha3`）**：3D 视口全屏、无顶栏 / 侧栏，底部固定两行——32 px 状态栏（`-- NORMAL --` / `-- STARTUP --` / `-- COMMAND --` 模式块、文件名 / 原子数 / 键数或启动页 `Atomotheca`、右侧 `3D/2D` 与缩放百分比）与 30 px 命令行（提示 / 状态消息 / 命令 `:` 输入框）；无文件参数启动进入启动页（`ATOMOTHECA` 标题、`~` 列、5 项菜单：Periodic table / Molecules / Ionic crystals / Settings / Help，支持 `j/k`、`Enter`、`1–5`、`:` 与鼠标），带文件参数直接进入 Normal；统一深色主题 `#0D1118` 与方角细边框样式；`Molecules` 浮层可浏览 `assets/` 示例（`.mol` / `.pdb`）并加载或打开文件；**Command 模式可输入并执行 27 条命令**（文件 / 面板 / 视图 / 电荷 / 元素 / 轨道 / 电子云 / 晶体等），支持 Tab 命令名补全弹窗、Up/Down 历史、`Ctrl+U` / `Ctrl+W`、`Esc` 逐层退出；`Esc` 优先级状态机（取消选中 → 关最上层普通面板 → Normal 打开选择器占位；不再退出程序，退出用 `:q`）
- 点击原子高亮并显示标签，测量键长与键角
- **元素数据库（Atomotheca）**：118 个元素（H–Og，1–7 周期）的静态数据由 `assets/data/elements.json`（schema v2）驱动，
  电子排布、壳层与常见离子由 `src/chemistry/` 规则引擎现算（Aufbau 顺序、20 个元素的例外补丁、泡利 / 洪特轨道展开），
  含电负性、共价半径、范德华半径、氧化态与 Shannon 六配位离子半径
- **元素周期表面板**：18 族 × 7 周期主表 + 镧系 / 锕系两行（118 格），按元素分类着色；点击查看完整静态属性（英文名、电负性、共价 / 范德华半径、氧化态）与排布式，并用氧化态按钮切换离子
- **2D 能级图**：按能量高低画出每个亚层的轨道方框与自旋箭头，4s 在 3d 下方，一眼看出填充顺序；
  覆盖全部 118 元素（s/p/d/f 分别 1/3/5/7 个框，f 区可纵向滚动并自动定位到最高占据亚层）；
  可点击空亚层触发电子跃迁
- **3D 轨道形状**：半透明的 s 球、p 哑铃，以及五个 d 轨道（四瓣梅花与 `d_z2` 的「两瓣 + 腰环」）；
  亚层列表来自引擎（当前原子的有电子亚层，默认价层，可展开全部亚层）；
  形状由球谐函数的角向部分 `r = |f(方向)|` 直接算出，边缘带 Fresnel 高光，可旋转观察
- **电子云点云**：按概率密度 `ρ = |R_nl(r)·Y(方向)|²` 撒点，n 取 1–6、角向取 s / p / d；
  `2s` 是「核心 + 空壳 + 外层」、`3s` 三层、`6s` 六层，径向节面数正好 `n − l + 1` 层减一；
  按波函数符号染色（红 `+` / 蓝 `−`），节面自己就是颜色分界
- **2D 玻尔视图**：按壳层画核与同心圆，每层按电子数均匀放点；支持离子电荷与 2D / 3D 切换（`V`）
- **3D 原子模型**：质子 / 中子组成的核 + 半透明电子壳层与层上的电子（`A`；`N` / `E` 分别开关核与壳层）
- **离子晶体**：NaCl 岩盐结构（支持 1×1×1 到 3×3×3 复制），按 Shannon 六配位半径保持真实离子比例
- **电子跃迁演示**：在能级图点最高占据亚层上方的空轨道激发单个电子，演示吸收 / 回落 500 ms 过程；
  类氢体系用 Rydberg 公式，其余查 `assets/data/transitions.json` 的示意谱线，光子颜色随波长变化
- **命令行数据验证**：`--dump*` 在无显卡环境下输出元素报告、周期表、能级图、壳层、3D 原子模型、晶体、跃迁与轨道 / 电子云自检，
  `--dump-cache-stats` 校验配置缓存命中与指针稳定；另有 CTest 5 组单元测试（数据层 3 组 + 命令表 / 模式状态机 2 组）

<!-- 截图见 devlog 分支 screenshots/，例如 day24-3D原子模型-铁.png -->

## 操作

> **阶段 E 进行中（D45）**：外壳已切到 Vim 式 Shell，无参数启动显示启动页、带文件参数直接进入 Normal；底部命令行已可输入并执行第一批 27 条命令（Normal / 启动页按 `;` 即 `:` 键进入 Command，`Esc` 逐层退出）；控制面板、周期表、能级图、2D 玻尔视图与 Molecules 已接回绘制，轨道 / 电子云控制项仍在 Control Panel 中，独立面板壳与 `Esc` 选择器在 D47；命令行参数补全与 Output 浮层在 D46，`hjkl` 旋转、Help 与 `:set` 在 D48。Normal 下 `Esc` 已不再退出程序：取消选中 → 关闭最上层普通面板 → 无面板时提示选择器将在第 47 天接入；退出请用 `:q` / `:qa`。

### 启动页（不带文件参数启动时）

- **`j` / `k`**：菜单光标下移 / 上移（循环）
- **`Enter`**（含小键盘）：打开当前选中项
- **`1`–`5`**：直接打开对应菜单项
- **`;`**（即 `:` 键位）：进入 Command 态，可输入命令（`Esc` 返回启动页）
- **鼠标移动**：光标跟随指针（仅在鼠标移动时改变）；**左键点击**菜单项打开
- 启动页期间旧快捷键（`P` / `V` / `Esc` 等）与相机拖拽被屏蔽，不会误改状态或关窗口
- 菜单动作：Periodic table 打开周期表、Molecules 打开示例浮层、Ionic crystals 切换 NaCl 晶体视图（均进入 Normal）；
  Settings / Help 暂在命令行显示 `E: settings panel is available from day 48` / `E: help panel is available from day 48`（仍在启动页）

- **鼠标左键拖拽**：旋转视角
- **鼠标左键单击**：选中原子（高亮 + 标签）
- **Shift + 左键单击**：追加选中第二个原子
- **点击空白处**：取消选择
- **滚轮**：缩放
- **空格键**：切换球棍模型 / 空间填充模型
- **Tab 键**：显示 / 隐藏控制面板
- **P 键**：显示 / 隐藏元素周期表
- **L 键**：显示 / 隐藏能级图
- **O 键**：显示 / 隐藏 3D 轨道形状
- **C 键**：显示 / 隐藏电子云
- **V 键**：切换 2D 玻尔视图 / 3D 视图
- **A 键**：显示 / 隐藏 3D 原子模型（核 + 电子壳层）
- **N 键**：显示 / 隐藏 3D 原子模型中的原子核
- **E 键**：显示 / 隐藏 3D 原子模型中的电子壳层
- **I 键**：显示 / 隐藏离子晶体（与 3D 原子模型互斥）
- **`+` / `-` 键**：当前原子电荷 +1 / −1（周期表元素选择、能级图、2D 玻尔视图、3D 原子模型同步）
- **Esc 键**：取消选择（没有选中时退出）

### 命令行（Command 模式）

在 Normal 或启动页按 `;`（即 `:` 键位）进入 Command：模式块变 `-- COMMAND --`，命令行行显示琥珀色 `:` 与闪烁块光标，输入后按 `Enter` 执行；`Esc` 有补全弹窗时先关弹窗，否则取消输入并回到进入前的模式。执行成功在命令行显示绿色回显，失败显示红字 `E: ...` 并留在当前模式（继续打字即收起旧消息）。

输入键位：ASCII 字符直接输入；`Backspace` 删除（可按住连删）；`Tab` / `Shift+Tab` 补全命令名并在候选间循环（唯一候选直接填入并补一个空格，多候选在命令行上方弹出最多 8 行）；`Up` / `Down` 翻阅最近 100 条历史（进程内保存，不写磁盘）；`Ctrl+U` 清空整行；`Ctrl+W` 删除前一个词。当前不支持左右移动光标 / 中间插入。

第一批 27 条命令（支持省略前导 `:`、命令名大小写不敏感、参数用双引号包裹空格；末尾 `!` 先接受并忽略，`:e!` 等价 `:reload`；显式缩写优先于唯一前缀，前缀歧义报 `E: ambiguous command: pa (panel, panels)`）：

| 分类 | 命令 |
|---|---|
| 文件 / 会话 | `:open`（`:o`，无参弹文件对话框，带路径直接加载）、`:reload`、`:startup`（`:home`，回启动页）、`:q` / `:qa`（`:qall`，退出；Web 忽略）、`:version`（`:ver`）、`:help`（`:h`，D48 占位） |
| 面板 / 视图 / 原子 | `:panel`（`:p`，`control` / `periodic` / `levels` / `orbital` / `cloud` / `molecules`）、`:panels`（D47 占位）、`:close`（`:clo`）、`:only`、`:view <3d\|2d>`、`:model <ball\|space>`、`:labels <all\|selected\|off>`、`:rotate [on\|off]`、`:charge`（`:ch`，`<+n\|-n\|0>`，裸 `0` 归零、`±n` 为增量）、`:element`（`:el`，`<sym\|Z>`）、`:table`（`:t`）、`:levels`（`:lv`，`[sym]`）、`:orbital`（`:orb`，`<shape>`，如 `pz` / `dxy` / `dz2`）、`:cloud`（`:cl`，`[n orbital]`，如 `2p` / `3dz2`）、`:crystal`（`:cr`，`[name]`，默认当前 / `nacl`）、`:molecules`（`:mol`）、`:settings`（D48 占位） |
| 设置 | `:set`（D48 占位） |
| 编辑器（阶段 G） | `:edit`（`:e`）、`:write`（`:w`），返回 `E: editor / write is available in stage G` |

示例：

```text
:charge +1                       # 回显 Fe  charge +1  (26 p, 25 e-)，电荷同步到周期表 / 能级图 / 2D / 3D
:charge 0                        # Fe  neutral  (26 p, 26 e-)
:open assets/water.mol           # 加载水分子并回到 Normal
:table                           # 打开周期表（或 :molecules / :crystal nacl / :levels U）
:orbital pz                      # 显示 p_z 轨道形状；:cloud 3dz2 显示 3d_z2 电子云
:foo                             # E: unknown command: foo（红字，留在 Command）
:pa                              # E: ambiguous command: pa (panel, panels)
:edit                            # E: editor is available in stage G
:startup                         # 回到启动页
:q                               # 退出（Esc 在 Normal 无面板无选中时不再退出程序）
```

`Esc` 优先级（高 → 低，命中即停）：Command 补全弹窗 → 取消命令输入 → 关闭浮层（Output / 选择器，D46–D47）→ 关闭最上层普通面板 → 取消原子选中 → Edit 回 Normal（阶段 G）→ Normal 打开 Panels & Views 选择器（D47 接回，现在提示 `Panels & Views switcher is coming on day 47`）→ Startup 无操作。

### 打开分子文件

四种方式任选：

- 在启动页打开 `Molecules` 菜单（`2` 或选中后 `Enter`），从列表选择 `assets/` 示例，或点 `Open .mol / .pdb ...`（桌面版）
- 把 `.mol` / `.pdb` 文件**拖拽**到窗口中
- 点击控制面板的 `Open .mol / .pdb ...`
- 按 `Ctrl+O`

## 测量

选中原子后，控制面板的 **SELECTION** 区会显示：

- 选中 **1 个**原子：元素、序号、坐标、邻居数、所有**键长**、两两**键角**
- 选中 **2 个**原子：两者**距离**；若有共同邻居，还会给出**键角**

验证示例：

- 甲烷：C–H 键长 1.090 Å，键角 **109.5°**（正四面体）
- 苯：C–C 键长 1.390 Å，C–H 1.080 Å，键角 **120.0°**（平面正六边形）

## 控制面板

按 `Tab` 打开（默认关闭）；可实时调节，改完立即生效，无需重新编译：

- **MOLECULE**：文件名、原子数、键数、分子半径；打开 `.mol` / `.pdb` 文件
- **SELECTION**：选中原子的元素、坐标、键长、键角
- **DISPLAY**：球棍 / 空间填充切换、半径缩放、选中 / 全部原子标签开关、周期表与能级图开关
- **ATOM MODEL (3D)**：3D 原子模型开关、原子核 / 电子壳层分别开关，以及 `p + n` 与壳层电子数摘要
- **IONIC CRYSTAL**：晶体选择、复制次数（1–3）、离子半径缩放（0.35–1.10×）、离子数与最近邻摘要
- **ORBITAL SHAPE**：亚层下拉框（来自引擎，默认价层 / `All subshells`，标签如 `3d (6 e-)`）、按 l 过滤的九种形状下拉框（s / p / d）、不透明度、是否隐藏分子
- **ELECTRON CLOUD**：主量子数 `n`（1–6）、角向部分（s / p / d）、点数（1 万–20 万）、点径、不透明度、重新采样、是否隐藏分子
- **ANIMATION**：自动旋转开关与转速
- **LIGHTING**：环境光、高光强度、光泽度、补光强度与重置
- **BACKGROUND**：背景颜色与重置
- **ELEMENT LEGEND**：当前分子中各元素的配色与半径图例
- **KEYBOARD & MOUSE**：快捷键速查表

面板标签为英文：ImGui 内置字体不含中文字形，需要中文界面要自行加载中文字体文件。

## 元素周期表

按 `P` 键，或勾选控制面板里的 `Periodic table`。它是右侧的一个独立窗口，可以拖动、可以缩放。

- 18 族 × 7 周期主表 + 底部镧系（57–71）/ 锕系（89–103）两行，共 118 格；顶部有 1–18 的族号表头，每格底色按分类着色，左上角是原子序数、中间是元素符号
- 第 6、7 周期第 3 列是占位格 `57-71` / `89-103`，点击分别选中 La / Ac；f 区 30 个元素排在下方两行，行首标 `6*` / `7*`
- 格子尺寸随窗口宽度自适应（最大 32 px，最小 14 px）；宽度低于 20 px 时只显示元素符号、隐藏原子序数；窗口拖得过窄时出现横向滚动条
- 悬停格子显示英文名、原子序数、周期、区块与分类
- 第 2、3 周期的 3–12 族本来就是空的：那一层没有 d 轨道，不是数据缺失
- 数据已收录全部 118 个元素（H–Og，周期 1–7）；淡灰空框表示「真实存在但数据库没收录」，当前 118 个已全覆盖，所以不会出现
- 点任一格，下方详情区显示完整静态属性：英文名、原子序数、原子量、中子数、周期 / 族 / 区块 / 分类、电负性（Pauling）、
  共价半径、范德华半径、常见氧化态；缺失值显示 `-`（如 He 的电负性、部分元素的半径）
- 再往下是当前电荷对应的电子数与排布式，以及壳层分布 `shells …`
- 排布式下面若多出一行 `fill order`，说明填充次序与书写顺序不同（如 Fe 是 `4s2 3d6` 而不是 `3d6 4s2`；只在原子状态显示）
- `Atom` / `Fe2+` / `Fe3+` … 按钮（标题 `Common oxidation states (ionic schematic)`）由元素的 `common_oxidation_states` 生成，
  切换离子后排布式、电子数按引擎重新推算；若该离子在 `common_ions` 登记了正的 Shannon 六配位半径，还会显示
  `ionic radius  … pm   (Shannon 1976, CN=6)`（如 Fe3+ 为 64.5 pm）
- 没有列出常见氧化态的元素（He / Ne / Ar / Mt / Ds / Rg / Nh / Mc / Lv / Ts / Og）只有 `Atom` 与灰字 `(none listed)`；
  氧化态按钮只是示意，不要求 `common_ions` 登记了对应半径（如 Cr6+ 有按钮但无半径可显示）
- 用键盘 `+` / `-` 可以设置电荷（夹紧范围 −4 … Z）；只有正好等于某个常见氧化态时对应按钮才高亮；
  引擎支持的电荷绝对值上限是 8：`|charge| > 8` 或正电荷超过电子总数时详情区用红字显示
  `invalid: …` 与当前电子数 / 电荷（如 Fe 连按 9 次 `+` 显示 `invalid: charge 9 is out of supported range [-8, 8]`），
  能级图清空不再绘制，其余面板不崩

## 能级图

按 `L` 键，或勾选控制面板里的 `Energy levels`。窗口跟随周期表的当前选择 —— 点周期表里的 Fe，这里立刻变成铁的；点 `Fe3+`，能级图也跟着变。

> 默认是关闭的：默认窗口 1100×700 放不下「控制面板 + 周期表 + 能级图」三块，同时开必然重叠。需要时按 `L`，窗口可以拖到任意位置。

- 纵轴没有数值刻度，只表示 **能量的先后次序**：越往上能量越高、越晚填
- **4s 画在 3d 下方**，因为 Madelung 规则下 4s（n+l=4）先于 3d（n+l=5）填充
- 每个方框是一个轨道，↑ 蓝、↓ 橙；成对的电子挤在一个框里
- 电子按**洪特规则**分布：同一亚层里先各占一个轨道、自旋平行，占满才配对
- 右侧 `6/10` 是该亚层的电子数 / 容量
- 只剩空位时（如 Ca 的 3d），上方会出现一个淡色空层并标注 `next to fill` —— 表示「下一个电子填这里」
- 最高占据亚层之上还会按 Madelung 顺序补出前 3 个空亚层（标注 `excitation target`），它们可以点击用来激发电子
- 鼠标悬停某一行，整行高亮并显示该亚层的电子数与轨道数（s / p / d / f 分别为 1 / 3 / 5 / 7 个框）
- **全部 118 个元素都能画**：行严格按 `AufbauOrder` 的 `rank` 升序排列（4f 在 5d 下、5f 在 6d 下）；f 亚层有 7 个框
- 行数多于可见高度时，能级画布内有纵向滚动条（800×600 下可见约 9 行）；切换元素或电荷后自动滚到最高占据亚层（HOMO）附近

**为什么 Fe²⁺ 是 3d⁶ 而不是 3d⁴4s²**：能级图上看得最清楚 —— 4s 是最外层，电离时先丢 4s 的电子。所以切到 `Fe2+` 时，4s 那一行变成 `0/2`，3d 仍是 `6/10`。

**电子跃迁**：点击最高占据亚层上方的空轨道方框即可激发一个电子（与 2D / 3D 视图共用同一份状态）：

- 吸收阶段 500 ms：向上虚线箭头，起点少一个电子、目标层多一个电子
- 回落阶段 500 ms：向下实线箭头，目标层恢复为空
- 底部显示光子色块、`ABSORB` / `EMIT`、两个亚层名、能量 eV、波长 nm、波段名与是否可见光；
  不可见光（<380 nm 或 >780 nm）用白色表示光子颜色
- 类氢体系（H、He⁺、Li²⁺ 等净电子数为 1 的离子）用 Rydberg 公式计算；其余元素查 `assets/data/transitions.json` 的示意谱线
- 查不到参考波长时只给出提示、不画假箭头；再次点击会替换当前跃迁，切换元素 / 电荷时自动取消

## 轨道形状

按 `O` 键，或勾选控制面板里的 `ORBITAL SHAPE → Show in 3D view`。轨道画在分子中心，尺寸跟分子半径成比例。

面板先列当前原子的**亚层**下拉框（数据来自 `chemistry` 引擎的 `subshells`，与能级图同一份）：

- 默认只列**价层**：最大占据主壳层 `n`；该壳层有 d/f 占据时只列该层 d/f（Fe²⁺ 只列 `3d`），
  否则列该层 s/p（Fe 列 `3d (6 e-)` / `4s (2 e-)`，O 列 `2s` / `2p`），
  另加部分填充的 d/f 以及紧邻外层的 d/f（Cu `3d10 4s1`、U `5f3 6d1 7s2`）
- 勾选 `All subshells` 列出全部有电子的亚层（Fe 可见 `1s`…`4s`）；阳离子被剥空的亚层不列
- 每个选项显示 `3d (6 e-)` 这样的标签；切换元素 / 电荷后若选中的亚层不存在，自动回退到价层第一个（优先 s/p/d）
- 选中的亚层决定角向 `l`，形状下拉只列同 `l` 的形状（s 1 种 / p 3 种 / d 5 种）；
  选到 f 亚层时提示 `f shape not implemented yet`，3D 视图也不绘制（f 形状尚未实现，见 `devlog/archive/backlog.md`）

选中的 `(n, l)` 存在 `ui::OrbitalState`，不进 `app::AtomState`。

面板里还是一个下拉框，九种形状（全部 ASCII 命名，因为 ImGui 默认字体不含上标）：

| 形状 | 角向部分 | 长什么样 | 颜色 |
|---|---|---|---|
| `s` | `1` | 一个球 | 中性青 |
| `p_x` / `p_y` / `p_z` | `\|x\|` / `\|y\|` / `\|z\|` | 两个相切的球（哑铃） | 红 / 绿 / 蓝 |
| `d_xy` | `\|2xy\|` | 四瓣梅花，瓣在对角线上 | 紫 |
| `d_yz` / `d_xz` | `\|2yz\|` / `\|2xz\|` | 同上，转到 y-z / x-z 平面 | 青 / 橙 |
| `d_x2-y2` | `\|x²−y²\|` | 四瓣梅花，瓣在 x、y 轴上 | 洋红 |
| `d_z2` | `\|(3z²−1)/2\|` | 两极两瓣 + 赤道一圈腰环 | 黄 |

- 半透明，边缘比中心更不透明（Fresnel），所以看起来像「一层壳」而不是塑料片
- 默认会隐藏分子 —— 半透明轨道套在原子上基本看不清形状；想看「轨道包住原子」就取消 `Hide molecule`
- 自动旋转打开时，轨道跟着一起转

**画的是角向部分，不是电子云。** 所有形状都是同一句话：`r = |f(方向)| × extent`。

- `s` 的 f 是常数 → 球。
- `p` 的 f 正比于 cos θ，而 `r = |cos θ|` 在极坐标里**恰好**是「半径 R/2、球心在 ±R/2 的两个相切球」
  —— 所以 s / p 用两个 `generateSphere` 平移就是精确结果，没有手工造型。
- `d` 没有这种巧合，代码真的按球谐函数把一个 96×48 的球面做径向变形；
  法线用隐函数 `F(p) = |p| − f(p̂)·extent` 的梯度（中心差分）算，再按三角形自动定向绕序。

`d_z2` 的节面是两个圆锥（半顶角 54.7°）而不是平面，所以它长得和另外四个不一样：
`|z| > 1/√3` 的地方是两瓣，赤道带是半径只有一半的腰环。

**注意这只是角向部分**：`1s` / `2s` / `3s` 的形状完全一样（都是球），因为径向部分被丢掉了。
要看「多大、分几层」，得看下面的电子云。同一个轨道的相邻瓣在物理上相位相反（+ / −），
这里整形状同色，只表达「长什么样、朝哪摆」。

## 电子云

按 `C` 打开控制面板里的 `ELECTRON CLOUD` 段。选主量子数 `n`（1–6）和角向部分（s / p / d），
就能看到这个轨道**真实的概率分布**。

| 控件 | 作用 |
|---|---|
| `n` | 主量子数，决定「多大、几层」 |
| `Orbital` | 角向部分，决定「什么形状」；`l ≤ n−1`，所以 `2d` 这种组合不会出现在列表里 |
| `Points` | 点数（1 万–20 万）。少了像散沙，多了糊成一团 |
| `Point size` | 点直径，占云半径的百分比 |
| `Opacity` | 单点不透明度 |
| `Resample` | 换一套随机点（种子 +1）；同一套参数永远长一样 |
| `Hide molecule` | 画云时隐藏分子（默认开） |

**它画的不是形状，是概率。** 每个点都是一个「可能找到电子的位置」，
点的疏密就是概率密度：

```text
ρ(r, 方向) = |R_nl(r) · Y(方向)|²
```

- `1s`：一个球，最密的球壳在 `r = 1 a₀`（不是原点 —— 原点的球壳面积是 0）。
- `2s`：密实的核心 + **一圈空壳（r = 2 a₀）+ 外层**。`1s` 和 `2s` 的差异全在径向。
- `3s`：三层，两个空壳在 `1.90 / 7.10 a₀`；`6s` 六层，五个空壳。
- 空壳的位置满足 `径向节面数 = n − l − 1`，这是可以对着课本核的硬数字。

点的颜色表示**波函数的符号**：红 `ψ > 0`、蓝 `ψ < 0`。所以节面不用画线，
它自己就是颜色分界 —— `3s` 的三层是红-蓝-红，`2p_z` 的上下两瓣一红一蓝。

关于两件容易误会的事：

- **尺寸归一过**。`1s` 的真实 98% 半径是 3.8 a₀，`6s` 是 84.4 a₀，差 22 倍；
  按真实比例画 `1s` 会变成一个像素点。所以 3D 里统一缩放到分子尺度，
  真实半径显示在面板上（`mean r … a0   r98 … a0`）。
- **沿轴观察会混色**。前后两瓣投在同一片像素上时，红 + 蓝 = 紫。
  这是体积渲染的固有现象，转个角度就分开了。

现在的径向函数是**氢样**的（`Z = 1`、`a₀ = 1`），没有屏蔽效应和相对论修正，
也没有自旋。所以准确的标题是「氢样轨道的概率密度」，不是「这个元素的电子云」。

## 2D 玻尔视图

按 `V` 键打开 / 关闭 `Atom (2D)` 窗口（默认位于右下角，可拖动）。视图全部由 ImGui 的 `ImDrawList` 直接绘制，
不创建任何 3D 网格；切换 2D / 3D 不会重建 GPU 资源。窗口里的 `2D` / `3D` 单选按钮与 `V` 键等效。

- 核：质子以六方密堆排列（最多画 40 个质子点）；更重的元素（Z > 40）退化为实心圆并在中心显示原子序数
- 壳层：每个电子层画一个同心圆，层半径从「核外一点」到最外层等距分布（不是 n² 比例）；
  最外层圆环与电子用暖黄色突出，内层用冷蓝色
- 电子：每层按电子数在圆周上均匀撒点，相邻层错开起始角度；每层沿对角线在外侧标注该层电子数
- 底部显示离子标签与电子数、`Z` / 质量数 `A`（p + n）、引擎算出的 `shells` 字符串与当前电荷；
  `+` / `-` 会同步修改电荷，3D 原子模型与周期表详情立即跟着变
- 正在演示电子跃迁时，吸收阶段目标层与跳过去的电子用光子颜色高亮，并在底部显示 `excited` / `falling`、亚层跃迁与波长
- 与 `--dump-shells`、3D 原子模型读的是同一份 `ElectronConfigResult.shellElectrons`

## 3D 原子模型

按 `A` 键（或控制面板 `ATOM MODEL (3D)` 复选框）打开 / 关闭。默认关闭，启动时看到的是分子，不是原子模型。
模型和离子晶体互斥（打开一个会自动关掉另一个），启用时分子自动隐藏；`V` 键可切换到 2D 玻尔视图。

- 原子核：质子（红）与中子（灰）以确定的格点排列在核内，核半径随质量数 `A` 的立方根缩放并做了压缩
  （显式示意，不做真实比例）
- 电子壳层：半透明球壳（背面 / 正面两趟绘制，Fresnel 边缘），每层按电子数在球面上放电子 —— 内层冷蓝、最外层暖黄
- `N` 键单独开关原子核、`E` 键单独开关电子壳层（两者不能同时关闭）
- 电荷随周期表选择或 `+` / `-` 同步；层数与每层电子数始终与 2D 视图、`--dump-shells` 一致
- 回落阶段，电子落回的那一层壳会用光子颜色短促闪光（`flash` 在 500 ms 内衰减）
- 构建结果可用 `--dump-atom3d` 核对：核子数、每层半径 / 电子数、不透明与半透明批次的 draw call 数

## 离子晶体

按 `I` 键（或控制面板 `IONIC CRYSTAL` 复选框）打开 / 关闭，与 3D 原子模型互斥。
晶体清单来自 `assets/data/crystals/index.json`，目前内置 **NaCl（岩盐结构，rock-salt）**：

- 晶格常数 `a = 564 pm`，每个晶胞 4 个 Na⁺ 与 4 个 Cl⁻（共 8 个位点，沿棱方向错开半个晶胞）
- 离子半径使用 Shannon 六配位值：Na⁺ 102 pm、Cl⁻ 181 pm，保持真实比例；
  最近邻 Na⁺–Cl⁻ 距离 `a/2 = 282 pm`，配位数 6
- 控制面板可调晶体、复制次数（1 → 1×1×1 共 8 个离子，2 → 2×2×2 共 64 个，3 → 3×3×3 共 216 个）与
  离子半径缩放（0.35–1.10×；调小可看进晶格内部）
- 所有离子球合在一个不透明批次里一次 draw call 画完；面板显示离子总数与最近邻距离 / 配位数
- `--dump-crystal nacl` 打印同一份构建结果：晶格、位点、物种半径、最近邻壳层表与世界尺度

## 电子跃迁

在能级图里点击最高占据亚层上方的空轨道即可触发一次单电子激发演示。实现分两层：
`app::ExcitationState` 只记录时间与跃迁参数，2D 玻尔视图、3D 原子模型与能级图读同一份状态。

- 只允许单电子跃迁，源固定为 HOMO（最高占据亚层）；任何时刻最多一条跃迁，再点击会替换旧的
- 时间线：吸收 500 ms（电子从 HOMO 跳到目标亚层）→ 回落 500 ms（落回 HOMO）→ 自动清空
- 2D 玻尔视图中电子真的「跳层」并染成光子色；3D 原子模型中回落时被落回的壳层闪一下；
  能级图里画向上虚线 / 向下实线箭头并显示光子色块、`eV`、波长与波段
- 参考波长：类氢体系（净电子数 = 1：H、He⁺、Li²⁺）按 Rydberg 公式计算；其余查 `assets/data/transitions.json`
  （7 条示意谱线：He、Li、O、Na、Mg、K、Ca；数值仅供演示，不是光谱数据库）
- 可见光按波长映射到颜色（645–780 nm 为纯红，656 nm 的 H-alpha 是红色）；不可见光（<380 nm 或 >780 nm）用白色表示
- 换元素或电荷后旧跃迁因不匹配自动失效；`--dump-transition` 可打印参考波长表

## 技术要点

**几何与渲染**

- 球体采用 **UV 球（经纬球）** 参数化生成，通过分段数控制精度
- 圆柱键默认沿 Y 轴生成，用缩放 → 旋转 → 平移的顺序摆放到两原子之间
- 圆柱对准两原子用**点积求角度、叉积求旋转轴**
- 同一份网格通过 Model 矩阵复用，渲染不同大小的原子与不同长度的键
- 3D 原子模型与离子晶体把核子 / 电子 / 离子打包成球实例，每类场景一个不透明实例化批次提交

**光照**

- **Blinn-Phong 光照**：环境光 + 漫反射 + 镜面高光
- **双光源**（主光 + 补光），避免暗部死黑
- **CPK 配色**，并针对深色背景做亮度适配

**深度与遮挡**

- 开启背面剔除，三角形绕序统一为"从外看逆时针"
- 原子按相机距离排序绘制，缓解穿插造成的 Z-fighting
- 深度缓冲请求 24 位

**半透明（轨道形状）**

- 渲染拆成两个阶段：先不透明（原子、键），再半透明（轨道）。顺序不能反
- 透明物体按**瓣心**到相机的距离从远到近排序（整个形状只用一个中心排不出两瓣的先后）
- 画透明时关掉**深度写入**但保留深度测试：不被原子遮挡，同时自身各层都能画上
- 每一瓣分两次画（先背面、后正面），只画正面会变成一块扁平色块
- 结束必须还原 `glDepthMask(GL_TRUE)`、`glDisable(GL_BLEND)`、`glCullFace(GL_BACK)`，否则下一帧的遮挡关系会时好时坏
- 透明度用 Fresnel 而不是常数：`alpha = base + pow(1 - |N·V|, 2.5) × 0.55`，边缘更实、中心更透
- 背面要翻法线（`if (!gl_FrontFacing) N = -N;`），否则内壁发黑
- p 的网格是两个 UV 球平移拼成，索引偏移必须在追加顶点**之前**算好（`base = vertices.size() / 6`）
- 3D 原子模型的同心电子壳层复用同一个半透明着色器：alpha 0.04 + Fresnel rim 0.45，背面 / 正面两趟，避免多层叠加成一颗灰球

**分子数据**

- 自行实现 `.mol`（V2000）与 `.pdb` 解析器，无第三方依赖
- PDB 的 `CONECT` 双向冗余会被去重
- 无键表时按**共价半径**自动推断化学键
- 加载后按包围盒中心自动居中，并按分子半径自动适配相机距离

**元素数据与化学引擎（Atomotheca）**

- 元素静态数据、例外补丁与晶体 / 跃迁数据全部外置到 `assets/data/*.json`，C++ 里不硬编码大段化学数据；
  `assets/data/elements.json`（schema v2）由 `.dev/build_elements.py` 生成，改数据应改脚本后重跑
- schema v2 结构：`{ schemaVersion: 2, elements: [...], exceptions: { "Z": [{ n, l, electrons[, note] }] } }`；
  每个元素含 `Z / symbol / name_en / name_cn / period / group / block / atomic_mass / neutron_count / cpk_color`、
  可空的 `electronegativity / covalent_radius / vdw_radius`、`common_oxidation_states` 与 `common_ions`（`charge / radius_pm / name_zh`）
- 118 个元素覆盖 1–7 周期；20 个元素有基态排布例外补丁（如 Cr `3d⁵4s¹`、Cu `3d¹⁰4s¹`，Lr 的补丁带 `note`）；
  `period / group / block` 由 Z 推导，分类由 `ElementDatabase::categoryOf()` 推导；f 区两行目前用 `group = 3` 占位
- 加载时逐字段校验，报错定位到字段 / 下标，异常数据直接拒绝；缺失值解析为 `std::optional`，`--dump` 显示 `-`
- `AufbauOrder` 按 Madelung 规则（n+l 小者先，再按 n）生成 19 个亚层的填充序列并编号 `rank`，不依赖手写序列表
- `ElectronConfigEngine::compute(symbol, charge)` / `computeByZ(z, charge)` 一次算完：按 Aufbau 顺序填电子 →
  用 `exceptions` 覆盖例外元素 → 校验总电子 → 套电荷修正 → 按泡利原理与洪特规则展开为 `OrbitalState`、
  聚合 `shellElectrons[n]`（下标即 n）并生成排布式字符串；`charge = 0` 即中性原子
- 电荷修正：阳离子按「**先失最外层**」从外向内逐个剥电子（`n` 大先、同 `n` 时 `l` 大先），外层剥空后动内层，
  所以 Fe²⁺ 是 `3d⁶`、Fe³⁺ 是 `3d⁵`；阴离子按 Aufbau 顺序续填到第一个未满亚层（O²⁻ 得 `2p⁶`）。
  `|charge| > 8` 或正电荷超过总电子数返回 invalid（英文 `error`）；阳离子被剥空的亚层保留 `electrons = 0`，
  使能级图仍画出「4s 空了」这一行（Fe²⁺ 的 4s 为 `0/2`）
- 排布式字符串按 `n`、`l` 书写顺序拼接，填充顺序另由 `formatFillOrder` 生成，二者不同时 UI 额外显示 `fill order`
- **配置缓存（D37）**：`ElectronConfigEngine` 内部固定 119 格 `std::optional<ElectronConfigResult>`（下标 = Z，0 空置），
  只缓存中性 `charge = 0` 的结果——首遍遍历 118 个元素 118 次 miss，之后全部命中；`getCachedByZ()` 返回
  `const ElectronConfigResult*`，固定数组不扩容所以指针稳定；离子永远现算不缓存（避免电荷组合无限增长），
  `compute` / `computeByZ` 保留返回值版本（中性走缓存后拷贝一次，离子现算）
- UI 共用 `app_state.h` 的 `g_configEngine`：周期表详情、能级图、2D 视图、控制面板摘要对中性原子每帧只取缓存指针，
  不构造临时引擎、不拷贝 `subshells` vector；只有离子（如 Fe³⁺）才现算一份临时结果
- `--dump-cache-stats` 新建引擎后 100 遍 × 118 元素 = 11800 次查询：`hits 11682`、`misses 118`、指针全部稳定、
  118 个结果全部 valid；实测 100 遍查询约 0.2 ms（单遍 118 元素约 0.002 ms，随机器变化），远低于 2 ms 帧预算
- 跃迁参考在 `chemistry::transition`：类氢体系走 Rydberg 公式，其余查 `transitions.json`；
  提供 `wavelengthToRgb`、`isVisibleWavelength` 与 `wavelengthBandName`（656 nm 映射为纯红）
- 周期表布局统一由 `ui/periodic_table_layout.h` 的 `tableSlotOf()` 推导：主表按 `(period, group)`，f 区按 Z 范围 57–71 / 89–103 排到第 3 列起 15 格；
  主表 `(6,3)` / `(7,3)` 是占位格，`tableElementAt()` 按格子查元素，不依赖数组顺序
- 族号表头与格子共用同一套 `SameLine` 坐标，用 `AddText` 居中而不是 `Text`；窄格文字自动缩字号
- `mainCellExists()` 区分「位置本来不存在」（第 2、3 周期的 d 区）与「存在但没收录」，前者留白、后者画淡框
- 默认格子宽度由屏幕宽推出（`cellWidthForDisplay()`），窗口内再按内容区宽度收缩；低于 20 px 只画符号，最小 14 px 后靠横向滚动
- 格子用 `InvisibleButton` 占位 + `ImDrawList` 自绘：既能画两行文字，又靠 `PushID` 保证每格 ID 唯一
- 详情区的静态字段全部直接读 `ElementMeta`（可空值用 `std::optional` 判空后显示 `-`），排布与壳层只读
  `ElectronConfigResult`，面板不拼接化学字符串；氧化态按钮来自 `common_oxidation_states`，选中态由 `atom.charge` 反查，
  不另存索引（`+` / `-` 键改到列表外的电荷时按钮一个都不亮）
- 能级图的**纵向位置由 `AufbauOrder` 的 `rank` 决定**（不是按 n 排序），所以 4s 自然落在 3d 下方；
  空层分两类：紧邻 HOMO 的「下一个填充位」（`placeholder`）与高能端用于点击激发的 3 个虚拟空亚层（`virtualTarget`）
- 能级图每行直接携带引擎的 `SubshellResult`（`key` / `electrons` / `orbitals`），方框数 = `orbitals.size()`、箭头逐个读 `OrbitalState.spinUp / spinDown`；
  第 39 天删掉了 UI 自己的 `paired` / `single` 与 `splitElectrons` 洪特分配，全仓库只有引擎一份洪特实现（吸收阶段的瞬时画面只改显示拷贝的自旋标记）
- 能级行建完后按 `key.rank` 稳定排序一次（补出来的占位 / 激发目标行可能落在已有亚层之间，如 Pd 的 5s 占位排在 4d 之前），
  所以纵轴顺序永远按 Madelung 能量；画布放在 `BeginChild` 滚动子窗口里（可见高度 = `min(行数 × 30, clamp(屏高 × 45%, 160, 420))`），
  切换元素 / 电荷后两帧内用 `SetScrollY` 把 HOMO 行居中（夹在 `[0, 最大滚动]` 内）
- 自旋箭头用 `AddLine` + `AddTriangleFilled` 画，不能用 `↑` 字符（ImGui 默认字体没有这个字形）
- 能级行按「元素 + 电荷」缓存，只有切换元素或离子时才重建，避免每帧复制 vector
- 轨道面板（D41）的亚层下拉直接读引擎 `ElectronConfigResult::subshells`：默认只列价层
  （最大占据 `n` 壳层；该壳层有 d/f 占据时只列 d/f，另加部分填充与紧邻外层的 d/f），`All subshells` 展开全部有电子亚层；
  选中项每帧校验，不在当前列表就回退到价层第一个可绘制亚层（优先 `l <= 2`）。
  `(n, l)` 存在 `ui::OrbitalState`（`selectedN / selectedL`），形状下拉按 `l` 过滤；
  选到 f 时 `shapeSupported()` 返回 false，面板提示 `f shape not implemented yet`，`scene` / `renderer` 也不画；
  中性结果取 `g_configEngine` 缓存指针，离子现算到局部变量，展开折叠区才取。
- 能级图的整块画布只用一个 `InvisibleButton`，鼠标落在哪一行靠「y ÷ 行高」反算，不生成几十个控件 ID
- 2D 玻尔视图与 3D 原子模型共用 `compute(..., charge)` / `shellElectrons`：2D 纯 `ImDrawList` 绘制，3D 模型由 `scene/atom_scene` 生成球实例，不碰 GL
- 离子晶体由 `data/crystal` 建模（按周期边界统计最近邻壳层），`scene/ionic_scene` 生成球实例；
  Na⁺ / Cl⁻ 半径取 `elements.json` 的 Shannon CN=6 值，所有离子一次 draw call
- 电子跃迁状态在 `app/excitation`：单一状态机（Idle / Absorb / Emit），只存起止时间与跃迁参数，
  2D / 3D / 能级图读同一份对象，换元素或电荷自动失效
- 轨道网格的自检（`--dump-orbital`）验四件事：法线是否单位长度、顶点是否都落在解析曲面上、包围盒、三角形绕序
- 绕序检查必须**先判退化**：UV 球两极整圈顶点重合，叉积恒为 0，直接判 `dot <= 0` 会把 96 / 192 个退化三角形误报成「绕序反了」
- 电子云**不按密度调亮度**：点的数量密度已经正比于 `ρ`，再乘一次等于把密度平方，中心会糊成死白
- 采样分两步：反演径向 CDF 抽半径（精确、无拒绝），再按 `|Y|²/Y²max` 对方向做球面拒绝。s 的接受率 100%、p 33%、d 20%；若直接在立方体里拒绝，接受率只有 0.6%
- 拒绝采样的上界必须**偏大**：偏大只是多试几次，偏小会悄悄截断分布，而截断在图上完全看不出来
- 点云不排序（几十万点排不动），只做「深度测试开 + 深度写入关」；单点 alpha 低，顺序差异看不出来
- 电子云的自检（`--dump-cloud`）用四类**互不共享假设**的量：`⟨r⟩` / `⟨r²⟩` 对闭式解、`⟨cos²θ⟩` 对球面数值积分、径向节面位置对 `n−l−1`、KS 偏差对 `1.36/√N`

**交互**

- 原子拾取用**射线拾取**：屏幕坐标经逆投影 + 逆视图还原成 3D 射线，再与球体求交
- 拾取、渲染、标签三处共用同一个世界变换（自动旋转时不脱节）
- 原子标签把 3D 坐标投影回屏幕，用 ImGui 前景层绘制

**架构**

- 分层单向依赖：`main` → `{render, ui}` → `app` → 数据与几何层（`chemistry/`、`data/`、`scene/`、`orbital/`）。
  `main.cpp` 只做窗口创建、ImGui 初始化、每帧调度与清理；窗口 / ImGui 生命周期在 `app/window.*`，
  GL 初始状态与整帧绘制编排在 `render/renderer.*`
- 只有 `main.cpp`、`shader.h`、`render/renderer.cpp` 会 include `glad/glad.h`（main 仅在非 Emscripten 构建里）；
  `chemistry/`、`data/`、`scene/`、`orbital/` 都不碰 OpenGL / ImGui，`chemistry/` 也不依赖 GLM；
  JSON 解析只允许出现在 `chemistry/element_database.cpp`、`chemistry/transition.cpp`、`data/crystal_loader.cpp`（测试除外）
- 全局状态集中在 `app/app_state.h`，用 C++17 `inline` 变量（链接后只有一份实例）。
  必须全局的原因：Web 版由 `emscripten_set_main_loop` 驱动，`main` 的栈帧会被回收
- 「现在看哪个原子」只在 `app::AtomState` 一处（原子序数 + 电荷 + 2D/3D 视图模式），
  周期表、能级图、2D / 3D 原子模型都跟随它；`g_elements` / `g_crystals` / `g_transitions` 是三个独立数据库

**化学**

- 甲烷为正四面体构型，键角 109.5°（碳 sp³ 杂化）
- 空间填充模型使用**范德华半径**，球棍模型使用艺术化的小半径

## 支持的格式

- **MOL（V2000）**：3D 坐标 + 键表
- **PDB**：`ATOM` / `HETATM` + `CONECT`（无 `CONECT` 时自动推断键）
- MOL（V3000）暂不支持；SDF 只读取第一个分子
- **元素数据库（JSON）**：本项目自定义的 schema v2 格式，见 `assets/data/elements.json` 与 `docs/data-sources.md`
  （由 `.dev/build_elements.py` 生成，覆盖 118 个元素与 20 个元素的例外补丁）
- **晶体数据（JSON）**：`assets/data/crystals/index.json` 列出清单，单个晶体文件描述晶格常数与位点分数坐标（当前 `nacl.json`）
- **跃迁参考（JSON）**：`assets/data/transitions.json`，登记示意谱线的 `(z, from, to, wavelengthNm, note)`；类氢体系不入表

也可以从 [PubChem](https://pubchem.ncbi.nlm.nih.gov/) 下载任意分子的 3D MOL 文件，放进 `assets/` 后直接加载。

## 项目结构

```
molecule-viewer/
├── AGENTS.md              # 给 AI / 接手者的开发说明书（构建、验证、铁律、约定）
├── README.md
├── LICENSE
├── CMakeLists.txt
├── cmake/
│   └── toolchain-mingw64.cmake  # Linux 上交叉编译 Windows
├── assets/                # 示例分子：methane / methanol / ethanol / water / benzene 的 .mol 与 .pdb
│   └── data/
│       ├── elements.json     # schema v2：118 个元素 + 20 个元素的基态排布例外补丁
│       ├── transitions.json  # 示意跃迁谱线（7 条）
│       └── crystals/
│           ├── index.json    # 晶体清单
│           └── nacl.json     # NaCl 岩盐结构（晶格常数 + 位点分数坐标）
├── docs/
│   └── data-sources.md    # 元素数据字段来源、缺失值策略与 JSON 解析许可清单
├── devlog/archive/        # 旧开发计划归档（generalplan / dailyplan / milestone / backlog / atomotheca-ui-plans）
├── tests/                 # CTest 单测（check.h / test_element / test_crystal / test_chemistry / test_command / test_mode）
├── external/
│   ├── glad/              # 随仓库提供
│   ├── json/              # nlohmann/json 单头文件，随仓库提供
│   ├── glm/               # 随仓库提供（系统未装 / Web 构建兜底）
│   ├── imgui/             # 需自行 clone，已被 gitignore
│   └── glfw/              # 交叉编译时才 clone，已被 gitignore
└── src/
    ├── main.cpp           # 窗口与 ImGui 生命周期入口、每帧调度与清理
    ├── app/               # 应用层：状态、相机、场景、输入、窗口、命令行（不碰 OpenGL）
    │   ├── app_state.h    # 全局状态与常量（C++17 inline 变量）
    │   ├── atom_state.h   # 「当前看哪个原子」唯一来源：原子序数 + 电荷 + 2D/3D 视图
    │   ├── camera.h       # 球坐标 → 视点 / view / projection
    │   ├── scene.h/.cpp   # 分子加载、三个数据库加载、原子半径、键模型、邻居与键角
    │   ├── input.h/.cpp   # 鼠标 / 滚轮 / 键盘 / 拖拽回调 + 拾取
    │   ├── mode.h/.cpp    # 阶段 E（D45）：Mode 四态、EscAction / EscContext、decideEsc 7 级优先级
    │   ├── command.h/.cpp # 阶段 E（D45）：命令行解析、命令名补全、帮助文本（不碰 ImGui / GL）
    │   ├── command_table.cpp  # 阶段 E（D45）：唯一 27 条 CommandSpec 表 + 纯处理器
    │   ├── window.h/.cpp  # GLFW 窗口与 ImGui 生命周期
    │   ├── excitation.h/.cpp  # 单电子跃迁状态机（吸收 / 回落各 500 ms）
    │   ├── ionic_state.h  # 离子晶体视图状态
    │   ├── view_mode.h    # 2D / 3D 原子视图模式
    │   └── cli.h/.cpp     # 命令行解析与全部 --dump* 输出
    ├── chemistry/         # 纯化学规则层（不碰 GL / ImGui / GLM）
    │   ├── element_database.h/.cpp  # schema v2 JSON 加载、校验、元素查询与分类推导
    │   ├── aufbau_order.h/.cpp      # Madelung 填充序列、rank、亚层解析与命名
    │   ├── electron_config.h/.cpp   # 填充、例外补丁、电荷修正（离子排布）、泡利 / 洪特展开、壳层聚合、排布式
    │   ├── transition.h/.cpp        # 类氢 Rydberg、跃迁查表、波长 → 颜色 / 波段
    │   └── orbital_state.h          # 单轨道占据状态 POD
    ├── data/              # 数据模型与加载（不碰 GL）
    │   ├── crystal.h/.cpp           # 晶体模型、周期边界最近邻壳层统计
    │   ├── crystal_loader.h/.cpp    # 晶体 JSON 清单与文件加载、校验
    │   └── nucleus_layout.h/.cpp    # 质子 / 中子格点布置
    ├── scene/             # 数据 → 球实例（不碰 GL）
    │   ├── atom_scene.h/.cpp        # 3D 原子模型（核 + 电子壳层 + 电子）构建与文本报告
    │   ├── ionic_scene.h/.cpp       # 离子晶体实例构建与文本报告
    │   ├── ion_species.h/.cpp       # 离子物种（标签 / 半径 / 颜色）
    │   └── sphere_instance.h        # 球实例结构（核子 / 电子 / 离子共用）
    ├── orbital/           # 纯数学 / 几何
    │   ├── shape.h/.cpp             # s / p / d 角向形状（9 个）、颜色、几何自检
    │   └── cloud.h/.cpp             # 氢样径向函数、实球谐、CDF 反演、球面拒绝、自检
    ├── ui/                # ImGui 面板（不直接调用 OpenGL）
    │   ├── theme.h/.cpp             # 阶段 E（D43）：统一色板、方角细边框 ImGui 样式与模式块绘制
    │   ├── shell.h/.cpp             # 阶段 E（D43–D45）：Vim 式 Shell（全屏 NoInputs 壳 + 前景 DrawList 底部两行 + 模式路由 / Esc 优先级执行 / 旧快捷键接管）
    │   ├── command_line.h/.cpp      # 阶段 E（D45）：Command 输入缓冲、历史、Tab 补全循环、候选弹窗与自绘输入行
    │   ├── shell_actions.h/.cpp     # 阶段 E（D45）：CommandAction → 全局状态副作用、临时 panelOrder 栈（:close / Esc）
    │   ├── startup.h/.cpp           # 阶段 E（D44）：启动页（~ 列、字距标题、5 项菜单、j/k/Enter/1-5/鼠标输入）
    │   ├── molecules_panel.h/.cpp   # 阶段 E（D44）：Molecules 浮层（示例列表、打开文件、New molecule 占位）
    │   ├── control_panel.h/.cpp     # 主控制面板（显示 / 原子模型 / 晶体 / 光照 / 图例 / 快捷键）+ 3D 标签
    │   ├── periodic_table.h/.cpp    # 周期表（18 族 × 7 周期 + f 区两行、详情、离子切换）
    │   ├── periodic_table_layout.h  # 118 格纯布局：slot 映射、自适应格子宽度（无 ImGui 依赖）
    │   ├── energy_diagram.h/.cpp    # 能级图（引擎 SubshellResult / OrbitalState 自旋箭头、能量顺序、电子跃迁）
    │   ├── atom_view_2d.h/.cpp      # 2D 玻尔视图（ImDrawList）
    │   ├── orbital_panel.h/.cpp     # 轨道形状与亚层选择（引擎 subshells、按 l 过滤形状、f 提示）
    │   └── cloud_panel.h/.cpp       # 电子云控制项
    ├── render/            # 渲染层：唯一成规模调用 OpenGL 的地方
    │   └── renderer.h/.cpp          # 着色器、网格上传、三阶段绘制、实例批次、资源释放
    ├── shaders/           # GLSL（sphere / cylinder / orbital / cloud / atom / rect / cube / triangle）
    ├── shader.h           # 着色器封装（碰 GL）
    ├── sphere.h / cylinder.h  # 球体 / 圆柱网格生成
    ├── molecule.h / molfile.h # 分子数据结构、CPK 配色、.mol / .pdb 解析
    ├── picking.h              # 射线拾取
    ├── path_utils.h           # 跨平台资源路径解析
    └── file_dialog.h          # 系统文件对话框（Win32 / zenity / osascript）
```

> 旧 `orbital/element.*` 已删除，电子排布与离子推算统一在 `chemistry/`；`--dump*` 的文本验证不依赖 GL / 窗口。


## 环境要求

- CMake ≥ 3.16
- C++17 编译器（g++ 9+ / MSVC 2019+ / Clang 10+）
- GLFW ≥ 3.3
- GLM
- Dear ImGui ≥ 1.90（**需手动拉取，见下**）

### 依赖

**Dear ImGui 不在本仓库中**，首次编译前需要拉取：

```bash
git clone --depth 1 --branch v1.90.9 https://github.com/ocornut/imgui.git external/imgui
```

> `external/glad/` 已随仓库提供，无需额外下载。
>
> `external/json/`（nlohmann/json 3.11.3 单头文件）也已随仓库提供，无需额外下载。
>
> `external/glm/` 同样随仓库提供（Web / WASM 构建时 emcc 的 sysroot 里没有 GLM，靠这份兜底）。
>
> `external/glfw/` **只在 Linux 上交叉编译 Windows 时才需要 clone**（见下面「交叉编译 Windows」）。
> Linux 原生构建优先使用系统 `libglfw3-dev`；系统库和源码都没有时，CMake 配置阶段会直接报错。
>
> 如果 `git clone` 太慢，可到 [ImGui Releases](https://github.com/ocornut/imgui/releases) 下载 zip，解压后把文件夹重命名为 `imgui` 放到 `external/` 下。

## 编译

### Linux（Debian / Ubuntu）

```bash
git clone https://github.com/smallinkfish1/Atomotheca.git
cd Atomotheca

sudo apt update
sudo apt install build-essential cmake git libglfw3-dev libgl1-mesa-dev libglm-dev
git clone --depth 1 --branch v1.90.9 https://github.com/ocornut/imgui.git external/imgui

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
```

> **GLFW 从哪来**：原生构建优先用系统的 `libglfw3-dev`（`find_package(glfw3 3.3)`），
> 因为 GLFW 3.4 的 X11 后端从源码编时还需要 `libxinerama-dev`、`libxcursor-dev`、
> `libxi-dev`、`libxrandr-dev`，而 apt 的 `libglfw3-dev` 已经把这些依赖编进去了。
> 只有交叉编译、或系统没装 glfw3 时，CMake 才退回编译 `external/glfw` 源码。
>
> 如果你以前用旧版本的 CMakeLists 配置过，`CMakeCache.txt` 里可能残留
> `GLFW_BUILD_X11=OFF`，此时编出来的 GLFW 只有 null 后端，运行时报
> `[错误] GLFW 初始化失败！`。删掉构建目录重新配置即可。

### 在 Linux 上交叉编译 Windows

不想开 Windows 虚拟机时，可以用 MinGW-w64 直接产出 `.exe`：

```bash
sudo apt install mingw-w64 libglm-dev
# 交叉编译无法链接宿主机的 .so，必须提供 GLFW 源码
git clone --depth 1 --branch 3.4 https://github.com/glfw/glfw.git external/glfw

cmake -S . -B build-win -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain-mingw64.cmake
cmake --build build-win -j$(nproc)
```

产物在 `build-win/molecule_viewer.exe`，已静态链接 GCC 运行时，拷到没装 MinGW 的机器上也能跑。
`assets/` 和 `src/shaders/` 会由构建脚本自动复制到产物旁边。

### Windows

推荐用 **MSYS2**（命令和 Linux 一致）：

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake \
          mingw-w64-ucrt-x86_64-glfw mingw-w64-ucrt-x86_64-glm \
          mingw-w64-ucrt-x86_64-ninja
# 然后在 MSYS2 UCRT64 终端里
cmake -S . -B build -G Ninja
cmake --build build
```

也可以用 **vcpkg + Visual Studio**：

```cmd
vcpkg install glfw3:x64-windows glm:x64-windows
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=<vcpkg路径>/scripts/buildsystems/vcpkg.cmake
cmake --build build --config Release
```

### macOS

```bash
brew install glfw glm cmake
cmake -S . -B build
cmake --build build -j
```

## 运行

```bash
./build/molecule_viewer
```

**资源路径已自适配**，以下两种方式都能正常运行：

```bash
./build/molecule_viewer          # 在项目根目录
cd build && ./molecule_viewer    # 在 build 目录
```

程序会依次在「当前工作目录 → 可执行文件目录 → 可执行文件上级目录」查找 `assets/` 和 `src/shaders/`。

> 如果要把可执行文件单独拷走，记得同时拷贝 `assets/` 和 `src/shaders/`，或者用 `cmake --install build --prefix <目录>` 一起安装。

### 数据层测试

```bash
ctest --test-dir build --output-on-failure
```

期望 5/5 通过：`element_data`（元素数据与引擎）、`crystal_data`、`chemistry_data`、
`command`（命令表 / 解析 / 补全 675 断言）、`mode`（模式与 Esc 优先级 18 断言）。测试不链 glad / GLFW / ImGui，
无窗口、无显卡也能跑；`command` / `mode` 只链 `app/`、`orbital/` 纯逻辑与数据层。
命令行 `--dump*`（见下）同样不打开窗口、不依赖 GL 上下文。

## 命令行

```bash
./build/molecule_viewer                         # 不带参数：进入启动页（不加载默认分子）
./build/molecule_viewer assets/benzene.mol      # 指定分子，直接进入 Normal 视图
./build/molecule_viewer --help                  # 查看帮助
./build/molecule_viewer --version               # 查看版本
./build/molecule_viewer --dump O                # 打印氧的完整元素报告
./build/molecule_viewer --dump Fe               # 打印铁（含 Fe2+ / Fe3+）
./build/molecule_viewer --dump-table            # 用 ASCII 打印周期表（18 族 × 7 周期）
./build/molecule_viewer --dump-levels Fe        # 用 ASCII 打印能级图，核对 4s 在 3d 下方
./build/molecule_viewer --dump-shells Fe 2      # 核与壳层分布（Fe2+）
./build/molecule_viewer --dump-atom3d Fe        # 3D 原子模型构建结果
./build/molecule_viewer --dump-crystal nacl     # 离子晶体构建结果
./build/molecule_viewer --dump-transition Na    # 跃迁参考波长
./build/molecule_viewer --dump-orbital pz       # 打印轨道网格自检与 ASCII 剖面
./build/molecule_viewer --dump-orbital dz2      # d 轨道；省略形状名则九个全打
./build/molecule_viewer --dump-cloud            # 电子云采样自检：默认 8 个轨道的摘要表
./build/molecule_viewer --dump-cloud 3dz2       # 单个轨道：统计 + 一维径向剖面 + 二维 ASCII 剖面
./build/molecule_viewer --dump-cache-stats      # 配置缓存自检：100 遍遍历 118 元素，命中 / 指针稳定 / 耗时
```

`--dump*` 是纯数据层验证，不打开窗口、不需要 GL 上下文，可以在没有显卡的环境（CI）里跑。

`--dump` 打印完整元素报告（静态字段 + 引擎算出的排布 / 壳层 + 常见离子）：

```
$ ./build/molecule_viewer --dump Fe
element database: 118 elements  |  example O: 1s2 2s2 2p4
Iron (Fe)
  atomic number : 26
  neutron count : 30   (most common isotope, mass number A = 56)
  atomic mass   : 55.845
  period / group: 4 / 8
  category      : transition-metal
  block         : d
  electronegativity : 1.83
  covalent radius   : 1.32 A
  vdw radius        : 2.04 A
  oxidation states  : 2,3
  electrons     : 26
  config        : 1s2 2s2 2p6 3s2 3p6 3d6 4s2
  shells        : 2 8 14 2
  energy order  : 1s2 2s2 2p6 3s2 3p6 4s2 3d6   (fill order, 4s before 3d)
  subshells     :
    1s  2/2  [==]
    2s  2/2  [==]
    2p  6/6  [======]
    3s  2/2  [==]
    3p  6/6  [======]
    3d  6/10  [======....]
    4s  2/2  [==]
  common ions   :
    Fe2+ 78 pm    electrons=24  1s2 2s2 2p6 3s2 3p6 3d6  shells=2 8 14
    Fe3+ 64.5 pm  electrons=23  1s2 2s2 2p6 3s2 3p6 3d5  shells=2 8 13
```

> 元素符号大小写写错（`--dump fe`）会自动修正；数据库里没有的元素会列出所有可用符号。
> 缺失值为 `null` 的字段显示 `-`；He、C、Ne、Ar、Kr 以及 37–118 号元素没有登记常见离子，`common ions` 行为空。

`--dump-table` 用 ASCII 打印整张周期表，用来核对「按周期/族定位」的排布：

```
$ ./build/molecule_viewer --dump-table
element database: 118 elements  |  example O: 1s2 2s2 2p4

     1   2   3   4   5   6   7   8   9   10  11  12  13  14  15  16  17  18
1    H                                                                   He
2    Li  Be                                          B   C   N   O   F   Ne
3    Na  Mg                                          Al  Si  P   S   Cl  Ar
4    K   Ca  Sc  Ti  V   Cr  Mn  Fe  Co  Ni  Cu  Zn  Ga  Ge  As  Se  Br  Kr
5    Rb  Sr  Y   Zr  Nb  Mo  Tc  Ru  Rh  Pd  Ag  Cd  In  Sn  Sb  Te  I   Xe
6    Cs  Ba  *   Hf  Ta  W   Re  Os  Ir  Pt  Au  Hg  Tl  Pb  Bi  Po  At  Rn
7    Fr  Ra  *   Rf  Db  Sg  Bh  Hs  Mt  Ds  Rg  Cn  Nh  Fl  Mc  Lv  Ts  Og

6*           La  Ce  Pr  Nd  Pm  Sm  Eu  Gd  Tb  Dy  Ho  Er  Tm  Yb  Lu
7*           Ac  Th  Pa  U   Np  Pu  Am  Cm  Bk  Cf  Es  Fm  Md  No  Lr

legend: symbol=in database   . =exists but not in database   * =f-block placeholder (6* / 7* rows below)   blank=no element there
```

118 个元素全部收录：主表 18 族 × 7 周期，底部另起镧系（`6*` 行，57–71）与锕系（`7*` 行，89–103）两行，
都从第 3 列起连续 15 格。主表第 6、7 周期第 3 列的 `*` 是 f 区占位格（界面里显示 `57-71` / `89-103`，
点击选中 La / Ac）。第 2、3 周期中间的空白不是缺数据——那一层没有 d 轨道，3–12 族本就不存在。

`--dump-levels` 用 ASCII 打印能级图，用来核对「谁在谁上面」：

以下只截取 Fe 中性原子部分（命令随后还会依次打印 Fe2+ 等常见离子）：

```
$ ./build/molecule_viewer --dump-levels Fe
element database: 118 elements  |  example O: 1s2 2s2 2p4
Fe  Iron   Z=26

  energy ^
         |
  4d     [  ][  ][  ][  ][  ]  0/10   (excitation target)
  5s     [  ]                  0/2   (excitation target)
  4p     [  ][  ][  ]          0/6   (excitation target)
  3d     [^v][^ ][^ ][^ ][^ ]  6/10
  4s     [^v]                  2/2
  3p     [^v][^v][^v]          6/6
  3s     [^v]                  2/2
  2p     [^v][^v][^v]          6/6
  2s     [^v]                  2/2
  1s     [^v]                  2/2
         |

legend: [^v]=electron pair   [^ ]=single electron   [  ]=empty orbital   ^=spin up   v=spin down
click a target row above the highest occupied subshell to excite one electron (UI);
wavelengths: Rydberg for H / He+ / Li2+, transitions.json for everything else.
```

文本从上到下是能量由高到低，所以 **4s 出现在 3d 之后**。`[^v]` 是电子对、`[^ ]` 是单电子、`[  ]` 是空轨道；
`(excitation target)` 是最高占据亚层上方按 Madelung 顺序补出的可点击激发目标，`(next to fill)` 是下一个待填位置。
这个命令会把中性原子和该元素所有常见离子都打一遍。

`--dump-shells <symbol> [charge]` 打印原子核与电子壳层分布，是 2D 玻尔视图与 3D 壳层的同一份文本核对
（`charge` 超出 `[-4, Z]` 或引擎上限 `±8`、正电荷超过电子总数时输出 `[error]` 并以非零码退出）：

```
$ ./build/molecule_viewer --dump-shells Fe 2
element database: 118 elements  |  example O: 1s2 2s2 2p4
Fe2+  (Iron)
  nucleus       : 26 p + 30 n   (A = 56)
  electrons     : 24   charge +2
  shells        : 3   [2 8 14]
    n=1  2e  oo
    n=2  8e  oooooooo
    n=3  14e oooooooooooooo
  config        : 1s2 2s2 2p6 3s2 3p6 3d6
```

`--dump-atom3d <symbol> [charge]` 打印 3D 原子模型（核 + 电子壳层）的构建结果：核子数、每层半径 / 电子数与
不透明 / 半透明批次的 draw call 数；每层电子数必须与 `--dump-shells` 逐字一致。

`--dump-crystal <name> [repeat]` 打印离子晶体构建结果（晶格常数、位点数、各离子半径与数量、最近邻距离 / 配位数、
周期边界下的近邻壳层表与 draw call 数；`repeat` 取 1–3，省略时用晶体文件里的默认值）：

```
$ ./build/molecule_viewer --dump-crystal nacl
element database: 118 elements  |  example O: 1s2 2s2 2p4
nacl  rock-salt   repeat 1 -> 1 cell(s), 8 ions
  lattice     : a 564.000  b 564.000  c 564.000 pm   (orthogonal)
  sites       : 8 per cell -> 8 spheres -> 1 draw call
  species     :   Na+ r 102.000 pm x4   Cl- r 181.000 pm x4
  nearest     : Na+ - Cl-  282.000 pm x6   (periodic boundary)
  shells      :   282.000 x6 Cl-   398.808 x12 Na+   488.438 x8 Cl-
  world       : scale 0.002047 world/pm   (1 world = 488.438 pm)
  bounding    : 1.371 world   (target 1.000, radius scale 1.000)
```

`--dump-transition <symbol> [charge] [from to]` 打印该离子的跃迁参考波长（默认从最高占据亚层到上方前 3 个空亚层；
给出 `[from to]` 时只查这一对）：类氢体系用 Rydberg 公式，其余查 `transitions.json` 的示意谱线，查不到会明确写出：

```
$ ./build/molecule_viewer --dump-transition Na
element database: 118 elements  |  example O: 1s2 2s2 2p4
Na  (Sodium)   reference wavelengths from transitions.json
  3s -> 3p   589.3 nm   2.104 eV   yellow   visible
  3s -> 4s   (no reference wavelength)   not in transitions.json
  3s -> 3d   (no reference wavelength)   not in transitions.json
```

`--dump-cloud` 检查采样对不对，四类互相独立的量：`⟨r⟩` 与 `⟨r²⟩` 对闭式解、`⟨cos²θ⟩` 对球面数值积分、径向节面位置对 `n − l − 1`、径向 CDF 的 Kolmogorov–Smirnov 偏差对 `1.36/√N`。写法是「主量子数 + 形状」（`1s` / `2pz` / `3dz2` / `4dxy`），省略则打一张默认轨道的摘要表。

`--dump-cache-stats` 检查中性排布缓存（`charge = 0`）：新引擎连续 100 遍遍历 118 个元素，打印 `hits` / `misses` / `pointers`（是否始终同一地址）/ `results`（是否全部 valid）与查询耗时；预期 `hits 11682`、`misses 118`、`pointers stable`、`all valid`，退出码 0（命中或指针不稳定时非零）。

`--dump-orbital` 检查轨道网格本身：顶点规模、包围盒、法线长度、三角形绕序、顶点是否落在解析曲面上、有向体积与解析体积的比值，再给一张 ASCII 剖面。形状名可取 `s` / `px` / `py` / `pz` / `dxy` / `dyz` / `dxz` / `dx2y2` / `dz2`（下划线、`^`、连字符都忽略），省略则九个全打。

```
$ ./build/molecule_viewer --dump-orbital pz
p_z   axis z   lobes 2
  vertices   : 2450
  triangles  : 4608
  extent     : 1.000   lobe radius 0.500
  lobes      :  (0.000, 0.000, -0.500)  (0.000, 0.000, 0.500)
  bbox x     : -0.500 .. 0.500
  bbox y     : -0.500 .. 0.500
  bbox z     : -1.000 .. 1.000
  normal len : max |n-1| = 0.000
  on surface : max |d-r| = 0.000
  winding    : 0 / 4608 triangles reversed  (ok, CCW outward)
  degenerate : 192 (极点退化三角形，正常)
  slice y-z (x=0):   ('#'=inside  '.'=outside  '-|'=axis)
    ...............|...............
    ...........#########...........
    .........#############.........
    .........#############.........
    .........#############.........
    ..........###########..........
    ---------------#---------------
    ..........###########..........
    .........#############.........
    .........#############.........
    .........#############.........
    ...........#########...........
    ...............|...............
```

包围盒说明了对称轴：`p_z` 在 z 方向伸到 ±1.000，另两轴只有 ±0.500。剖面里是两个在原点相切的球 —— 这正是角向函数 `r = |cos θ|` 的精确形状，不是手工造型。


## 开发日志

开发资料分两处存放：

- **main 分支根目录的开发文档**：`AGENTS.md`（规则与入口）、`PROJECT_INVENTORY.md`（清单）、`IMPLEMENTATION_STATUS.md`（状态）、
  `ARCHITECTURE_REVIEW.md`（架构与目标）、`BUILD_TEST_BASELINE.md`（构建测试基线）、`HANDOVER_REPORT.md`（交接）。
  旧的计划与规则原文归档在 `devlog/archive/`：[milestone.md](devlog/archive/milestone.md)、[generalplan.md](devlog/archive/generalplan.md)、
  [dailyplan.md](devlog/archive/dailyplan.md)、[backlog.md](devlog/archive/backlog.md)、
  [atomotheca-ui-plans/](devlog/archive/atomotheca-ui-plans/README.md)（Vim 式 Shell、GT 周期表、Blender 式 UI 方案与视觉数据参考）。
- **[devlog 分支](https://github.com/smallinkfish1/Atomotheca/tree/devlog)**：每天的实现原理、界面截图与发布说明，
  目录约定为 `principles/dayNN-主题.md`、`screenshots/dayNN-描述.png`、`releasenotes/dayNN-主题.md`；
  阶段总览见 `principles/day22-27-阶段A总览.md`、`principles/day28-33-化学引擎.md`、`principles/day34-38-周期表补全.md` 与 `principles/day39-42-能级图与轨道接入.md`，索引见该分支 `README.md`。
  已归档 Day 15–Day 45（元素数据库 → 周期表 → 能级图 → 轨道 / 电子云 → 原子 / 晶体 / 跃迁 → 化学引擎与 118 元素 → 118 格周期表补全 → 能级图与轨道面板接入 → 主题与 Shell 骨架 → 启动页与 Startup 模式 → 模式状态机与命令表）。

`git log` 回答「改了哪些行」，devlog 分支回答「那天为什么这么改、怎么验证」。

## 版本与发布

- 当前版本 `0.7.0-alpha3`（阶段 E「Vim 式 Shell」预览版，D45 模式状态机、命令解析与命令表第一批），来源是 `CMakeLists.txt`
  的 `project(VERSION 0.7.0)` 加预发布后缀 `MV_VERSION_SUFFIX "-alpha3"`（正常发布留空），
  `molecule_viewer --version` 打印 `v0.7.0-alpha3`；**tag 名必须与它一致**（预览 tag `v0.7.0-alpha3`）。
  阶段 E 收口日 D49 仍升 `1.0.0` 并清空后缀。
- 发布由 CI 完成：push `v*` tag 会在 **Linux x86_64 + Windows MSVC** 两平台编译并自动创建 Release
  （Linux `.tar.gz`、Windows `.zip`），见 [Releases](../../releases) 与
  [.github/workflows/build.yml](.github/workflows/build.yml)。本地 MinGW 交叉编译仍可用，但不在 CI 发布包里。
- 版本号规则：阶段 A–D 为 `0.x`（`0.3`–`0.6`），**UI 完成（阶段 E 收口）即 `1.0.0`**，之后延续 `1.x`，最终收口为 `2.0.0`；
  **第二位 = 开发计划的阶段**（A `0.3` / B `0.4` / C `0.5` / D `0.6` / E `1.0` Vim 式 Shell；1.x 线：F `1.1` 原子浏览增强 / P `1.2` GT 周期表 / G `1.3` 分子编辑器 / H `1.4` 晶体创建 / Web `web-v1.5.0` 独立线），
  第三位 = 该阶段第几次发布（只增不减、不复用）；`2.0.0` 留给最终收口。
  阶段规划归档见 [devlog/archive/milestone.md](devlog/archive/milestone.md)，当前状态见 [IMPLEMENTATION_STATUS.md](IMPLEMENTATION_STATUS.md)。
- Release 正文自动取自 **devlog 分支** `releasenotes/dayNN-主题.md` 中 `version` 与 tag 相同的文件，
  按天拼接（同一版本可跨多天，如 `v0.4.0` 由 Day 28–33 六篇组成、`v0.5.0` 由 Day 34–38 五篇组成、`v0.6.0` 由 Day 39–42 四篇组成；预发布 tag `v0.7.0-alpha1` / `v0.7.0-alpha2` / `v0.7.0-alpha3` 会截掉 `-alphaN` 后缀按 `0.7.0` 匹配，故 `v0.7.0-alpha3` 含 D43 + D44 + D45 三节）；找不到才退回 GitHub 自动生成的 commit 清单。
  打 tag 前需先把 devlog 分支 push 到 origin。
- push 到 `main` 只编译验证、不发版；WebAssembly 实验构建走独立的 `web.yml`（当前冻结，不进入日常 Release）。

## 许可证

MIT License，详见 [LICENSE](LICENSE)。

---

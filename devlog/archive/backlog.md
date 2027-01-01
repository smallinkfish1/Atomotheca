# Atomotheca 顺延与待排期事项（Backlog，D75+ 与最终收口）

> D28–D74 的日程见 [dailyplan.md](dailyplan.md)。2026-12-25 按 [atomotheca-ui-plans/](atomotheca-ui-plans/README.md) 重排，
> 并按用户要求新增阶段 F「原子浏览增强」（D50–D56，`1.1.0`）：
> 阶段 E（D43–D49，Vim 式 Shell）、**F（D50–D56，原子浏览增强）**、P（D57–D61，GT 周期表）、G（D62–D68，分子编辑器）、
> H（D69–D74，晶体创建）已排入日程；本文件保留 **阶段 I（D75+，Web / WebAssembly，`web-v1.5.0`）** 的设计参考、f 轨道形状与 `2.0.0` 最终收口。
> 原「晶体与晶胞迭代」「分子编辑器」草案已被阶段 H / G 新计划取代，旧文在 git 历史里可查。

## 顺延总表

| 项 | 位置 | 现状与说明 |
|---|---|---|
| **Web / WebAssembly 网页版** | **阶段 I（D75+，`web-v1.5.0`）** | UI 稳定后（E/F/P/G/H 完成）再解冻；D27 已本地编过 + 无头 Chromium 实测 + `web.yml` / `shell.html`（工作树冻结）；按 Vim Shell 重写触控 / 小屏 / 文件导入导出，并覆盖阶段 F 的 3D 动画 / 层距 / 2D 示意图 |
| **f 轨道形状（7 个）** | 未排 | 阶段 A–H 只做 f 数据、能级图与轨道选择列表（`ShapeKind` 仍 s/p/d 共 9 种）；见下方说明 |
| **`2.0.0` 最终收口** | 阶段 I 之后 | 等全部完成后再排，作为最终收口日（原 `1.0.0` 已提前给阶段 E：UI 完成即 1.0） |

> 已从 backlog 提前为正式阶段：**原子浏览增强 → 阶段 F（D50–D56，`1.1.0`）**；**Vim 式分子编辑器 → 阶段 G（D62–D68，`1.3.0`）**；
> **晶体 / 晶胞与离子化合物创建 → 阶段 H（D69–D74，`1.4.0`）**。新计划见 [dailyplan.md](dailyplan.md)「阶段 F / 阶段 G / 阶段 H」与
> `atomotheca-ui-plans/vim-ui/plan-vim-ui.md` §4.6、§10.1–10.2。用户 2026-12-19 方向：先往**原子 / 结构化学**推进，补全周期表，再重做 UI；
> 2026-12-25 按 UI 计划包与用户新增要求把 F/P/G/H 排入，Web 后移为阶段 I，UI 后进入 1.x 版本线。

---

## 1. Web / WebAssembly（阶段 I，D75+）

### 1.1 已定决策

| # | 结论 | 影响 |
|---|---|---|
| 1 | 网页版做**完整版**，保留导入本地分子与导出 | 原阶段 F = 7 天，不缩（阶段 I 参考） |
| 2 | 构建是**可选目标**：真正开关是 `emcmake` 工具链，另加 `MV_BUILD_WEB` 防呆 | 桌面构建零改动 |
| 3 | **日常 Release 不带 wasm**，网页版走独立 `web.yml` + `web-v*` tag | `build.yml` 一行不改 |
| 4 | 阶段 I 等 E / F / P / G / H 完成后再启动（D75+）；期间 `web/`、`web.yml`、`input.cpp` 的 Web 改动继续冻结 | 见 [generalplan.md](generalplan.md)「工作树冻结项」 |

### 1.2 已完成（D27 补记，2026-12-19；改动在工作树冻结未提交）

- **工具链**：Emscripten 3.1.69（沙箱解包在 `~/.local/emscripten-root`，经 `~/.cache/mv-scripts/with_em.sh` 调用）。
- **构建打通**：`emcmake cmake -S . -B build-web -DCMAKE_BUILD_TYPE=Release -DMV_BUILD_WEB=ON && cmake --build build-web`，
  0 告警。产物 `molecule_viewer.{html,js,wasm,data}`：合计 ≈1.01 MB（gzip ≈399 KB）；`.data` 用 `--preload-file`
  打包 `assets/` 与 `src/shaders/`；页面外壳 `web/shell.html`（整页 canvas + 加载遮罩）。
- **无头实测**（Debian Chromium 156 + Playwright-core headless + SwiftShader WebGL2，1200×800）：
  控制台 `Molecule Viewer v0.3.2 (WebAssembly)`、`OpenGL ES 3.0 (WebGL 2.0)`、`Loaded: methane.mol`；
  控制面板 / 周期表 / 甲烷球棍渲染正常；`L` / `P` / `A` 与复选框点击正常。
- **缩放修复**：Web 分支加 `GLFW_SCALE_TO_MONITOR`（DPR）与 `emscripten_set_resize_callback`（`glfwSetWindowSize`），
  初始 `glViewport` 改查询 `glfwGetFramebufferSize()`；DPR=2 与窗口 resize 不再拉伸发糊。
- **CI**：`.github/workflows/web.yml`（push `main` / `workflow_dispatch`，装 emsdk 3.1.69，上传 artifact
  `molecule-viewer-web`，不创建 Release）。
- **本地运行**：`cd build-web && python3 -m http.server 8765` → `http://localhost:8765/molecule_viewer.html`
  （必须 HTTP，`file://` 被浏览器拦截）。证据与原理见 devlog 分支 `principles/day27-wasm编译实现原理.md`。

### 1.3 仍缺什么

| 缺什么 | 现状 | 影响 |
|---|---|---|
| 浏览器里打不开本地文件 | `openMoleculeDialog()` 返回错误串 | 用户只能看内置示例分子；阶段 I 要接入 Vim Shell 的 `:open` / Molecules 面板 |
| 拖拽不支持 | Emscripten 的 GLFW 移植没实现 drop | 少一个入口 |
| 触控 / 小屏布局 | 桌面已做 Vim 式 Shell（D43–D49）四档响应式，但浏览器触控 / 软键盘 / 移动端未适配 | 手机上没法用 |
| 体积预算与首屏 | 已测 1.01 MB（gzip ≈399 KB），尚未设 CI 预算/首屏指标；阶段 P 新增 `gt_elements.json`、阶段 F 的动画上传也要计入 | 可能手机首屏偏慢 |
| 没有部署 | 没有 Pages / 托管配置 | 没有「网页版链接」 |
| 真机兼容性 | 仅在无头 Chromium / SwiftShader 验证 | iOS Safari 等未测 |
| 新功能未编 wasm | 阶段 D 后的 chemistry/UI 改动（尤其 P 的图标、F 的电子动画 / 2D 示意图、G/H 的编辑与晶体）尚未在 wasm 侧验证 | 阶段 I 首日必须重新完整编译并回归 |

### 1.4 阶段 I 参考拆解（原 D50–D56 七天草案整体后移；编号 I1–I7 仅为占位）

> 注意：I1 的构建 + 可选开关 + `web.yml` 大部分已在 D27 提前完成；
> 原方案假设旧面板布局，I3 / I4 的交互层需按 **Vim 式 Shell**（角色：启动页、Command 模式、命令行输入、面板浮层、状态栏）与 F/P/G/H 新模块重写；
> 导出 `.mol` 依赖阶段 G 已落地的 `molfile_writer`；阶段 F 的 3D 电子动画每帧实例缓冲更新需在 WebGL2 下实测。

- **I1 打通构建 + 可选开关 + 独立 `web.yml`**：`MV_BUILD_WEB` 防呆、`web.yml`、打印原始/gzip 体积；
  验收桌面 `--version` 逐字不变、普通工具链开 `MV_BUILD_WEB` 报 FATAL_ERROR、`build.yml` diff 为空。**（已提前完成大半）**
- **I2 首屏、内存与资源清单**：核对 preload 清单（`assets/data/gt_elements.json` 等新增数据必须放 `assets/` 下）、`-sINITIAL_MEMORY` 与
  `ALLOW_MEMORY_GROWTH`、点云上限按设备自适应、`-sENVIRONMENT=web`、`-sASSERTIONS=0`；
  体积预算：`.wasm` ≤ 4 MB、`.data` ≤ 2 MB、gzip 总计 ≤ 3 MB，CI 打印三个数字；阶段 F 动画缓冲上传不增加静态资源体积。
- **I3 浏览器内文件输入（Web 化核心）**：在 Vim Shell 下 `:open` / 启动页 Molecules 面板 / `Ctrl+O` 走隐藏 `<input type=file accept=".mol,.pdb">` →
  `FileReader` → `FS.createDataFile("/tmp", name, data, true, true)` → 复用现有 `loadMoleculeFile()`；
  拖拽走 canvas 的 HTML5 `dragover` / `drop`（**不要指望 `glfwSetDropCallback`**）；`file_dialog.h` Web 分支改走此路；
  同名文件加递增后缀不覆盖；`:dump*` 输出英文标签已适配（D46 / P 起）；`:dump-schematic` 也走 `app/cli` 格式化。
- **I4 交互、触控与小屏**：单指旋转、双指捏合缩放；DPR 已在 D27 修复；浏览器软键盘与 ImGui `InputText`（Command 模式 / 选择器过滤框）聚焦与 `tabindex`；
  启动页、选择器、面板浮层在窄屏按阶段 E 的三档规则继续降级（一次一个浮层 / 全宽）；canvas 点击聚焦以便接键盘；
  阶段 F 的 `[` / `]`、`:shell` / `:anim` 等命令与触控入口（面板按钮）同样可达；2D 示意图 `paper` 卡片在移动端不溢出。
- **I5 中文与字体（0.5 天，可砍）**：评估打包中文字体子集（约 3–4 MB 原始 / gzip ~1.5 MB）；超预算则维持全英文 UI，
  `nameZh` 只进 tooltip 或数据（当前已定英文 ASCII，见阶段 E/F/P 约定）。
- **I6 状态持久化、URL 与导出**：URL 参数 `?mol=water&element=Fe&charge=2&view=3d` 语义与桌面 CLI 一致
  （小写也认）；localStorage 存相机、选择与阶段 F 的视图选项（`schematic` / `shellgap` 等）；导出 `.mol` 用 Blob + `a[download]`（复用阶段 G 的 `molfile_writer`）；
  可选把常用命令映射到 URL（如 `:palette gregtech` ≈ `?palette=gregtech`）。
- **I7 收口：部署 + 文档 + 发版（`web-v1.5.0`）**：静态托管（GitHub Pages 等，子目录要用相对路径）；
  README 加 demo 链接与限制表；devlog 分支 `principles/day75+-*.md` 与 `releasenotes/day75+-*.md`；`web.yml` 生成独立 Release；
  验收 iOS Safari / Android Chrome 各完成一次导入 + 导出；`build.yml` 全程零改动；tag 用 `web-v1.5.0`（不是桌面 `v*`）。

### 1.5 Web 与桌面的差异清单（写跨平台代码时对照）

| 项目 | 桌面 | Web / WebGL2 | 处理方式 |
|---|---|---|---|
| GLSL 版本 | `#version 330 core` | `#version 300 es` + `precision highp float` | `shader.h` 已有分支；新增 shader 照抄 |
| `glPolygonMode` | 可用 | **WebGL 里没有这个函数** | 禁止使用；已用 `#ifndef __EMSCRIPTEN__` 隔离；线框用 `GL_LINES`（阶段 H 晶胞线框也用 `GL_LINES`） |
| `glLineWidth(>1)` | 多数驱动支持 | **常被静默忽略，实际 1 px** | 要粗线就画三角形带；否则接受 1 px 并写进限制 |
| `gl_PointSize` | 需 `GL_PROGRAM_POINT_SIZE` | GLES3 里直接写即可 | 已用 `#ifndef __EMSCRIPTEN__` 隔离 |
| 主循环 | `while` + `glfwWindowShouldClose` | `emscripten_set_main_loop` | 已就位；main 不返回 → 状态必须全局（`inline` 变量） |
| ImGui GLES | 默认 OpenGL3 | `__EMSCRIPTEN__` 下默认 ES2（`#version 100`） | imgui 加 `IMGUI_IMPL_OPENGL_ES3` |
| 打开文件 | 路径 + zenity / Win32 | MEMFS + `<input type=file>` | 阶段 I3 |
| 拖拽 | `glfwSetDropCallback` | 浏览器 `drop` 事件 | 阶段 I3 |
| 键盘 | GLFW key callback | canvas 必须先获得焦点 | 阶段 I4；Vim Shell 的 `:` / 选择器输入框依赖焦点 |
| 窗口缩放 / HiDPI | GLFW 自行处理 | 需 `emscripten_set_resize_callback` + `GLFW_SCALE_TO_MONITOR` | D27 已修 |
| 线程 | 可用 | 默认单线程 | 不引入线程（也不用 `-pthread`） |
| 字体 | 系统字体 | 必须打包/内嵌 | 当前不打包（英文 ASCII）；阶段 I 再评估 |
| 显存/内存上限 | 按显卡 | 浏览器 heap 上限（32 位地址空间） | 阶段 I2 按设备自适应点数 |
| 异常捕获 | 正常 | Emscripten 默认 `DISABLE_EXCEPTION_CATCHING=1` | 接任意外部文件时评估 `-fexceptions` |
| 触控 | 无 | 触摸事件 | 阶段 I4：单指旋转、双指缩放 |
| 动画实例更新 | `glBufferSubData` 电子子区间 | WebGL2 同样支持，但需实测帧率 | 阶段 F 不引入新 GL 调用；阶段 I 在无头 Chromium 实测 |

### 1.6 一次性配置与开放项（解冻 Web 时确认）

- 仓库 Settings → Actions → General → Workflow permissions 允许 `Read and write permissions`（`web.yml` 发 Release 需要）。
- 部署位置：GitHub Pages（public 或 Pro）或其他静态托管，默认按 Pages 排；子路径部署必须相对路径加载 `.wasm`/`.data`。
- 若要 Pages：Settings → Pages → Source 选 `GitHub Actions`。
- `build.yml` 不需要改动；`web.yml` 是独立文件。

### 1.7 Web 风险（备查）

| 风险 | 概率 | 影响 | 应对 |
|---|---|---|---|
| WebGL2 不支持 `glPolygonMode` / 粗线 | 高 | 菱形线框效果打折 | `GL_LINES`；粗线改三角形带 |
| 差异集中爆发 | 中 | 阶段 I 超期 | 解冻首日完整编 wasm + 回归；阶段 D–H 新代码按跨平台差异表检查 |
| 20 万点云在手机上 OOM | 中 | 页面崩 | 按设备自适应上限 |
| `.wasm` + `.data` 体积超标 | 中 | 首屏慢 | 体积预算 + CI 打印；`gt_elements.json` 与字体预算一并计 |
| iOS Safari 的 WebGL2 行为差异 | 中 | 打不开 | 兼容矩阵实测；最坏降级 WebGL1（GLSL 两套） |
| Vim Shell 命令行在触屏 / 软键盘不可用 | 中 | 手机上打不了字 | canvas `tabindex` + 软键盘适配；最坏保留菜单按钮入口（阶段 I4） |
| ImGui 在浏览器里的 IME | 中 | 中文输入/组合键异常 | 当前 UI 英文 ASCII，不影响；I5 若加中文再评估 |

Web 化不改变非目标：不做移动端原生 App、不做 SSR、不做多人协作；只是同一份 C++ 换个运行时。

---

## 2. 晶体与晶胞迭代（已提前为阶段 H，D69–D74，`1.4.0`）

现状：`data/crystal.*`（分数坐标 / 周期近邻 / 复制）、`data/crystal_loader.*`（14 类校验）、
`scene/ionic_scene.*`、`assets/data/crystals/{index,nacl}.json`、`I` 键与原子/离子模型互斥、`--dump-crystal`。

新计划（`atomotheca-ui-plans/vim-ui/plan-vim-ui.md` §10.2，dailyplan 阶段 H）：晶体 JSON 扩展（晶格矢量、分数坐标、电荷、多晶体索引）→
晶胞线框与坐标轴（`GL_LINES`）→ 位点渲染 / 周期边界 / 离子半径比例 → 多晶胞 `cell 1..3` 与实例化 →
内置 5 种晶体（NaCl / CsCl / 金刚石 / 石墨 / 干冰）与切换 → `:new crystal` / `:add ion` 创建。

保留的原约束：世界比例仍只由位点中心包围半径决定（不含球半径）；周期近邻 `t ∈ {-1,0,1}³` 按距离分壳层；既有 NaCl 最小能力必须保持可用。
（原六天草案及更细的旧描述留在 git 历史。）

---

## 3. 分子编辑器（已提前为阶段 G，D62–D68，`1.3.0`）

新计划（`atomotheca-ui-plans/vim-ui/plan-vim-ui.md` §4.6 / §10.1，dailyplan 阶段 G）：
`editor/` 数据层 `MoleculeEditor`（原子 / 键 / 选中 / 撤销栈，纯逻辑不碰 ImGui/GL）→ Edit 模式骨架与 EDITOR 面板（`06-edit.png`）→
放置（过原点且垂直于相机的平面）/ 选择 / 删除 / 移动 → 建键 / 删键 / 键级（1/2/3）→ 撤销 / 重做与键盘全流程（`a x c u r`）→
`molfile_writer` 导出 `.mol`（V2000）并回读校验。

界面约定：左侧 EDITOR 浮层（`ADD ATOM: C N O H S`、`Now selecting: C1`、`BONDS`、`KEYS`）；3D 标签 `C1` / `C2` 与选中红圈；`Esc` 回 Normal 保留编辑内容。
（原七天草案留在 git 历史。）

---

## 4. `2.0.0` 最终收口（原 plan2 阶段 E 草案；原 `1.0.0` 已提前给阶段 E：UI 完成即 1.0）

等阶段 I 与顺延项完成后，按当时状态重排。原四项参考：

1. **架构总收口**：各层目录（`app / chemistry / data / scene / editor / orbital / render / ui`）依赖彻底单向；`main.cpp` 只做调度与单一入口。
2. **性能与渲染统一**：渲染 pass 拆分 / 资源显式依赖、实例化覆盖、透明排序边界写进文档。
3. **文档与示例**：README 功能表、按键表、示例分子/晶体；`docs/data-sources.md` 完整（含 GT 数据来源、阶段 F 层半径公式与 2D 示意图口径）。
4. **发布 `v2.0.0`**：两平台 CI 绿、干净机器可运行、文档与发布说明齐备。

---

## 5. f 轨道形状（7 个，未排）

阶段 A–H（D22–D74）只做 f 区的数据、能级图与轨道选择列表；`ShapeKind` 仍只有 s/p/d 共 9 种形状。
要做 f 轨道需要补 7 个实球谐网格（96×48 分辨率下三角形数量与 LOD 一并评估），并与轨道面板的
「f shape not implemented yet」提示衔接。属独立功能日，不与 D28–D74 混做。

---

## 6. 更早的旧计划

`plan1.md` / `plan2.md` / `plan3.md` 已于 2026-12-19 弃用并移除；内容拆入
[generalplan.md](generalplan.md) / [dailyplan.md](dailyplan.md) / [milestone.md](milestone.md) / 本文件。
需要查历史原文用 `git log --all -- devlog/plan2.md` 等命令。
2026-12-25 的 UI 计划包（Vim 式 Shell + GT 周期表）在 [atomotheca-ui-plans/](atomotheca-ui-plans/README.md)，是阶段 E / P / G / H 的完整原始计划与参考；
阶段 F「原子浏览增强」的详细计划在 [dailyplan.md](dailyplan.md) 阶段 F 与 [generalplan.md](generalplan.md) 的 U/F 约定、接口契约中。

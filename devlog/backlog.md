# Atomotheca 顺延与待排期事项（Backlog，D50+）

> D28–D49 的日程见 [dailyplan.md](dailyplan.md)。下面这些内容**不排入 D28–D49**；
> 阶段 E（UI 重做）收口后再确认顺序与日期。原文散落在旧 `plan2.md` / `plan3.md` 中，
> 这里保留可用的设计参考与已实测结论，避免丢弃上下文。

## 顺延总表

| 项 | 原位置 | 现状与说明 |
|---|---|---|
| **Web / WebAssembly 网页版** | 旧 plan2 阶段 F（原 D50–D56，`web-v1.1.0`） | UI 重做后才解冻；D27 已本地编过 + 无头 Chromium 实测 + `web.yml` / `shell.html`（工作树冻结） |
| **晶体与晶胞迭代** | 旧 plan2 阶段 B（原 D28–D33） | 暂缓；现有 D25 的 NaCl + 最小 loader 必须保持可用；未来作为「结构化学」重启 |
| **分子编辑器** | 旧 plan2 阶段 C（原 D34–D40） | 暂缓 / 可选；`molfile_writer` 导出随之顺延 |
| **f 轨道形状（7 个）** | 未排 | 本轮只做 f 数据与能级/轨道列表（形状 s/p/d 9 种）；见下方说明 |
| **`1.0.0` 最终收口** | 旧 plan2 D46–D49 | 不再绑定 D49；等顺延项完成后作为最终收口日 |

> 用户 2026-12-19 方向：先往**原子 / 结构化学**推进，补全周期表，再重做 UI；Web 等 UI 重做后再做。
> 若「结构化学」还包括晶体 / 能带等新方向，排期前再确认。

---

## 1. Web / WebAssembly

### 1.1 已定决策

| # | 结论 | 影响 |
|---|---|---|
| 1 | 网页版做**完整版**，保留导入本地分子与导出 | 原阶段 F = 7 天，不缩 |
| 2 | 构建是**可选目标**：真正开关是 `emcmake` 工具链，另加 `MV_BUILD_WEB` 防呆 | 桌面构建零改动 |
| 3 | **日常 Release 不带 wasm**，网页版走独立 `web.yml` + `web-v*` tag | `build.yml` 一行不改 |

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
| 浏览器里打不开本地文件 | `openMoleculeDialog()` 返回错误串 | 用户只能看内置示例分子 |
| 拖拽不支持 | Emscripten 的 GLFW 移植没实现 drop | 少一个入口 |
| 触控 / 小屏布局 | 当前面板按 1100×700 设计；UI 重做后按新 App Shell 适配 | 手机上没法用 |
| 体积预算与首屏 | 已测 1.01 MB（gzip ≈399 KB），尚未设 CI 预算/首屏指标 | 可能手机首屏偏慢 |
| 没有部署 | 没有 Pages / 托管配置 | 没有「网页版链接」 |
| 真机兼容性 | 仅在无头 Chromium / SwiftShader 验证 | iOS Safari 等未测 |

### 1.4 七天参考拆解（原 D50–D56；UI 重做后需按新结构重排，编号与天数仅为占位）

> 注意：D50 的构建 + 可选开关 + `web.yml` 大部分已在 D27 提前完成；
> 原方案假设旧面板布局，D53 小屏与 D55 导出需按新 UI / 新 `chemistry` 模块重写。

- **D50 打通构建 + 可选开关 + 独立 `web.yml`**：`MV_BUILD_WEB` 防呆、`web.yml`、打印原始/gzip 体积；
  验收桌面 `--version` 逐字不变、普通工具链开 `MV_BUILD_WEB` 报 FATAL_ERROR、`build.yml` diff 为空。**（已提前完成大半）**
- **D51 首屏、内存与资源清单**：核对 preload 清单（新增数据文件必须放 `assets/` 下）、`-sINITIAL_MEMORY` 与
  `ALLOW_MEMORY_GROWTH`、点云上限按设备自适应、`-sENVIRONMENT=web`、`-sASSERTIONS=0`；
  体积预算：`.wasm` ≤ 4 MB、`.data` ≤ 2 MB、gzip 总计 ≤ 3 MB，CI 打印三个数字。
- **D52 浏览器内文件输入（Web 化核心）**：面板加「打开本地文件」→ 隐藏 `<input type=file accept=".mol,.pdb">` →
  `FileReader` → `FS.createDataFile("/tmp", name, data, true, true)` → 复用现有 `loadMoleculeFile()`；
  拖拽走 canvas 的 HTML5 `dragover`/`drop`（**不要指望 `glfwSetDropCallback`**）；`file_dialog.h` Web 分支改走此路；
  同名文件加递增后缀不覆盖。
- **D53 交互、触控与小屏**：单指旋转、双指捏合缩放；DPR 已在 D27 修复；<700 px 宽「抽屉 + 底部状态栏」；
  canvas `tabindex` 点击聚焦以便接键盘。
- **D54 中文与字体（0.5 天，可砍）**：评估打包中文字体子集（约 3–4 MB 原始 / gzip ~1.5 MB）；超预算则维持全英文 UI，
  `nameZh` 只进 tooltip 或数据。
- **D55 状态持久化、URL 与小文件导出**：URL 参数 `?mol=water&element=Fe&charge=2&view=3d` 语义与桌面 CLI 一致
  （小写也认）；localStorage 存相机与选择；导出 .mol 用 Blob + `a[download]`（依赖编辑器/`molfile_writer`，随编辑器顺延）。
- **D56 收口：部署 + 文档 + 发版（`web-v1.1.0`）**：静态托管（GitHub Pages 等，子目录要用相对路径）；
  README 加 demo 链接与限制表；devlog 分支 `principles/day50-*.md` 与 `releasenotes/day50-*.md`；`CMakeLists` 升 `1.1.0`；打 `web-v1.1.0`（不是 `v1.1.0`），
  `web.yml` 生成独立 Release；验收 iOS Safari / Android Chrome 各完成一次导入+导出；`build.yml` 全程零改动。

### 1.5 Web 与桌面的差异清单（写跨平台代码时对照）

| 项目 | 桌面 | Web / WebGL2 | 处理方式 |
|---|---|---|---|
| GLSL 版本 | `#version 330 core` | `#version 300 es` + `precision highp float` | `shader.h` 已有分支；新增 shader 照抄 |
| `glPolygonMode` | 可用 | **WebGL 里没有这个函数** | 禁止使用；已用 `#ifndef __EMSCRIPTEN__` 隔离；线框用 `GL_LINES` |
| `glLineWidth(>1)` | 多数驱动支持 | **常被静默忽略，实际 1 px** | 要粗线就画三角形带；否则接受 1 px 并写进限制 |
| `gl_PointSize` | 需 `GL_PROGRAM_POINT_SIZE` | GLES3 里直接写即可 | 已用 `#ifndef __EMSCRIPTEN__` 隔离 |
| 主循环 | `while` + `glfwWindowShouldClose` | `emscripten_set_main_loop` | 已就位；main 不返回 → 状态必须全局（`inline` 变量） |
| ImGui GLES | 默认 OpenGL3 | `__EMSCRIPTEN__` 下默认 ES2（`#version 100`） | imgui 加 `IMGUI_IMPL_OPENGL_ES3` |
| 打开文件 | 路径 + zenity / Win32 | MEMFS + `<input type=file>` | 顺延（原 D52） |
| 拖拽 | `glfwSetDropCallback` | 浏览器 `drop` 事件 | 顺延（原 D52） |
| 键盘 | GLFW key callback | canvas 必须先获得焦点 | 顺延（原 D53） |
| 窗口缩放 / HiDPI | GLFW 自行处理 | 需 `emscripten_set_resize_callback` + `GLFW_SCALE_TO_MONITOR` | D27 已修 |
| 线程 | 可用 | 默认单线程 | 不引入线程（也不用 `-pthread`） |
| 字体 | 系统字体 | 必须打包/内嵌 | 原 D54，或维持英文 |
| 显存/内存上限 | 按显卡 | 浏览器 heap 上限（32 位地址空间） | 原 D51 按设备自适应点数 |
| 异常捕获 | 正常 | Emscripten 默认 `DISABLE_EXCEPTION_CATCHING=1` | 接任意外部文件时评估 `-fexceptions` |

### 1.6 一次性配置与开放项（解冻 Web 时确认）

- 仓库 Settings → Actions → General → Workflow permissions 允许 `Read and write permissions`（`web.yml` 发 Release 需要）。
- 部署位置：GitHub Pages（public 或 Pro）或其他静态托管，默认按 Pages 排；子路径部署必须相对路径加载 `.wasm`/`.data`。
- 若要 Pages：Settings → Pages → Source 选 `GitHub Actions`。
- `build.yml` 不需要改动；`web.yml` 是独立文件。

### 1.7 Web 风险（备查）

| 风险 | 概率 | 影响 | 应对 |
|---|---|---|---|
| WebGL2 不支持 `glPolygonMode` / 粗线 | 高 | 菱形线框效果打折 | `GL_LINES`；粗线改三角形带 |
| 差异集中爆发 | 中 | 阶段 F 超期 | 收口日跑 wasm 编译（随冻结暂停，解冻后恢复） |
| 20 万点云在手机上 OOM | 中 | 页面崩 | 按设备自适应上限 |
| `.wasm` + `.data` 体积超标 | 中 | 首屏慢 | 体积预算 + CI 打印 |
| iOS Safari 的 WebGL2 行为差异 | 中 | 打不开 | 兼容矩阵实测；最坏降级 WebGL1（GLSL 两套） |
| ImGui 在浏览器里的软键盘 / IME | 中 | 手机上打不了字 | `tabindex` + char 回调；不行则命令模式仅桌面 |

Web 化不改变非目标：不做移动端原生 App、不做 SSR、不做多人协作；只是同一份 C++ 换个运行时。

---

## 2. 晶体与晶胞迭代（原 plan2 阶段 B 草案）

当前已有：`data/crystal.*`（分数坐标 / 周期近邻 / 复制）、`data/crystal_loader.*`（14 类校验）、
`scene/ionic_scene.*`、`assets/data/crystals/{index,nacl}.json`、`I` 键与原子/离子模型互斥、`--dump-crystal`。

原六天草案（供重启时参考，数值/接口需按当时代码复核）：

1. 晶体数据格式补全与加载器加固（角度、更多校验、错误定位）
2. 晶胞线框与坐标轴（`GL_LINES`，不用 `glPolygonMode` / 粗线）
3. 位点渲染与周期边界（跨胞近邻不重复、不丢）
4. 多晶胞扩展与实例化（沿用实例化球模板）
5. 内置晶体库与切换（至少 5 种：离子晶体 / 原子晶体等）
6. 跨晶胞成键 + 阶段收口（回归、文档、发版）

约束：世界比例仍只由位点中心包围半径决定（不含球半径）；周期近邻 `t ∈ {-1,0,1}³` 按距离分壳层。

---

## 3. 分子编辑器（原 plan2 阶段 C 草案）

原七天草案（供参考）：

1. 编辑模式骨架与放置原子（`app/mode.h`：`View / Edit`；`editor/` 层不碰 ImGui）
2. 选择、删除、移动
3. 建键、删键、键级
4. 撤销与重做（`editor/molecule_editor` 撤销栈）
5. 导出 .mol 与回读校验（`molfile_writer`；Web D55 也依赖）
6. 编辑辅助（吸附、键角提示等）
7. 阶段收口（抽离编辑器、回归、文档、发版；旧版本号 `0.5.0` 已作废，届时重新映射）

---

## 4. `1.0.0` 最终收口（原 plan2 阶段 E 草案）

等顺延项完成后，按当时状态重排。原四项参考：

1. **架构总收口**：六层目录（`app / chemistry / data / scene / editor / orbital / render / ui`）依赖彻底单向；
   `main.cpp` 只做调度与单一入口。
2. **性能与渲染统一**：渲染 pass 拆分 / 资源显式依赖、实例化覆盖、透明排序边界写进文档。
3. **文档与示例**：README 功能表、按键表、示例分子/晶体；`docs/data-sources.md` 完整。
4. **发布 `v1.0.0`**：三平台或两平台 CI 绿、干净机器可运行、文档与发布说明齐备。

---

## 5. f 轨道形状（7 个，未排）

本轮（D28–D49）只做 f 区的数据、能级图与轨道选择列表；`ShapeKind` 仍只有 s/p/d 共 9 种形状。
要做 f 轨道需要补 7 个实球谐网格（96×48 分辨率下三角形数量与 LOD 一并评估），并与轨道面板的
「f shape not implemented yet」提示衔接。属独立功能日，不与 D28–D49 混做。

---

## 6. 更早的旧计划

`plan1.md` / `plan2.md` / `plan3.md` 已于 2026-12-19 弃用并移除；内容拆入
[generalplan.md](generalplan.md) / [dailyplan.md](dailyplan.md) / [milestone.md](milestone.md) / 本文件。
需要查历史原文用 `git log --all -- devlog/plan2.md` 等命令。

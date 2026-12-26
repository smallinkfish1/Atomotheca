# AGENTS.md

Atomotheca（原子典）是一个用 C++17 + OpenGL 3.3 手写的分子与原子结构 3D 可视化程序。
面向使用者的文档在 [README.md](README.md)；开发计划与规则在 [devlog/](devlog/)（`generalplan.md` / `milestone.md` / `dailyplan.md` / `backlog.md`，留在 main）；每日实现原理 `principles/`、截图 `screenshots/` 与发布说明 `releasenotes/` 在 GitHub 的 [devlog 分支](https://github.com/smallinkfish1/Cpp-OpenGL-molecule-viewer/tree/devlog)（本地 worktree：`../molecule-viewer-devlog`）。
本文件只放「代理干活需要、但不该塞进 README」的东西：构建命令、验证方式、架构约束、已知坑。

## 项目概览

- 学习导向的桌面工具，不是工业级产品。不追求渲染百万原子，不做量子化学计算、不做分子动力学。
- 分子查看器已完成：`.mol`(V2000) / `.pdb` 加载、球棍与空间填充模型、轨道相机、Blinn-Phong 双光源、ImGui 面板、射线拾取、键长键角测量、拖拽与文件对话框、无键表时按共价半径推断化学键。
- Atomotheca 模块：**阶段 A（D22–D27）随 `v0.3.2`、阶段 B（化学规则引擎与 118 元素，D28–D33）随 `v0.4.0` 发布；阶段 C（周期表补全，D34–D38）已随 `v0.5.0` 发布；阶段 D（能级图与轨道接入，D39–D42）已收口并随 `v0.6.0` 发布** —— `src/chemistry/` 规则引擎（schema v2 `ElementDatabase`、`AufbauOrder`、`ElectronConfigEngine` 轨道展开与排布式、`transition`）与完整 118 元素 + 20 条例外数据（`assets/data/elements.json`）；旧 `orbital/element.*` 已退场，全部调用点切到 `chemistry::`；周期表已为 118 格（主表 18×7 + 镧系/锕系两行）并带完整元素详情面板（静态属性、电负性 / 半径 / 氧化态按钮）；离子排布已并入 `ElectronConfigEngine::compute(..., charge)`（D36，`|charge| <= 8`）；`ElectronConfigEngine` 内置 119 格中性排布缓存（D37，`getCachedByZ` 指针稳定，`g_configEngine` 共享给面板）；能级图（D39）改为逐轨道读引擎 `OrbitalState`（删除 UI 侧 `splitElectrons` / `paired` / `single`；D40 起按 `rank` 排序、f 区 7 框、`BeginChild` 滚动并自动定位 HOMO）；轨道面板（D41）亚层下拉改读引擎 `subshells`（默认价层 + `All subshells`、元素/电荷切换回退、形状下拉按 l 过滤、选到 f 提示 `f shape not implemented yet`），另有 2D 玻尔视图、3D 原子核与壳层、NaCl 晶体、电子跃迁、3D 轨道形状、电子云。CTest 5 组（`tests/`：数据层 3 组 + `command` 675 / `mode` 18）。**阶段 E 进行中（D43–D45 完成）**：统一主题 `ui/theme.*` + Vim 式 Shell `ui/shell.*`（全屏 `NoInputs` 壳 + 前景 DrawList 底部 32 px 状态栏 / 30 px 命令行）+ 启动页 `ui/startup.*`（无文件参数进 Startup，`j/k`、`Enter`、`1–5`、`;`、鼠标）+ `ui/molecules_panel.*`（示例列表 / 打开 / New 占位）；D45 起命令行可输入并执行第一批 27 条命令（`app/mode.*` 模式与 Esc 优先级、`app/command.*` + `command_table.cpp` 单一命令表、`ui/command_line.*` 输入 / Tab 补全 / 历史、`ui/shell_actions.*` 动作落地与旧面板临时 `panelOrder`），启动页菜单复用命令表，控制面板 / 周期表 / 能级图 / 2D 视图 / Molecules 接回绘制（其余面板 D47 套壳），Normal 下 `Esc` 改为逐层关闭（不再退出，退出用 `:q`）；**下一个开发日 D46 起按 [devlog/dailyplan.md](devlog/dailyplan.md) 推进**：阶段 E Vim 式 Shell（D43–D49，收口 `1.0.0`）→ **阶段 F 原子浏览增强（D50–D56，`1.1.0`）** → 阶段 P GT 周期表（D57–D61，`1.2.0`）→ 阶段 G Vim 式分子编辑器（D62–D68，`1.3.0`）→ 阶段 H 晶体 / 晶胞创建（D69–D74，`1.4.0`）→ 阶段 I Web（D75+，`web-v1.5.0`）→ 最终 `2.0.0`；计划与视觉稿见 `devlog/atomotheca-ui-plans/`（2026-12-25 起替换原 App Shell 方案），顺延项与 Web 参考见 [devlog/backlog.md](devlog/backlog.md)。f 轨道形状、点云跟随原子仍未排期。阶段与版本总览见 [devlog/milestone.md](devlog/milestone.md)，长期规则与契约见 [devlog/generalplan.md](devlog/generalplan.md)。
- 化学数据一律放 `assets/data/*.json`，C++ 代码里禁止硬编码大段化学数据。
- 第 21 天完成架构拆分：`main.cpp` 只做窗口与调度，`app/` `render/` `ui/` `orbital/` 四层，依赖单向向下。
- **最终形态包含网页版**：同一份 C++ 用 Emscripten 编成 WebAssembly 跑在浏览器里（不是另写一套前端）。
  Web 构建自第 10–14 天就存在；2026-12-19 已用 Emscripten 3.1.69 打通并做无头 Chromium 实测
  （见「Web / WASM 的验证边界」）。完整网页版（文件导入/导出、触控、小屏、部署）现为 **阶段 I（D75+，`web-v1.5.0`）**，
  按 [devlog/backlog.md](devlog/backlog.md) 等 E/F/P/G/H 完成后解冻；当前工作树里的 Web 改动冻结未提交。

### 技术栈（已锁定，不要更换）

| 用途 | 选型 | 说明 |
|---|---|---|
| 语言 | C++17 | 不用 C++20 特性 |
| 图形 API | OpenGL 3.3 Core | 不用 Vulkan / DirectX |
| 窗口与输入 | GLFW 3.4（≥ 3.3） | 不用 SDL、不用平台原生窗口 API |
| 函数加载 | GLAD | `external/glad/`，随仓库提供 |
| 数学库 | GLM | 系统包或 `external/glm/` |
| UI | Dear ImGui 1.90.9 | 不用 Qt、不用 Web 前端 |
| 构建 | CMake ≥ 3.16 | |
| JSON | nlohmann/json 3.11.3 单头文件 | `external/json/nlohmann/json.hpp`，随仓库提供 |
| 脚本 | Python 3 | 只用于生成测试资源，不参与运行时 |

- 禁止引入：Qt、SDL、Vulkan、bgfx、assimp、任何需要包管理器安装的运行时依赖、任何体积超过 5 MB 的第三方库。

## 环境准备

```bash
sudo apt install build-essential cmake git libglfw3-dev libgl1-mesa-dev libglm-dev
git clone --depth 1 --branch v1.90.9 https://github.com/ocornut/imgui.git external/imgui
```

- `external/glad/`、`external/json/`、`external/glm/` 已随仓库提供，不要重复下载。
- `external/imgui/` 必须自己 clone（已被 gitignore）。
- `external/glfw/` 只在交叉编译时 clone；原生构建优先用系统 `libglfw3-dev`。
  原因：源码编 GLFW 3.4 的 X11 后端还需要 `libxinerama-dev`、`libxcursor-dev`、`libxi-dev`、`libxrandr-dev`，而 `libglfw3-dev` 已经把这些依赖编进去了。
- 用户机器：Debian 13，NVIDIA GTX 1650，OpenGL 3.3.0。

## 构建与运行

```bash
# Linux 原生（默认走系统 GLFW）
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
./build/molecule_viewer

# 交叉编译 Windows
git clone --depth 1 --branch 3.4 https://github.com/glfw/glfw.git external/glfw
cmake -S . -B build-win -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain-mingw64.cmake
cmake --build build-win -j$(nproc)

# Web / WASM（需要 emsdk 3.1.69 已 activate；或本沙箱的包装脚本）
# 本沙箱：/home/tony/.cache/mv-scripts/with_em.sh emcmake cmake -S . -B build-web -DCMAKE_BUILD_TYPE=Release -DMV_BUILD_WEB=ON
emcmake cmake -S . -B build-web -DCMAKE_BUILD_TYPE=Release -DMV_BUILD_WEB=ON
cmake --build build-web -j$(nproc)
cd build-web && python3 -m http.server 8765
# 浏览器打开 http://localhost:8765/molecule_viewer.html（必须 HTTP，file:// 不行）
```

- **Web 是可选构建目标**：不跑上面这三行，桌面构建完全不受影响。开关是工具链本身
  （`emcmake` vs `cmake`）；`MV_BUILD_WEB=ON` 只做防呆 —— 普通工具链误开会在 configure 阶段
  `FATAL_ERROR`（`MV_BUILD_WEB=ON 需要 emcmake 工具链。`），不会静默产出桌面 exe。
- Web 产物：`molecule_viewer.{html,js,wasm,data}`（Release 约 1.01 MB，gzip ≈ 399 KB），
  `.data` 用 `--preload-file` 打包 `assets/` 与 `src/shaders/`；页面外壳是 `web/shell.html`。
- 本沙箱工具链在 `/home/tony/.local/emscripten-root`（Debian 3.1.69 .deb 解包），
  `with_em.sh` 设置 `EM_CONFIG`/`PATH`/`LD_LIBRARY_PATH`；直接 `which emcc` 找不到是正常的。
- 网页版产物**不进日常 Release**，走独立 workflow `web.yml` + `web-v*` tag。

- 构建必须零告警。当前基线：GNU 14.2.0，0 warning。新增告警视为未完成。
- 不要 `rm -rf build/`（文件数超过安全删除阈值会被拦）。要全新构建就用独立目录，如 `cmake-build-fresh`、`cmake-build-<用途>`（已被 `.gitignore` 的 `cmake-build-*/` 覆盖），或用 `cmake -E remove_directory`。
- 资源走相对路径，三级回退：当前工作目录 → exe 目录 → exe 上级。所以在项目根目录或 `build/` 里运行都能找到 `assets/` 与 `src/shaders/`。
- 改过 `CMakeLists.txt` 里 GLFW 的选择逻辑后，注意 `CMakeCache.txt` 里的旧值：历史上用 `set(... FORCE)` 写过 `GLFW_BUILD_X11=OFF`，不清缓存会一直编出 null 后端。

## 测试与验证

第 27 天起有 CTest 单元测试（`tests/`），第 28–33 天数据层 3 组（`element_data`、`crystal_data`、`chemistry_data`），
D45 新增 `command`（命令表 / 解析 / 补全，675 checks）与 `mode`（模式与 Esc 优先级，18 checks）共 5 组；
`mv_data` 只链 `chemistry/{element_database,aufbau_order,electron_config,transition}.cpp` + `data/{crystal,crystal_loader}.cpp` + json，
`test_command` / `test_mode` 只链 `app/`、`orbital/` 纯逻辑 + `mv_data`，**都不链 glad / GLFW / ImGui**，无窗口可跑；其余验证靠下面的命令，全部要真跑：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
ctest --test-dir build --output-on-failure   # 期望 5/5 passed：element_data 6457、crystal_data 48、chemistry_data 28170、command 675、mode 18 checks

./build/molecule_viewer --help
./build/molecule_viewer --version
./build/molecule_viewer --dump Fe     # 期望统一报告：config 1s2 2s2 2p6 3s2 3p6 3d6 4s2（Fe2+/Fe3+ 3d6 / 3d5）；
                                      # neutron count 30、block d、covalent radius 1.32 A、Fe2+ 78 pm / Fe3+ 64.5 pm
./build/molecule_viewer --dump Na     # 期望 neutron count 12、block s、Na+ 102 pm
./build/molecule_viewer --dump Cl     # 期望 neutron count 18、block p、Cl- 181 pm
./build/molecule_viewer --dump Cr     # 期望 block d、Cr3+ 61.5 pm、Cr6+ n/a（六配位无可靠值）
./build/molecule_viewer --dump C      # 期望 block p、commonIons 为空（碳不形成简单离子）
./build/molecule_viewer --dump O      # 期望 config 1s2 2s2 2p4、electronegativity 3.44、oxidation states -2,-1
./build/molecule_viewer --dump fe     # 小写应自动纠正
./build/molecule_viewer --dump Xx     # 期望退出码 255 并列出可用符号（118 个）
./build/molecule_viewer --dump Cr     # 期望 3d5 4s1（例外元素），Cr3+ 为 3d3
./build/molecule_viewer --dump Cu     # 期望 3d10 4s1（例外元素），Cu+ 为 3d10
./build/molecule_viewer --dump-table  # 期望 1–7 周期（118 格）；第 6/7 周期 f 区按 group=3 占位：Cs Ba La Hf … / Fr Ra Ac Rf …
./build/molecule_viewer --dump-levels Fe  # 期望 4s 行出现在 3d 行【之后】（文本从上到下 = 能量从高到低）
./build/molecule_viewer --dump-levels Ca  # 4s 已满，上方应有空的 3d 占位（next to fill）
./build/molecule_viewer --dump-shells Fe     # 期望 shells 4 [2 8 14 2]、nucleus 26 p + 30 n
./build/molecule_viewer --dump-shells Fe 2   # 期望 shells 3 [2 8 14]、24 个电子（4s 先失）
./build/molecule_viewer --dump-shells O      # 期望 shells 2 [2 6]
./build/molecule_viewer --dump-shells Fe 27  # 期望退出码 255：电荷超出 [-4, 26]
./build/molecule_viewer --dump-cache-stats   # 期望 hits 11682 / misses 118 / pointers stable / all valid，退出码 0
./build/molecule_viewer --dump-orbital s    # 期望 bbox 三轴都是 ±1.000，winding 0 reversed，volume 99.3%，degenerate 96
./build/molecule_viewer --dump-orbital pz   # 期望 bbox z=±1.000 而 x/y=±0.500；剖面 y-z 是两个相切的球
./build/molecule_viewer --dump-orbital dxy  # 期望 bbox x/y=±0.768、z=±0.384，4 瓣，volume 98.7%
./build/molecule_viewer --dump-orbital dz2  # 期望 bbox x/y=±0.500、z=±1.000，3 瓣（两极 + 腰环），volume 98.8%
./build/molecule_viewer --dump-cloud 2s   # 期望 <r> 6.00/6.00、r nodes 1 个且在 r=2.00 a0
./build/molecule_viewer --dump-cloud 3s   # 期望 2 个节面在 1.90 / 7.10 a0，KS 偏差 < 0.0096
./build/molecule_viewer --dump-cloud 6s   # 期望 5 个节面、<r> 54.00/54.00、r98 84.4 a0
./build/molecule_viewer --dump-cloud 3dz2 # 期望 3 瓣、<cos2> 0.523/0.524、dir trials ≈ 5/point
./build/molecule_viewer --dump-cloud 2d   # 期望退出码 255：n=2 没有 l=2
./build/molecule_viewer --dump-atom3d Fe          # 期望 56 spheres (26 p + 30 n)、82 instances -> 1 draw call
./build/molecule_viewer --dump-atom3d Fe 2        # 期望 Fe2+ 的 24 个电子、壳层数随之减少
./build/molecule_viewer --dump-crystal nacl       # 期望 8 sites、Na-Cl 282.000 pm x6、shells 6
./build/molecule_viewer --dump-crystal nacl 2     # 期望 64 spheres（2x2x2）
./build/molecule_viewer --dump-crystal nacl 0     # 期望退出码 255：复制次数只能 1..3
./build/molecule_viewer --dump-transition H       # 期望 1s -> 2s / 2p / 3s（121.6 / 102.6 nm，非可见）
./build/molecule_viewer --dump-transition H 0 2p 3s  # 期望 656.4 nm  1.889 eV  red  visible（H-alpha，Rydberg）
./build/molecule_viewer --dump-transition Na      # 期望 2p -> 3s / 3p …（查 transitions.json，589.3 nm yellow）
```

- `--dump` 是纯数据层验证，不打开窗口，可在无显卡环境跑。改数据层必须跑这套。
- **重构类改动**（只挪代码不动逻辑）的验收标准是「输出逐字相同」：把上面所有 `--dump*` 的
  输出和改动前对比，数字、缩进、标点都必须一致。任何数字变化都说明搬错了，不是「浮动」。
- 分层约束可以机器检查：`grep -rnE "^[[:space:]]*#[[:space:]]*include[[:space:]]*<glad" src/`
  应恰好返回 3 行（`main.cpp`、`shader.h`、`render/renderer.cpp`）。
  别写成 `grep -rl glad src/`：注释里的「不 include <glad>」也会被命中。
- 改渲染、UI、交互：编译通过不足以证明正确，必须真的看一眼画面。
- **2026-12-19 晚用户追加授权（阶段 B 起）：开发过程中可自行启动 GUI 截图做界面自检**；截完关闭自己启动的进程，
  不要留后台窗口；截图放 devlog 分支 `screenshots/dayNN-描述.png`。界面/交互改动仍要把**预期结果**写进当日原理文档
  （`principles/dayNN-主题.md`），数据层用 `--dump*` + `ctest` 验证。未获此类授权时不要自动截图。
- 沙箱有 GPU（2026-12-13 实测：`DISPLAY=:0`、`/dev/dri/card0`、`GLFW` 拿到 `OpenGL 3.3.0 NVIDIA 615.71.09 / GeForce GTX 1650`）。
  真要截图时：`./build/molecule_viewer &` → `WID=$(xwininfo -root -tree | grep -i atomotheca | awk '{print $1}')`
  → `import -window "$WID" /tmp/shot.png`（抓 root 会因锁屏只拿到壁纸）。
  没有 `xdotool`，要看某个面板只能临时改初值 → 编到独立目录（`cmake-build-shot`）→ 截完改回来并 grep 确认无残留。
- 没有截图/没有 GPU 时，涉及窗口的结论写「未实机验证」，不许写成「已验证」。
- 一个只有真机能发现的问题：**ImGui 默认字体只有 ASCII**，任何中文字面量
  进了 UI 就渲染成 `???`。`setStatus()` 就踩过（从第 10 天潜伏到第 23 天）。
- 118 个元素逐个对照权威排布核对过（20 条例外补丁显式写进 `elements.json`，由 `test_chemistry.cpp` 逐条断言，`test_element.cpp` 遍历 118 个）；新增/修改数据时同样逐个核，不要只看总数。
- 例外必须显式写进 JSON：Cr 是 `3d5 4s1`、Cu 是 `3d10 4s1`，都不是 Madelung 规则的产物。数据层不做「规则修正」，算出来的和权威值不一致时以 JSON 为准。

### Web / WASM 的验证边界

- **现状（2026-12-19）**：已用 Emscripten 3.1.69（`emcmake` + build）编出四件产物，0 告警；
  在无头 Chromium（WebGL2 / SwiftShader）里实测：控制台 `Molecule Viewer v0.3.2 (WebAssembly)`、
  `OpenGL ES 3.0 (WebGL 2.0)`、`Loaded: methane.mol`，面板/周期表/球棍渲染与 `L`/`P`/`A` 交互正常。
  原理与验证命令见 devlog 分支 `principles/day27-wasm编译实现原理.md`（原使用说明已移除）。
- 能跑的是**内置示例分子与全部可视化**；本地文件对话框 / 拖拽在 Web 上仍不可用
  （`file_dialog.h` 直接报错，`drop_callback` 已 `#ifndef __EMSCRIPTEN__`），也没有触控与小屏布局。
  完整网页版按 [devlog/backlog.md](devlog/backlog.md) 后移到 **阶段 I（D75+）**；具体日期待 E/F/P/G/H 之后排。
  **2026-12-19 工作树里的 Web 改动（`web/`、`web.yml`、CMake/AGENTS/input 的 Web 段落）尚未提交，冻结到阶段 I（D75+），D28–D74 不要动。**
- **从 D22 起每个阶段收口日必须跑一次 wasm 编译**（`emcmake` + build）。2026-12-19 起 CI 由
  `.github/workflows/web.yml`（push `main` / `workflow_dispatch`，装 emsdk 3.1.69）自动跑并上传
  artifact `molecule-viewer-web`；**`build.yml` 一行不改**。
- 写新代码前先看 [devlog/backlog.md](devlog/backlog.md)「Web 与桌面的差异清单」：`glPolygonMode` 在 WebGL 里不存在（已 `#ifndef __EMSCRIPTEN__`
  隔离）、`glLineWidth(>1)` 常被静默忽略成 1 px、`gl_PointSize` 在 GLES3 里不需要 `GL_PROGRAM_POINT_SIZE`；
  ImGui 在 `__EMSCRIPTEN__` 下默认选 ES2，必须给 imgui 加 `IMGUI_IMPL_OPENGL_ES3`。
- 无头验证方法：`build-web/` 起 `python3 -m http.server 8765`，用 Playwright-core + 本机 Chromium
  headless（`--use-gl=angle --use-angle=swiftshader`）打开 `http://127.0.0.1:8765/molecule_viewer.html`；
  注意环境有代理变量，curl/node 需 `--noproxy '*'` 或 `NO_PROXY=127.0.0.1,localhost`。
- `build-web/` 被 `.gitignore` 的 `build-*/` 覆盖，产物与打包 `molecule-viewer-web.zip` 不会误提交。

**版本号数法**（2026-12-13 定；规则全文见 [devlog/generalplan.md](devlog/generalplan.md)「版本号规则」）：
阶段 A–D 为 `0.x`（`0.3`–`0.6`）；**UI 完成即 `1.0.0`**（阶段 E 收口 `1.0.0`），之后延续 `1.x`（F `1.1.0` → P `1.2.0` → G `1.3.0` → H `1.4.0`），最终收口 `2.0.0`；
**第二位 = 阶段**（A `0.3` / B `0.4` 化学引擎 / C `0.5` 周期表补全 / D `0.6` 能级图与轨道 / E `1.0` Vim 式 Shell（UI 完成即 1.0）；1.x 线：F `1.1` 原子浏览增强 / P `1.2` GT 周期表 / G `1.3` 分子编辑器 / H `1.4` 晶体创建 / Web `web-v1.5.0` 独立线，阶段 I D75+）；
**第三位 = 该阶段第几次发布**（`.0` 起，只增不减、不复用）。
中途提前发版消耗一个 patch 号，收口日取「下一个未用号」；`2.0.0` 只在最终收口日。
**预发布**：`CMakeLists.txt` 的 `project(VERSION)` 只写数字 `x.y.z`，后缀放同文件 `MV_VERSION_SUFFIX`（当前 `"-alpha3"`，正常发布留空），`--version` 打印 `v0.7.0-alpha3`；CI 对预发布 tag 截掉 `-xxx` 后缀按 `0.7.0` 匹配 `releasenotes` 的 `version`；`build.yml` 只把 `-beta` / `-rc` 自动标 prerelease，`-alpha` 需在 GitHub Release 页手动勾选 Pre-release。
发版前 `git tag --sort=-v:refname | head -5` 核对，**已发过的号不许回收**。

**两条发布线不能混**（2026-12-12 定；见 [devlog/generalplan.md](devlog/generalplan.md)「两条发布线」）：

| 线 | 触发 | 产物 | 产物去向 |
|---|---|---|---|
| 桌面 | `build.yml`，`v*` tag | 两个桌面包（Linux tar.gz + Windows MSVC zip） | Release 附件 |
| 网页版 | `web.yml`（2026-12-19 已建，阶段 I D75+ 使用），push `main` 只传 artifact；`web-v*` tag | `.html/.js/.wasm/.data` | 独立 Release + 静态托管 |

- **`build.yml` 里永远不出现 wasm 步骤。** 日常阶段收口的 Release **不带任何 wasm 文件**，
  web 编译只上临时 artifact 做「还能编过」的回归看守。
- 网页版只在用户说「这个大功能做完了、发一次」时打 `web-v*` tag，不由阶段收口自动触发。
- 想编网页版属于**可选目标**：开关是工具链本身（`emcmake` vs `cmake`）；`MV_BUILD_WEB` 只是防呆，
  桌面构建不读它。


## 目录结构

第 21 天按层切过，**依赖只能向下**：`main → {render, ui} → app → orbital`。
括号里是「它能不能碰 OpenGL」。

```
src/
├── main.cpp           239   入口 / 窗口装配 / renderFrame 调度（含 updateExcitation）/ 清理（碰 GL）
├── app/                     应用层：不碰 GL，不碰 ImGui（input.cpp 例外：读 ImGui 的 WantCapture；mode / command 为纯逻辑）
│   ├── app_state.h    269   全部全局状态与常量（inline 变量）+ `using ShellMode = app::Mode` / `ShellState g_shell`（mode / startupIndex / commandReturn / commandLine / panelOrder）+ `g_molecules` + 晶体/原子模型互斥入口 + `g_transitions` / `g_excitation` / `g_configEngine`
│   ├── atom_state.h    92   当前原子：z / charge / view + 3D 模型三个开关 + select/addCharge/registeredIon
│   ├── ionic_state.h   34   离子晶体：visible / crystalIndex / repeat / radiusScale
│   ├── view_mode.h     31   ViewMode { Atom2D, Atom3D }
│   ├── excitation.h    82 / .cpp 96   第 26 天：跃迁三相位（Idle/Absorb/Emit）+ displayedShells 副本
│   ├── camera.h        72   球坐标 → position / viewAt / view / projection / fitToRadius
│   ├── window.h        39   第 27 天：窗口 / ImGui / 三库预加载的声明（不碰 GL）
│   ├── window.cpp     124   第 27 天：GLFW 初始化与错误文案、窗口创建、ImGui 初始化/销毁、Web 预加载
│   ├── scene.h         74   分子、元素库、晶体库、跃迁表、几何工具的声明
│   ├── scene.cpp      239   加载文件、元素库/晶体库/跃迁表、状态提示、原子半径、键模型、邻居与键角、分子隐藏判断、启动摘要打印
│   ├── input.h         18   input::attach()
│   ├── input.cpp      319   鼠标 / 滚轮 / 键盘（V / A / N / E / I / + / -）/ 拖拽回调 + 拾取（D45 起 Normal / Command / Startup 被 Shell 的 WantCapture 屏蔽）
│   ├── mode.h          60 / .cpp 49   阶段 E（D45）：`Mode` 四态、`EscAction` / `EscContext`、`decideEsc` 7 级优先级、`modeName`
│   ├── command.h      122  阶段 E（D45）：命令接口 —— `CommandSpec` / `CommandResult` / `CommandAction`、`CommandRegistry` 声明
│   ├── command.cpp    352   阶段 E（D45）：`parseLine`（冒号 / 引号 / `!` / 缩写优先 / 歧义）、`complete` 命令名补全、`helpText`
│   ├── command_table.cpp 445   阶段 E（D45）：唯一 27 条 `CommandSpec` 表 + 各命令纯处理器（只校验并返回动作）
│   ├── cli.h           30   cli::Options / cli::parse()
│   └── cli.cpp       1103   --help / --version / 十个 --dump（含 --dump-transition / --dump-cache-stats）；全部输出英文 ASCII
├── render/                  渲染层：唯一调用 OpenGL 的地方
│   ├── renderer.h     104   init / shutdown / printContextInfo / drawScene / sync* / cloudStats / 各批次 draw
│   └── renderer.cpp  1222   初始 GL 状态 + 着色器 + uniform 缓存 + 网格上传 + 三阶段绘制编排 + 原子/晶体实例批次 + 3D 壳层闪光 + 释放
├── ui/                      ImGui 层：不碰 GL
│   ├── theme.h 74 / .cpp 103   阶段 E（D43）色板、方角细边框 `applyTheme()`、`drawModeBlock()`
│   ├── shell.h 24 / .cpp 508   阶段 E（D43–D45）Vim 式 Shell：全屏 `NoInputs` 壳 + 前景 DrawList 底部两行 + 模式路由 / `decideEsc` 执行 / Normal 快捷键接管 / 接回旧面板绘制（超 420 行预算，待整理）
│   ├── command_line.h 51 / .cpp 326   阶段 E（D45）Command 输入：`CommandLineState`、字符队列、Tab 补全循环、Up/Down 历史、Ctrl+U/W、候选弹窗与输入行绘制
│   ├── shell_actions.h 39 / .cpp 417   阶段 E（D45）命令动作落地：打开 / 重载文件、开面板、改电荷 / 元素 / 视图 / 轨道 / 云 / 晶体、`panelOrder` 栈与 `:close` / `:only`
│   ├── startup.h 32 / .cpp 290   阶段 E（D44）启动页：`~` 列、字距标题、5 项菜单、键位提示、`j/k` / `Enter` / `1–5` / `;` / 鼠标
│   ├── molecules_panel.h 24 / .cpp 131   阶段 E（D44）Molecules 浮层：示例列表（桌面扫描 / Web 固定 10 项）、打开文件、New 占位
│   ├── control_panel.h 22   主面板与 3D 标签声明
│   ├── control_panel.cpp 549 主控制面板 + 选择详情 + 键位表 + IONIC CRYSTAL 段 + 3D 标签
│   ├── periodic_table.h 45 / .cpp 548   18 族网格（118 格）+ 族号表头 + 详情区 + 键位提示 + ASCII（只当 AtomState 的编辑器）
│   ├── energy_diagram.h 78 / .cpp 718   逐轨道读引擎 OrbitalState、按 rank 排序、f 区 7 框、BeginChild 滚动定位 HOMO、吸收/发射箭头与光子行、ASCII
│   ├── orbital_panel.h 65 / .cpp 284   轨道形状 + 亚层选择：读引擎 subshells、价层过滤 / All subshells、回退、形状按 l 过滤、f 提示
│   ├── cloud_panel.h   47 / .cpp 88     电子云控件（n / 角向 / 点数 / 点径 / 不透明度）
│   └── atom_view_2d.h  32 / .cpp 346    2D 玻尔视图：密堆质子 + 同心壳层 + 电子点（含跃迁跳层高亮）
├── data/                    纯数据 / 纯数学：不碰 GL、不碰 ImGui、**连 glm 都不碰**
│   ├── nucleus_layout.h 55 / .cpp 137  核内核子格点（六方层堆 + 距离排序 + 哈希分质子/中子）
│   ├── crystal.h      116 / .cpp 183   晶格矢量 + 分数坐标 + 复制 + 周期近邻壳层
│   └── crystal_loader.h 52 / .cpp 360  晶体 JSON 的解析与校验（14 类拒绝）+ 清单式数据库
├── scene/                   数据 → 实例：只算变换，不碰 GL
│   ├── sphere_instance.h 33             一个球的实例数据（原子/离子共用；字段布局=渲染契约）
│   ├── atom_scene.h    78 / .cpp 213    核 + 电子壳层 → SphereInstance / ShellInstance + `--dump-atom3d` 报告
│   ├── ion_species.h   45 / .cpp 43     (元素, 电荷) → 半径 + 颜色
│   └── ionic_scene.h   79 / .cpp 248    晶体位点 → SphereInstance + `--dump-crystal` 报告
├── chemistry/               第 28–36 天：化学规则引擎（不碰 GL / ImGui / glm，不解析 JSON 以外的东西）
│   ├── orbital_state.h      19   OrbitalState{ml, spinUp, spinDown}
│   ├── element_database.h 120 / .cpp 713   schema v2 加载、校验、查询、categoryOf、activeDatabase
│   ├── aufbau_order.h      43 / .cpp 148   Madelung 顺序、容量、rank、亚层文字工具
│   ├── electron_config.h  124 / .cpp 384   填充、例外补丁、电荷修正（离子排布）、泡利/洪特展开、排布式、中性缓存
│   └── transition.h        84 / .cpp 356   D26 跃迁（Rydberg / transitions.json / 光谱色 / 激发目标）迁入
├── orbital/                 纯数学几何（不碰 GL、不碰 ImGui）
│   ├── shape.h   105 / .cpp 719   s/p 球拼 + d 球谐变形 + 梯度法线 + 体积自检 + ASCII
│   └── cloud.h   102 / .cpp 777   径向函数 + 实球谐 + CDF 反演 + 球面拒绝 + 四类自检
├── shader.h           178   着色器编译与 uniform 封装（碰 GL）
├── sphere.h           105   UV 球网格生成（纯数学）
├── cylinder.h          80   圆柱侧面网格
├── molecule.h         100   Atom / Bond / Molecule、元素样式表
├── molfile.h          473   .mol / .pdb 解析、键推断、包围盒居中
├── picking.h          133   屏幕坐标 → 射线 → 原子命中
├── path_utils.h       105   资源路径三级回退
├── file_dialog.h      267   系统文件对话框（Win32 / zenity / osascript）
└── shaders/                 sphere / cylinder / orbital / cloud / atom（实例化球）的 vert+frag

tests/             第 27 天起 CTest 数据层单测（check.h / test_element.cpp / test_crystal.cpp / test_chemistry.cpp / CMakeLists.txt）
                   只链 chemistry/*.cpp + data/crystal*.cpp + json，不链 glad / GLFW / ImGui

assets/            示例分子 .mol / .pdb，以及 data/elements.json（schema v2，118 个元素）、
                   data/crystals/{index,nacl}.json、data/transitions.json（7 条示意谱线）
devlog/            开发计划与规则（generalplan / milestone / dailyplan / backlog，留在 main）
                   每日原理/截图/发布说明在独立 `devlog` 分支（principles/、screenshots/、releasenotes/；本地 worktree ../molecule-viewer-devlog）
web/shell.html     Web 页面外壳（整页 canvas + 加载遮罩，替换 Emscripten 默认模板）
.github/workflows/ build.yml（桌面两平台发布：Linux + Windows MSVC，用户维护）+ web.yml（WebAssembly artifact 验证）
external/          glad、json、glm 随仓库；imgui、glfw 由使用者 clone
```

检查分层的最快方式（应该只有这三行结果）：

```bash
# 只匹配真正的 include 行。不能直接 grep glad —— orbital/*.h 的注释里
# 就写着「本文件【不】include <glad/glad.h>」，会被误命中。
grep -rnE "^[[:space:]]*#[[:space:]]*include[[:space:]]*<glad" src/
# 期望恰好三行：src/shader.h、src/render/renderer.cpp、src/main.cpp
```

## 代码风格

- 注释用中文，标识符用英文。注释要写「为什么」，不要写「这里初始化」。
- 头文件用 `#pragma once`；`.h` 只放声明，实现放 `.cpp`。
- 优先 `std::vector`、`std::string`、`std::unique_ptr`，不用裸 `new`。
- 不用模板元编程、不用复杂宏、不用 `std::enable_if` 这类炫技写法。
- 关键数学公式、OpenGL 状态机操作必须写注释。
- 分层（第 21 天后）：只有 `main.cpp`、`shader.h`、`render/renderer.cpp` 可以 `#include <glad/glad.h>`；
  `app/*`、`ui/*`、`orbital/*`、`molecule.h`、`molfile.h` 一律不许碰 OpenGL。
  需要 GPU 数据的 UI 用参数注入（`main` 传 `render::cloudStats()` 进去），不要让 ui include render。
- 平台相关代码只能出现在 `path_utils.h`、`file_dialog.h` 这类适配文件里，并且用 `#ifdef` 隔离。
- **控制台输出只能用英文 ASCII**（D26 起）：`std::cout` / `std::cerr` / `printf` / 报错串 / 文件对话框标题
  一律英文，不打印 `nameZh`。原因是终端/CI 编码不一致会造成乱码；中文只进注释、文档和 JSON 数据。
  改完用字符串字面量扫描确认零非 ASCII（见当日文档）。

## 架构铁律

1. **模块化**：不把所有逻辑塞进 `main.cpp`。它只能是入口和主循环调度器；渲染 / 业务 / UI / 数据四层分开。
   第 21 天已落地：`main.cpp` 368 行，`app/` `render/` `ui/` `orbital/` 四层，依赖只能向下；第 27 天 244 行（阶段收口上限 ≤300）。
   新功能一律往对应的层里加，**不要**再往 `main.cpp` 里堆。
2. **为跨平台与重构留后路**：OpenGL 之上保留可抽出的 `Renderer` / `Mesh` 边界；化学模块与渲染后端解耦。
3. **性能警觉**：渲染循环内禁止动态分配（`new`、`push_back` 扩容），网格与缓冲区在循环外构建；原子球体未来要走向 per-instance 数据，不要每帧重建 VBO。
4. **零基础友好**：给代码前先说明这段在 CPU / GPU / 显存上做了什么；不用用户没学过的语法。
5. **不推翻重来**：在原代码上增量演进，不改技术栈、不换架构风格。

## 开发工作流

- **默认一次只推进一天**。用户说「开始第 N 天」时，只输出第 N 天，不要顺手把后面几天写了；
  只有用户明确要求连续推进多天（例如「做完阶段 B」）时，才按天连着做，每天仍独立提交、独立文档与独立记录。
- 每天的输出固定六段：今日目标 / 核心概念 / 架构建议 / 代码实现（改现有文件要给修改前后对比）/ 编译与验证 / 排错清单。
- 每天收尾产出四样（写在 **`devlog` 分支**的 worktree `../molecule-viewer-devlog/`；没有就先 `git worktree add ../molecule-viewer-devlog devlog`）：
  - `principles/dayNN-主题.md`（面向零基础的原理推导 + 逐文件「改了什么/为什么改/影响哪些行为」+ 可直接复制的 Git commit 建议 + 用户视角的「今日功能的变化与修改」：能力增量、行为变化、命令行变化、本版不支持什么）
  - `releasenotes/dayNN-主题.md`（front matter 写 `version` / `day` / `title`，正文即发布说明；CI 打 tag 时直接拿它当 Release 正文）
  - 截图（如有）放 `screenshots/dayNN-描述.png`
  - 一份 zip（代码按原路径打包，不提交 git）；「使用说明」已取消，不再单独写
- **每天同步维护 README.md**（2026-12-20 用户约定）：功能、操作快捷键、面板、命令行、目录结构或版本有变化时，当天随代码一起改 `README.md` 并提交，不再只给建议；README 里引用的 `--dump*` 示例输出必须与实际运行逐字一致。
- 收尾同步更新 `devlog` 分支根目录 `README.md` 的索引表、本文的进度表，以及 main 的 `devlog/milestone.md`、`devlog/dailyplan.md`、`devlog/generalplan.md`；四份计划文档仍在 main，改计划直接改 main 的 `devlog/`。
- **日志与计划分属两个分支**：`main` 只留代码、README/AGENTS 与四份计划；`devlog` 分支根目录只留 `README.md`、`.gitignore` 和 `principles/`、`screenshots/`、`releasenotes/` 三个文件夹（保留历史）。`devlog` 分支改完在 worktree 里 commit 并 `git push origin devlog`；打 `v*` tag 前必须先推。`main` 的 `.gitignore` 已忽略 `devlog/*.zip`，不要把日志目录再提交回 main。

## 当前进度

| 阶段 | 内容 | 状态 |
|---|---|---|
| Day 1–6 | 窗口、GLAD、VBO/VAO/EBO、GLM、轨道相机、球体与光照 | 完成 |
| Day 7–9 | 球棍模型、空间填充与 Z-fighting、CPK 配色与双光源 | 完成 |
| Day 10–14 | .mol/.pdb 解析、ImGui 面板、射线拾取、跨平台路径、Emscripten | 完成（Web 2026-12-19 起实测可运行，见 D27 补记） |
| 附加 | 拖拽与文件对话框、CI（Linux + Windows MSVC）、MinGW 本地交叉编译 | 完成（CI 的 MinGW job 已于 2026-12-19 移除，Windows 只发 MSVC 包） |
| Day 15 | 元素数据库 + 电子排布（Atomotheca 第 1 天） | 完成 |
| Day 16 | ImGui 元素周期表面板（18 族网格、族号表头、点击详情、离子切换、`--dump-table`） | 完成 |
| Day 17 | 2D 能级图（能量顺序 + 洪特规则箭头、占位空层、`--dump-levels`） | 完成 |
| Day 18 | 3D s / p 轨道形状（球 + 双瓣、半透明 + Fresnel、p_x/p_y/p_z 红绿蓝、`--dump-orbital`） | 完成 |
| Day 19 | 3D d 轨道（5 个球谐形状、梯度法线、逐瓣索引区间、体积自检、UI 下拉框） | 完成 |
| Day 20 | 电子云点云（径向函数 R_nl、径向 CDF 反演 + 球面拒绝采样、相位两色、`GL_POINTS` 点云阶段、`--dump-cloud`） | 完成 |
| Day 21 | 架构拆分（`app/` `render/` `ui/` 三层新目录，`main.cpp` 2200→368 行，`inline` 全局状态，行为不变） | 完成，已发 `v0.3.0`（`3e652e4`） |
| Day 22 | 元素数据层对齐与补全（`neutronCount` / `block` / 离子半径 + 中文名，11→14 字段，43 条离子记录，5 条新校验） | 完成，已发 `v0.3.1` |
| Day 23 | `AtomState` 收拢（z / charge / view 唯一来源）+ 2D 玻尔视图 + `electronsByShell()` 统一聚合 + `V` / `+` / `-` + `--dump-shells` | 完成，已发 `v0.3.1`；2D 画面已真机截图验证 |
| Day 24 | 3D 原子核 + 电子壳层（`data/nucleus_layout`、`scene/atom_scene`、实例化球着色器、壳层两趟透明排序、`A` / `N` / `E`、键位表、`--dump-atom3d`） | 完成，已发 `v0.3.1`（D22–D24 合成一次 Release）；真机截图验证 |
| Day 25 | 离子晶体（`data/crystal` + `crystal_loader`、`scene/ionic_scene`、`crystals/nacl.json`、`I` 键与原子模型互斥、`--dump-crystal`） | 完成，随 `v0.3.2` 发布（D27 收口）；真机截图 + 负向验证 |
| Day 26 | 电子跃迁示意（`orbital/element` Rydberg/查表 + 色带 + `excitationTargets`、`app/excitation` 三相位状态机、`transitions.json`、能级图可点击虚拟目标 + 吸收/发射箭头、2D 跳层、3D 壳层闪光、`--dump-transition`、全部控制台输出改英文 ASCII） | 完成，随 `v0.3.2` 发布（D27 收口）；数据层/编译已验，按用户要求未截屏，GUI 预期结果见当日原理文档 |
| Day 27 | 阶段 A 收口：`app/window.*` + `render::drawScene/printContextInfo` + `scene::printMoleculeSummary`、`main.cpp` 412→244 行、`tests/`（CTest 2 组 915 断言）、`CMakeLists` 版本 `0.3.2`、D25/D26 回填 `0.3.2`、阶段总览在 devlog 分支 `principles/day22-27-阶段A总览.md` | 完成，**`v0.3.2`**（待用户打 tag）；全新目录 0 warning、ctest 2/2、25 条命令逐字回归（除版本号 2 处） |
| D27 补记 | WebAssembly 构建打通：`emcmake` 真编过（Emscripten 3.1.69，0 告警）、`web/shell.html`、`.github/workflows/web.yml`、无头 Chromium 实测可运行与交互；**并入 `v0.3.2`**（未另起版本，`build.yml` 未改） | 完成，说明见 devlog 分支 `principles/day27-wasm编译实现原理.md` |
| Day 28 | 化学规则引擎第 1 天：新模块 `src/chemistry/`（`orbital_state.h`、`element_database.{h,cpp}`）、schema v2 数据 `elements.v2.json`（10 条代表元素）、`--dump-element`（过渡）、第 3 组 CTest `chemistry_data` | 完成，随 `v0.4.0`（已打 tag `9e6a25f`） |
| Day 29 | 化学规则引擎第 2 天：`aufbau_order.{h,cpp}`（19 亚层按 `(n+l,n,l)` 规则生成、`capacityOfL`、`shellCapacity`）、`--dump-aufbau`（过渡） | 完成，随 `v0.4.0` |
| Day 30 | 化学规则引擎第 3 天：`electron_config.{h,cpp}` 填充 + 例外补丁 + 壳层汇总 + `valid/error`、`--dump-config`（过渡）；`charge != 0` 显式 invalid（scheduled D36） | 完成，随 `v0.4.0` |
| Day 31 | 化学规则引擎第 4 天：轨道展开（泡利 + 洪特 `OrbitalState`）与 ASCII 排布式 `configText/configAscii` | 完成，随 `v0.4.0` |
| Day 32 | 化学规则引擎第 5 天：`.dev/build_elements.py` 生成完整 118 元素 + 20 条例外补丁、`docs/data-sources.md`、`--validate-elements`（过渡） | 完成，随 `v0.4.0` |
| Day 33 | 阶段 B 收口：全调用点切到 `chemistry::`（app / scene / ui / renderer / main / cli），新建 `chemistry/transition.*` 迁入 D26 跃迁，D33 过渡适配 `applyIonCharge`/`computeIonConfig`/`ionLabel`/`highestShell`/`formatShells`/`formatFillOrder`，`elements.json` 转正为 v2（118 元素）、删除 `orbital/element.*` 与 4 个过渡命令，`--dump` 改统一报告，`CMakeLists` 版本 `0.4.0`，`test_element` 重写（6427 checks），devlog 分支阶段总览 `principles/day28-33-化学引擎.md` | 完成，已打 tag **`v0.4.0`**（`9e6a25f`）；构建 0 warning、ctest 3/3、30 条命令回归（非预期差异 0） |
| Day 34 | 118 格周期表布局：`ui/periodic_table_layout.h` 纯布局（主表 18×7 + 镧系/锕系两行、占位格、自适应宽度）、分类着色、`--dump-table` 新布局 | 完成；构建 0 warning、ctest 3/3（28066 checks）、30 条回归仅 `--dump-table` 预期变化 |
| Day 35 | 元素详情面板：静态属性（英文名 / 电负性 / 共价半径 / 范德华半径 / 氧化态，空值 `-`）、排布式与壳层沿用引擎结果、`Common oxidation states (ionic schematic)` 按钮由 `common_oxidation_states` 生成（选中态由 `atom.charge` 反查）、登记半径才显示 `ionic radius`、invalid 红字提示 | 完成；构建 0 warning、ctest 3/3（28066 checks）、30 条回归逐字一致（UI 属 GUI 项，预期结果见 devlog 原理文档） |
| Day 36 | 离子排布并入引擎：`ElectronConfigEngine::compute / computeByZ` 支持 `charge`（阳离子先失最外层、外层空后动内层；阴离子 Aufbau 续填；电荷绝对值 > 8 或超总电子数 invalid，`kMaxAbsCharge = 8`）；删除 D33 适配 `applyIonCharge` / `computeIon` / `computeIonByZ` / `computeIonConfig`，全部调用点改 `compute(..., charge)`；CLI 对 invalid 电荷报错退出，周期表详情红字提示、能级图对 invalid 清空；`AtomState::addCharge` 仍夹紧 `[-4, Z]` | 完成；构建 0 warning、ctest 3/3（`element_data` 6457 + `crystal_data` 48 + `chemistry_data` 28131）、30 条回归逐字一致；新增 D36 单测 65 + 元素单测 30 条 |
| Day 37 | 配置缓存与性能：`ElectronConfigEngine` 内部 119 格固定 `std::array<std::optional<ElectronConfigResult>, 119>` 只缓存中性 `charge = 0`（首遍 118 次 miss、之后命中），新增 `getCachedByZ(z)`（指针稳定、越界/未知返回 nullptr 不计数）、`cacheStats()` / `ElectronConfigCacheStats`；`compute` / `computeByZ` 中性走缓存拷贝、离子仍现算；`app_state.h` 新增共享 `g_configEngine`，周期表详情 / 能级图 / 2D 视图 / 控制面板中性路径只取指针；`--dump-cache-stats` 实测 100 遍 × 118 元素 hits 11682 / misses 118 / pointers stable / all valid（约 0.2 ms 总计） | 完成；构建 0 warning、ctest 3/3（`element_data` 6457 + `crystal_data` 48 + `chemistry_data` 28170）、30 条回归逐字一致（UI 属 GUI 项，预期结果见 devlog 原理文档）；新增 D37 单测 39 条 |
| Day 38 | 阶段 C 收口（`0.5.0`）：`CMakeLists` 版本升 `0.5.0`；`docs/data-sources.md` 新增第 7 节（布局/分类、详情空值与按钮、离子排布规则、缓存说明与不确定性）；四面板回归预期写入 devlog；all `--dump*` 30 条逐字节回归 + `--dump-cache-stats` exit 0；devlog 新增阶段总览 `principles/day34-38-周期表补全.md`、D38 原理与发布说明，D34–D38 五篇 `releasenotes` 同填 `0.5.0`；wasm 临时套用冻结 preload/minify 修正 0 warning 编过并还原（未提交） | 完成，收口 `0.5.0`（用户已打 tag `v0.5.0`）；clean rebuild 0 warning、ctest 3/3（6457 + 48 + 28170）、`main.cpp` 246 行 |
| Day 39 | 能级图读取 `OrbitalState`：删除 `splitElectrons()` 与 `LevelRow::paired / single`，`LevelRow` 改持 `chemistry::SubshellResult`（`key` / `electrons` / `orbitals`），方框数 = `orbitals.size()`、箭头逐轨道读 `OrbitalState.spinUp / spinDown`（占位 / 虚拟目标行填 0 电子空轨道）；吸收阶段只改显示拷贝的自旋标记（不重算排布）；`--dump-levels` 改读引擎（行序 / 电子数 / 箭头不变） | 完成；构建 0 warning、ctest 3/3（6457 + 48 + 28170）、30 条回归逐字一致（含 `--dump-levels H/Na/Fe/Fe3`）、`--dump-levels Cr` 3d 五个 `[^ ]` / 4s 一个 `[^ ]`、`U` 含 7 格 f 行；`splitElectrons` / `paired` / `single` 仅剩注释与图例文本（无标识符实现），UI 属 GUI 项预期结果见 devlog 原理文档；无新增数据层单测 |
| Day 40 | 能级图支持全部元素与能级交错：`refresh` 末尾按 `key.rank` 稳定排序（占位 / 目标行可落在已有亚层之间，如 Pd 的 5s 占位在 4d 之前）；`kWidestL = 3`（f 区 7 框）；画布放进 `BeginChild` 滚动子窗口（`viewH = min(rows*kRowH, clamp(屏高*45%,160,420))`，`SetNextWindowSize` 自动高度），`scrollToHomoFrames = 2` 把 HOMO 居中；ASCII 补齐宽度按本图最宽亚层（s/p/d 仍 20 字符，f 28 字符） | 完成；构建 0 warning、ctest 3/3（6457 + 48 + 28170）、30 条回归逐字一致；`--dump-levels U` 19 行对齐且 5f 在 6d 下方、Pd 5s 占位排在 4d 之前；遍历 118 元素验证每段 `--dump-levels` 行序 rank 单调（0 违例）；无新增数据层单测，GUI 预期见 devlog 原理文档 |
| Day 41 | 轨道选择列表由引擎生成：`ui::OrbitalState` 增 `selectedN / selectedL / allSubshells` 与 `shapeSupported()`（不再往 `AtomState` 塞 `(n,l)`，D11）；`drawOrbitalControls(state, engine, z, charge)` 展开后才向 `g_configEngine` 取结果（中性缓存指针、离子现算局部变量）；亚层下拉只列 `electrons > 0` 的 `subshells`，默认价层（最大占据 n 壳层；该层有 d/f 占据只列 d/f，另加部分填充与邻外层 d/f）+ `All subshells`；标签 `3d (6 e-)`；元素 / 电荷切换或收起 All 后选中项不在列表则回退价层第一个（优先 l <= 2）；形状下拉按 l 过滤（s/p/d 共 9 种），选到 f 提示 `f shape not implemented yet` 且 `scene` / `renderer` 不画 | 完成；构建 0 warning、ctest 3/3（6457 + 48 + 28170）、30 条回归与 D40 基线逐字一致（含 `--dump-orbital p_z`）、`--dump-orbital` 九种形状 exit 0；价层列表核对 Fe 3d/4s、Cr 3d/4s、U 5f/6d/7s、Fe2+ 3d6、Pd 4d10；无新增数据层单测，GUI 预期见 devlog 原理文档 |
| Day 42 | 阶段 D 收口（`0.6.0`）：`CMakeLists` 版本升 `0.6.0`（`--version` → `Molecule Viewer v0.6.0`）；`docs/data-sources.md` 新增第 8 节（阶段 D 展示层约定：能级图数据来源 / rank / 滚动 / ASCII 宽度，轨道面板价层判据与 f 提示，数据与 `--dump*` 不变）；清理清单 grep（旧模块 / JSON 访问 / UI 解析 / 第二份洪特 / 字符串拼接 / 旧字段 / ASCII / 分层 / 测试 / 临时文件）全部通过；118 元素遍历 `--dump` 与 `--dump-levels` exit 0 且字段完整（0 失败）；30 条回归 + `--dump-cache-stats` 全过；devlog 新增阶段总览 `principles/day39-42-能级图与轨道接入.md`、D42 原理与发布说明，D39–D42 四篇 `releasenotes` 同填 `0.6.0` | 完成，收口 `0.6.0`，用户已打 tag `v0.6.0`（`d49983b`）；构建 0 warning、ctest 3/3（6457 + 48 + 28170）、`main.cpp` 246 行、glad 3 行、ASCII 0 |
| Day 43 | 阶段 E 第 1 天：主题与 Shell 骨架（`ui/theme.{h,cpp}` 73 / 103 行：色板、方角细边框 `applyTheme`、`drawModeBlock`；`ui/shell.{h,cpp}` 22 / 208 行：唯一全屏 `NoInputs` 壳窗口 + `ImDrawList` 自绘 32 px 状态栏（模式块 / 文件·原子·键 / 右侧 `3D/2D 缩放% 1,1`）与 30 px 命令行（`W<700` 短提示）；`ShellState g_shell` 固定 Normal；默认 `bgColor` 改 `#0D1118`；`main.cpp` 246→230 行只调 `ui::drawShell()`，旧面板窗口 D47 接回；`CMakeLists` 加 `theme.cpp` / `shell.cpp`；随后按用户预览发版决定升 `project VERSION 0.7.0` + `MV_VERSION_SUFFIX "-alpha1"`（`--version` → `v0.7.0-alpha1`，预览 tag `v0.7.0-alpha1` 已由用户打 `f5851d8`）） | 完成；构建 0 warning、ctest 3/3（6457 + 48 + 28170）、30 条 `--dump*` 逐字回归一致、`--dump-cache-stats` exit 0、glad 3 行、ASCII 0、`main.cpp` 230 行；GUI 预期结果见 devlog `principles/day43-主题与Shell骨架.md` §7 |
| Day 44 | 阶段 E 第 2 天：启动页与 Startup 模式（`ui/startup.{h,cpp}` 32 / 290 行：`~` 列 + 字距 `ATOMOTHECA` + 副标题 / 版本行 + 5 项菜单 + 键位提示，`j/k`、`Enter`、`1–5`、`;`（`:` 键位）、鼠标悬停（仅移动时改光标）/ 点击，`WantCaptureKeyboard/Mouse` 挡旧输入；`ui/molecules_panel.{h,cpp}` 24 / 131 行：扫 `assets/` 示例（Web 固定 10 项）+ `Open` 对话框 + `New molecule` 占位；`shell.cpp` 319 行改前景 DrawList、`ShellMode` 枚举 / `ShellState{mode=Startup, startupIndex, commandReturn}` / `g_molecules`、最小 Command 态（Normal `;` 进、`Esc` 回）、`applyStartupAction` 接线 Period / Molecules / Ionic crystals / Settings·Help 占位；`theme.h` 加 `kWave #334154`；`periodic_table.h` 默认 `visible=false`；`cli.h/.cpp` 默认路径清空与帮助文案；`main.cpp` 239 行无参数留在 Startup、带文件加载后设 Normal；`CMakeLists` 加 `startup.cpp` / `molecules_panel.cpp`、`MV_VERSION_SUFFIX "-alpha2"`（`--version` → `v0.7.0-alpha2`，预览 tag `v0.7.0-alpha2` 待用户打）） | 完成；构建 0 warning、ctest 3/3（6457 + 48 + 28170）、30 条 `--dump*` 逐字回归一致、`--dump-cache-stats` exit 0、glad 3 行、ASCII 0、`main.cpp` 239 行；GUI 预期结果见 devlog `principles/day44-启动页与Startup模式.md` §10 |
| Day 45 | 阶段 E 第 3 天：模式状态机、命令解析与命令表第一批（`app/mode.{h,cpp}` 60 / 49 行：`Mode` 四态 + `decideEsc` 7 级 Esc 优先级（Normal Esc 不再退出，退出改用 `:q` / `:qa`）；`app/command.{h,cpp}` 122 / 352 行：冒号 / 引号 / `!` / 显式缩写优先 / 唯一前缀 / 歧义与未闭合引号错误、`complete` 命令名补全、`helpText` 自文档；`app/command_table.cpp` 445 行：唯一 27 条 `CommandSpec` 表 + 纯处理器；`ui/command_line.{h,cpp}` 51 / 326 行：自绘 `:` 输入框、`InputQueueCharacters`、Tab 补全循环与候选弹窗、Up/Down 历史（100 条）、Ctrl+U/W、Backspace 连删；`ui/shell_actions.{h,cpp}` 39 / 417 行：动作落地（开 / 重载文件、面板、电荷 / 元素 / 视图 / 模型 / 标签 / 旋转 / 轨道 / 云 / 晶体）与临时 `panelOrder`；`app/app_state.h` 269 行：`using ShellMode = app::Mode`、`ShellState` 加 `commandLine` / `panelOrder`；`shell.h/.cpp` 24 / 508 行：`WantCaptureKeyboard/Mouse` 接管、Normal 复刻旧快捷键、启动页菜单复用命令表、控制面板 / 周期表 / 能级图 / 2D 视图 / Molecules 接回绘制；`main.cpp` 239 行传 `render::cloudStats()`；`CMakeLists` 加 `mode / command / command_table / command_line / shell_actions` 五源、`MV_VERSION_SUFFIX "-alpha3"`（`--version` → `v0.7.0-alpha3`，预览 tag `v0.7.0-alpha3` 待用户打）；`tests/test_mode.cpp` 104 行 18 checks、`tests/test_command.cpp` 451 行 675 checks） | 完成；clean 构建 0 warning、ctest 5/5（6457 + 48 + 28170 + 675 + 18）、30 条 `--dump*` 逐字回归一致、`--dump-cache-stats` exit 0、glad 3 行、ASCII 0；GUI 预期结果见 devlog `principles/day45-模式状态机与命令表.md` §10；行数超预算（shell 508 > 420、command 352 > 300、command_table 445 > 260）记为技术债 |

Day 21 只做重构、不加功能。所有 `--dump*` 输出必须与 v0.2.2 逐字相同 —— 这是重构的验收标准。
Day 22 起 `--dump <符号>` 的输出格式**发生了变化**（多了中子数、区块、离子半径、壳层），
这是功能日，不是重构日，不要拿 v0.3.0 的输出当回归基线。
Day 23 起「现在看哪个原子」只有 `app::AtomState` 一处；新增面板要读它就传引用，
**不要**再往 `PeriodicTableState` 或别的地方加一份 `z` / `charge`。

**D46 起按 [devlog/dailyplan.md](devlog/dailyplan.md) 推进**：D34–D74 共 41 天、七个阶段（阶段 C D34–D38 已完成并收口 `0.5.0`、阶段 D D39–D42 已完成并随 `v0.6.0` 发布、阶段 E D43–D45 已完成）
（C 周期表补全 D34–D38 / D 能级图与轨道接入 D39–D42 / E Vim 式 Shell D43–D49 / **F 原子浏览增强 D50–D56** / P GT 周期表 D57–D61 / G 分子编辑器 D62–D68 / H 晶体创建 D69–D74），
阶段末的收口日才打 tag（`0.5.0` / `0.6.0` / `1.0.0` / **`1.1.0`** / `1.2.0` / `1.3.0` / `1.4.0`，Web 独立线 `web-v1.5.0`，最终 `2.0.0`）；阶段 B（D28–D33）已完成并收口 `0.4.0`。
开工前读 [devlog/milestone.md](devlog/milestone.md)（当前位置、完成定义、收口门槛）、[devlog/generalplan.md](devlog/generalplan.md)（基线、D1–D12、UI 约定 U1–U8、原子浏览约定 F1–F6、模块边界、接口契约、schema v2）
与 [devlog/atomotheca-ui-plans/](devlog/atomotheca-ui-plans/README.md)（Vim 式 Shell 与 GT 周期表计划、视觉稿、数据）。
**D28–D74 不提交工作树里冻结的 Web 改动（`web/`、`web.yml`、`src/app/input.cpp` 的 Web 段落）；Web 到阶段 I（D75+）才解冻。** README.md 自 2026-12-20 起每天随功能同步更新并提交。
Web（阶段 I，D75+）、f 轨道形状与 `2.0.0` 在 [devlog/backlog.md](devlog/backlog.md)。
旧的三份计划 `plan1/2/3.md` 已于 2026-12-19 弃用移除，历史版本看 git 历史。

## 技术债

| 问题 | 现状 | 计划 |
|---|---|---|
| `renderer.cpp` 1207 行 | 三个 pass 共用一个 `Resources`，拆开需要先把资源变成显式依赖 | 下一步可按 `molecule_pass` / `orbital_pass` / `cloud_pass` 拆，但属于独立重构 |
| `AppState` 与 `UiState` 边界模糊 | `renderMode` 在 `UiState`、`molR` 在 `AppState`，目前按历史习惯分 | 判据应为「是不是用户直接拖出来的」；真要整理得一次性对齐所有字段 |
| `ui::draw*` 全部读全局状态 | ImGui 立即模式天然适合「状态在外面」，所以不打算改成参数化 | 已写进文档，避免后来者误以为是遗漏 |
| `picking.h` / `molecule.h` / `sphere.h` 仍在 `src/` 根 | 被所有层共用 | 真要整理建议建 `src/core/`，不急 |
| D45 命令 / Shell 行数超预算 | `ui/shell.cpp` 508（预算 ≤ 420）、`app/command.cpp` 352（≤ 300）、`app/command_table.cpp` 445（≤ 260）；第一批 27 条命令 + 输入 / 历史 / 补全一次落地，注释占比较高 | 功能无碍；D46 接参数补全 / Output 时按分类拆 handler，D47 面板注册表上线后把 Shell 旧面板接线与 `panelOrder` 外移 |
| 透明渲染只做了瓣级排序 | Day 18 已实现：先不透明、再按瓣心距离从远到近、关深度写入、每瓣分背面/正面两次画 | 轨道与原子相交时的排序仍是近似；要精确需要逐三角形排序或 OIT，超出本项目范围 |
| 轨道固定在分子中心 | `drawOrbitals` 用单位网格 × `molR × 1.3` 缩放，不支持跟随某个原子 | 跟随原子需要「选原子 → 选轨道」的交互设计 |
| 轨道形状只有一种颜色 | 相邻瓣的波函数符号相反（+ / −），Day 18–19 都没表达；Day 20 的点云已经按相位染色 | 形状要表达相位，得按「瓣」给两套配色，和 `lobeCenters` 天然对得上，可以低成本补 |
| 点云不做排序 | 几十万个点排不动，只做「深度测试开 + 深度写入关」；沿轴观察时前后两瓣投在同一片像素上会混成紫色 | 体积渲染的固有现象；要精确需要 OIT，超出本项目范围 |
| 点云只有氢样径向函数 | `radialR()` 用 Z = 1、a₀ = 1，没有屏蔽效应、没有相对论修正 | 若要做「真元素」得引入 Slater 规则的有效核电荷，属于化学模块的下一步 |
| 没有 f 轨道（l = 3） | `ShapeKind` 只到 d；实球谐要补 7 个式子，f 区数据已由引擎支持（`group=3` 占位）；D41 亚层列表已能选到 f 亚层并提示 `f shape not implemented yet`（不绘制） | f 轨道形状与周期表 f 区两行布局分开排期：布局 D34，形状见 backlog |
| d 轨道网格固定 96×48 | 没有 LOD，也不按形状自适应（四瓣比 `d_z2` 更吃分辨率） | 目前 9216 三角形/形状完全够用，等 f 轨道或点云时再统一考虑 |
| 2D 视图在小窗口下会压住周期表 | 800×600 时屏幕已被控制面板(340) + 周期表(652) 占满，周期表自己就压着控制面板 | 属既有布局限制；2D 窗口可拖动。真要解决得做停靠布局（ImGui docking 分支），不急 |
| 轨道形状 / 电子云的「看哪个轨道」不在 `AtomState` 里 | 它们是形状选择器（带 alpha / 点数 / 种子），不是「看哪个原子」；D41 的亚层选择 `selectedN / selectedL` 也在 `ui::OrbitalState` | 若将来要「点云跟随原子」，再考虑单独的设计（不要把 `(n,l)` 塞进 `AtomState`） |
| 周期表详情氧化态与登记离子不完全重合 | 按钮由 `common_oxidation_states` 生成，半径来自 `common_ions`；如 Cr6+ 有按钮但未登记半径，不显示 `ionic radius` | 有意为之：按钮只切换电荷，半径「有才显示」 |
| Web / WASM 交互层 | 2026-12-19 已实测内置示例与 `L`/`P`/`A` 等按键；本地文件对话框/拖拽、触控、小屏布局仍缺；改动在工作树冻结未提交 | **后移到阶段 I（D75+，`web-v1.5.0`）**（见 [devlog/backlog.md](devlog/backlog.md)）：按 Vim Shell 重写 `<input type=file>` + MEMFS、触控 / 软键盘、响应式、部署 |
| 异常捕获 | Emscripten 默认 `DISABLE_EXCEPTION_CATCHING=1`，当前内置数据合法所以无影响 | 阶段 I 接入任意用户文件时评估 `-fexceptions`，避免坏文件中止页面 |
| 体积未知/无预算 | 2026-12-19 Release 实测 1.01 MB（gzip ≈ 399 KB） | 阶段 I 定预算（wasm ≤ 4 MB、data ≤ 2 MB、gzip ≤ 3 MB）并写进 CI；GT 数据与字体一并计 |
| Windows MSVC 产物未实机验证 | CI 编过，未双击运行 | 需要一台 Windows |
| 中文 UI 缺字形 | ImGui 默认字体不含中文 | 阶段 E / F / P 已定英文 ASCII（U6，不打包中文字体，`name_cn` 不进 UI）；需要中文另排 |
| 每次查询重算电子排布 | **已解决（D37）**：`ElectronConfigEngine` 119 格中性缓存 + `getCachedByZ` 指针稳定；离子仍现算不缓存 | 完成 |
| 跃迁参考波长是示意值 | `transitions.json` 只有 7 条，非精确光谱；类氢走 13.6 eV Rydberg 近似（Hα 算 656.4 而非 656.28） | 只用于教学演示；要精确需接光谱数据库，不在计划内 |
| 界面只能从 HOMO 激发 | 点击规则固定为「HOMO → 上方空亚层」，不支持从已激发亚层再跳 | 按计划「只允许单电子跃迁」；Hα 2p→3s 用 `--dump-transition H 0 2p 3s` 查或用 Li 2s→2p 看红色 |
| 跃迁状态机没有直接单测 | D27 的 CTest 覆盖数据层（元素/跃迁计算/晶体）；`app/excitation.cpp` 的时间相位依赖 `glfwGetTime()`，未纳入测试 | 若要测，可把 `updateExcitation(now)` 改成纯函数传时间；当前 GUI 视觉项由用户自查 |

## 已知问题与排错

| 现象 | 根因 | 处理 |
|---|---|---|
| `[错误] GLFW 初始化失败！` 但显卡正常 | CMake 曾无条件 `GLFW_BUILD_X11=OFF` / `WAYLAND=OFF`，编出 null 后端：能编译能链接，`glfwInit()` 必失败 | 原生构建走 `find_package(glfw3)`；源码分支按 `CMAKE_SYSTEM_NAME` 判断，并用 `unset(... CACHE)` 清缓存。排查看 `ldd` 有无 X11 与 `x11_init.c.o` |
| 球体和圆柱渲染出内壁，原子穿透到前面 | 三角形绕序反了（CW 当 CCW） | 索引顺序统一为从外看逆时针；开背面剔除后画错会直接消失，是最快的发现方式 |
| Fe²⁺ 算成 `3d4 4s2` | 按 Aufbau 逆序删电子 | 阳离子按「先失最外层」：n 大的先失，n 相同 l 大的先失 |
| MSVC 报 C2666 重载不明确 | `MultiByteToWideChar` 参数个数与缓冲区长度算错 | 参数 6 个；按 `need` 分配后 `pop_back()` |
| MSVC 报 `min`/`max` 语法错误 | `<windows.h>` 的宏污染 | 编译选项加 `NOMINMAX` |
| MSVC 中文乱码 | 源码是 UTF-8 | 编译选项加 `/utf-8` |
| MinGW CI 报 `git: command not found`，退出码 127（历史：CI 的 MinGW job 已于 2026-12-19 移除；本地 MSYS2 构建仍可能遇到） | MSYS2 环境隔离，没装 git | 在 `install:` / `pacman` 列表补 `git` |
| 拷贝 exe 到别的机器缺 DLL | MinGW 默认动态链接 GCC 运行时 | 加 `-static -static-libgcc -static-libstdc++`，分发前 `objdump -p` 查依赖 |
| 着色器读取失败 | 文件名写错（`rect.flag`） | 逐字核对报错里的文件名 |
| `glad/glad.h` 找不到 | 文件被平铺到 `external/` 根 | 必须是 `external/glad/include/glad/glad.h` |
| 能级图把 4s 画在 3d 上面 | 用了书写顺序 `sortByShell` | 图里只能按能量顺序：`sortByEnergy` 或 `energySequence()` |
| 能级图给 Fe 标了空的 4p「待填」 | 占位条件写成「第一个数据里没有的层」，但 3d 只填了 6/10 | 必须「所有已占据亚层都满」才补下一层；`--dump-levels Fe` 能看到这个错 |
| 能级图箭头显示成方块 | 用了 `"↑"` 字符 | ImGui 默认字体只有 ASCII，箭头要用 `DrawList` 画 |
| 半透明轨道像一块扁平色块 | 只画了朝着相机的正面 | 每瓣分两次画：`glCullFace(GL_FRONT)` 画背面，再 `GL_BACK` 画正面 |
| 转视角时 p 的两瓣前后乱穿 | 排序用了整个形状的中心（两瓣距离永远相同） | 排序单位必须是瓣心：`ShapeMesh::lobeCenters` → 世界坐标 → 按距离降序 |
| 轨道盖在原子上面 | 透明阶段画在了不透明阶段之前 | 先 `drawMoleculeOpaque`，再 `drawOrbitals`，顺序不能反 |
| 下一帧原子互相穿透、时好时坏 | 透明阶段结束时没还原 `glDepthMask(GL_TRUE)` | 结尾三条必须还原：`glDepthMask`、`glDisable(GL_BLEND)`、`glCullFace(GL_BACK)` |
| `--dump-orbital` 报 96 / 192 个三角形绕序反了 | UV 球极点整圈顶点重合，叉积为 0，不是绕序问题 | 检查器要先判退化（`glen <= 1e-6 * |e1| * |e2|`）再判 `dot <= 0` |
| `--dump-orbital` 报 `volume` 偏差 200% 这种整齐倍数 | 解析体积公式写错（`p` 是两个 R/2 的球，应是 `πR³/3`，不是 `/6`） | 先手算一遍再怀疑网格；内接多面体只会让体积偏小 1–2% |
| d 的某几瓣位置错乱 / 叠在一起 | 还在用「总长 ÷ 瓣数」算索引偏移，但 `d_z2` 的腰环 5184 个三角形、两极各 2016 | 必须用逐瓣的 `lobeFirst / lobeSize` |
| d 的法线是 0 或乱指 | 节面附近半径趋近 0，差分梯度退化 | `gradientNormal` 失败时退回径向法线；退化三角形本身不算错 |
| 链接报 `multiple definition of g_app` | 头文件里写了 `AppState g_app;` 而不是 `inline AppState g_app;` | 全局变量放头文件必须带 `inline`（C++17） |
| 编译报 `GLFWwindow does not name a type` | `app_state.h` 只有前向声明，某个 .cpp 直接用了它的成员 | 用到的 .cpp 自己 `#include <GLFW/glfw3.h>`，并加 `#define GLFW_INCLUDE_NONE` |
| 编译报 `GL_*` 未定义 | 在 `render/renderer.cpp` 之外调了 GL | GL 调用只能写在 renderer.cpp；其余层通过 `render::` 接口 |
| 面板里 mean r 永远显示 `--` | `main` 忘了给 `ui::drawControlPanel()` 传 `render::cloudStats()` | UI 不再读 `AppState`，参数必须显式传 |
| 拖动视角后点选总是偏一个原子 | 拾取用了上一帧的 `g_cameraPos` | 拾取必须 `camera::viewAt(camera::position())` |
| 换分子后相机距离不对 | 忘了调 `camera::fitToRadius()` | 它取代了原本写在 `loadMoleculeFile` 里的三行 |
| `--dump` 少了「元素数据库: 36 个元素」这行 | `cli::parse` 里数据库加载被跳过 | `--dump*` 依赖数据库，加载必须在所有分支之前 |
| Web 白屏但桌面正常 | 某状态被写成 `main` 的局部变量 | 跨帧状态一律进 `app_state.h` |
| ASCII 剖面里 d 只剩几个点 | 剖面选错平面（`d_xz` 要用 x-z，`d_yz`/`d_z2` 用 y-z） | 平面由形状决定，见 `describeShape` 末尾的 switch |
| 点云全是 1 像素，像一层噪点 | Core Profile 里没开 `GL_PROGRAM_POINT_SIZE`，`gl_PointSize` 不生效 | 启动时 `glEnable`，一次就够 |
| HiDPI 屏上点小一半 | `sizeScale` 用了 `glfwGetWindowSize` 的高度 | 必须用 `glfwGetFramebufferSize` |
| 点云中心糊成死白、看不见壳层 | 单点 alpha 乘了密度，等于把 ρ 平方一次 | 单点 alpha 恒定；层次靠点的重叠数自然堆出来 |
| 1s / 2s / 3s 长得一模一样 | 只画了 `\|Y\|`，没乘 `R_nl`（Day 19 就是这样） | 今天的判据：`r nodes` 应等于 `n−l−1` |
| 角向拒绝效率掉到 1/13 | `AngularProbe::maxSquared` 初值写成 1.0，而 `\|Y\|²` 峰值只有 0.08–0.40 | 初值必须 0.0；上界偏大只是多试，偏小会悄悄截断分布 |
| 换了 n / 轨道但 3D 里没变 | 只改了 `CloudState`，没触发重采样 | 比对 `cloudBuiltN/Kind/PointCount/Seed` 后调 `setupCloudPoints()` |
| `缺少整数字段 neutronCount` | JSON 里写了 `30.0` | `30.0` 是浮点，`is_number_integer()` 为假。改成整数 `30` |
| `radiusPm 应为 0 或 ≥ 1` | 填了 Å（0.53）而不是 pm（53） | 乘 100；或该价态确实无可靠值 → 填 `0`（不是留空） |
| 改了 JSON 但界面/`--dump` 没变 | 数据是配置时拷进 `build/assets/` 的 | 必须重新 `cmake --build build`，改源文件不会自动同步 |
| 铁的画面上一个中子都没有 | 用了 `node.value("neutronCount", 0)`，漏字段静默取 0 | 0 是氢的合法值，必须 `contains()` + 类型检查，缺了直接拒载 |
| 2D 里 Fe 第三层显示 8 个电子 | 用了 `2n²` 容量，或按「填充次序」数壳层 | 只能按 `Subshell::n` 求和，走 `orbital::electronsByShell()`；`--dump-shells Fe` 期望 `[2 8 14 2]` |
| 按 `+` 后周期表一个离子按钮都不亮 | 电荷不是登记过的价态（如 Fe⁺） | 设计行为：按钮由 `charge` 反查，查不到就都不亮；再按到 Fe²⁺ 就亮 |
| 按 `+` / `-` / `V` 没反应 | ImGui 握着键盘焦点（刚点过面板） | 先点一下 3D 视口空白处，或 `Tab` 关掉控制面板 |
| 按 `V` 之后 2D 窗口没出现 | `g_atom.view` 改了但 `main` 里没画 | 调用点在 `renderFrame` 的周期表之后，`if (g_atom.view == app::ViewMode::Atom2D)`；窗口首次定位靠 `ImGuiCond_FirstUseEver`（`io.IniFilename = nullptr`，所以每次启动都回到右下角） |
| 面板上出现 `??? methane.mol?5 ????` | UI 里有中文字面量，ImGui 默认字体只有 ASCII | 用户可见的字符串一律英文；中文只进注释、`std::cout`、`std::cerr` |
| 2D 视图第一层贴在核上、圆看不见 | `shellRadius(1)` 取了 `rNuc` | 内层起点应为 `rNuc × 1.7`（第 23 天截图发现过一次） |
| 3D 原子模型变成一颗实心金球 | 壳层写了深度（`glDepthMask(GL_TRUE)` 或忘了 `GL_FALSE`） | 透明批次一律 `glDepthMask(GL_FALSE)`，结尾还原 `GL_TRUE`；devlog 分支 `screenshots/day24-负向验证-壳层写深度.png` 是这条的对照图 |
| 壳层层次反转（最外层最不透明） | 每层「背面 + 正面」连着画完 | 两趟：`GL_FRONT` 从外到内画背面，再 `GL_BACK` 从内到外画正面 |
| 原子整颗灰蒙蒙、核看不见 | 壳层 `baseAlpha` 太大：每像素最多叠 8 个面，`1−(1−α)^8` | α = 0.04 + `rimStrength` 0.45；轨道外壳仍 0.55 |
| 核子是「一半红一半灰」或数量差 1 | 质子分配按次序取，或中子数从原子量四舍五入 | 用 `mixBits()` 哈希排序取前 `protons` 个；中子数只读 `neutronCount` |
| 换元素后核形状抖动 | 用了 `rand()` | 固定格点 + 距离排序 + `(z,y,x)` 兜底，禁止随机数 |
| `--dump-crystal` 的配位数打印成 `x1` | `neighborShells()` 把「够数就停」放在循环开头，最后一个壳层只累加了 1 个 | 上限判断只能放在「开新壳层」那一刻；期望 `282.000 x6` |
| 晶体把屏幕撑满、球被裁掉 | 世界比例的分母只算位点中心，球半径是额外叠加的 | 这是有意为之（拖 `Ion radius` 时晶格不该跟着缩放）；`bounding` 会打印在报告最后一行，1×1×1 是 1.371 × target |
| 晶体和原子模型同时出现、互相穿插 | 直接写 `g_ionic.visible` / `g_atom.showAtom3D`，绕过了互斥 | 一律走 `setIonicVisible()` / `setAtomModelVisible()`；勾选框与按键都走它们 |
| 打开晶体后还能选中看不见的原子 | `scene::moleculeHidden()` 少了「晶体开着」这一条 | 隐藏原因现在有 4 条，拾取/标签/渲染共用同一个函数 |
| `frac` 写成 1.2 却没报错 | loader 悄悄夹到 1.0 / 取模 | 只允许 `[0,1]`（1.0 允许，等价于下一个胞的 0），越界报 `sites[k]` 并拒载 |
| `--dump-crystal nacl 0` 静默用了默认值 | 复制次数的哨兵值用了 `0` | 哨兵改为 `-1`（未给）；显式 `0` 报「只能取 1..3」 |
| 切到 3D 只看到分子、看不到核 | `A` 只改了 `showAtom3D`，没切视图；或分子没隐藏 | `A` 打开时同时 `view = Atom3D`；隐藏判断统一在 `scene::moleculeHidden()` |
| 能级图点空框只提示 `no reference wavelength` | 该跃迁不在 `transitions.json`，或元素不是类氢（H/He+/Li2+） | 类氢走 Rydberg 不查表；其他元素补记录到 `assets/data/transitions.json` 后重新编译（拷进 build/assets） |
| 想点 H 的 2p→3s 却找不到该起点 | 界面点击源永远是 HOMO；中性 H 的 HOMO 是 1s | 用 `--dump-transition H 0 2p 3s` 核对 656.4 nm red；界面红色示例用 Li 2s→2p（670.8 nm） |
| `--dump-transition H 2p 3s` 报错 | 第二个词不是整数电荷，被当作第一个亚层名，只给了 1 个 | 电荷省略/整数写清：`--dump-transition H 0 2p 3s`；可选电荷只认整词整数 |
| Na+ 的目标行从 3p 开始、缺 3s | `excitationTargets()` 旧实现按「亚层行是否存在」筛选，把 0 电子的 3s 跳过 | 判据改为「有电子（electrons > 0）才跳过」；`--dump-transition Na 1` 应首行 `2p -> 3s` |
| 吸收阶段目标虚拟行没有电子箭头 | 虚拟目标行走 `dim` 分支被整个跳过 | 当前 `toRow` 在 Absorb 阶段不按 `dim` 画（右侧计数 1/6 才有对应箭头） |
| 控制台/CI 日志里报错变成 `?` 或乱码 | 字符串字面量里写了中文，接收端按非 UTF-8 解码 | 一律改英文 ASCII；`nameZh` 只留数据不打印；扫描源码字符串字面量非 ASCII 应为 0 |
| `ctest` 报 `No tests were found` 或测试没被编译 | 没重新配置 CMake（`include(CTest)` 与 `add_subdirectory(tests)` 是 D27 才加的），或设了 `-DBUILD_TESTING=OFF` | 重新 `cmake -S . -B build`；测试在非 Emscripten 下默认开启；`ctest --test-dir build -N` 应列出 `element_data` / `crystal_data` |
| 测试报 `cannot open .../assets/data/elements.json` | `MV_SOURCE_DIR` 是配置期写进编译器的路径，源码目录移动后旧 build 里的路径失效 | 重新配置 CMake；测试不用工作目录相对路径 |
| 窗口启动时 `[error]` 后只有一行 `GLFW init failed!` 提示丢失 | `app::createMainWindow()` 返回的 `winError` 含换行，main 一次性 `std::cerr << "[error] " << winError << std::endl;` | 这是 D27 搬迁后的格式；若缺行检查 `src/app/window.cpp` 的错误串是否被截断 |
| wasm 链接报 `No such file or directory` 指向第二个 `--preload-file` 路径 | CMake 对 `target_link_options` 里重复的 option token 去重，第二个 `--preload-file` 被吞，路径被 emcc 当输入文件 | 写成 `--preload-file=${src}/assets@assets` 的形式（带 `=` 连成一个 token） |
| wasm 里 ImGui 编译/运行报 GLSL 版本或 ES2 符号问题 | ImGui 在 `__EMSCRIPTEN__` 下默认选 OpenGL ES2（`#version 100`） | 给 imgui 加 `IMGUI_IMPL_OPENGL_ES3`（Web 构造里 `target_compile_definitions(imgui PUBLIC IMGUI_IMPL_OPENGL_ES3)`） |
| wasm 编译报 `glPolygonMode` 未声明 | WebGL2 / GLES3 没有该函数 | 调用处用 `#ifndef __EMSCRIPTEN__` 包起来（`renderer.cpp`） |
| emcc 链接报 `html-minifier-terser was not found!` | Debian 打包的 emscripten 3.1.69 把 HTML 压缩交给外部命令，系统没装 | 链接选项加 `-sMINIFY_HTML=0`（只省几 KB，不是功能问题） |
| `emcmake` 工作但 `emcc --version` 说 `No such file or directory` | Debian 脚本硬编码 `exec /usr/share/emscripten/emcc`，实际解包在 `~/.local/emscripten-root/share/emscripten/` | 用 `with_em.sh` 包装（设 `PATH`/`LD_LIBRARY_PATH`/`EM_CONFIG`），或按官方 emsdk 安装 |
| 浏览器打开本地 `.html` 白屏/报加载 `.wasm`/`.data` 失败 | `file://` 下 fetch/XHR 被拦截 | 必须 `cd build-web && python3 -m http.server 8765` 走 HTTP |
| Web 版拖拽浏览器窗口后整个界面被放大/缩小且发糊 | Emscripten GLFW 不自动响应 window resize：canvas CSS 被 100vw/100vh 拉伸，但 `canvas.width/height` 与 GLFW 窗口尺寸还是加载时的值 | `app/window.cpp` 在 `__EMSCRIPTEN__` 下注册 `emscripten_set_resize_callback`，回调里 `glfwSetWindowSize(window, innerWidth, innerHeight)` |
| Web 版在 HiDPI / 浏览器缩放下发糊 | `GLFW_SCALE_TO_MONITOR` 默认关，canvas 后备缓冲按 CSS 像素而非物理像素 | 创建窗口前（Web 分支）`glfwWindowHint(GLFW_SCALE_TO_MONITOR, GLFW_TRUE)`，ImGui 靠 `DisplayFramebufferScale` 自动适配 |
| 3D 画面缩在左下角 / 被裁，和 UI 对不上 | 初始 `glViewport` 写死 `SCR_WIDTH × SCR_HEIGHT`，不是实际 framebuffer 尺寸（Web 高 DPI 与 HiDPI 桌面都会中招） | `render::init()` 用 `glfwGetFramebufferSize()` 设置视口 |

## 安全与注意事项

- 只读用户数据：不修改 `assets/`、不覆盖用户文件；新增示例分子另存新文件。
- **git 提交/推送**：用户已授权（2026-12-19 晚起，阶段 B 及之后）可代执行 `git add`（只列当天文件，禁止 `-A`）/
  `commit` / `push origin main|devlog`；**不打 tag、不 force push、不改写已推送历史**。未获授权时仍只给命令等用户确认。
- 不修改 `.github/workflows/build.yml`，除非用户明确要求；改了就说明改了哪几行、怎么验证（本地可用 `GITHUB_REF_NAME=vX.Y.Z` 跑那个 shell 片段）。
- 不删构建目录（`rm -rf build` 会被安全策略拦），不碰 `~/`、`/etc`、`~/.config` 等个人目录。
- 不下载或执行二进制文件；不引入需要网络运行时的依赖。
- 不修改用户的 shell 配置、全局 CMake 配置、系统包状态；需要装包时把 `apt` 命令写给用户，由用户执行。
- 数据文件只走本地 `assets/data/`，不请求任何外部 API。

## 提交与 PR 指南

- 提交信息用 Conventional Commits 前缀 + 中文摘要，例如 `feat(orbital): 新增元素周期表数据校验`、`fix(build): GLFW 回退到系统库`。
- 一个逻辑改动一个提交；「改代码」与「补文档」分开提交。
- 提交前必须：`cmake --build build -j$(nproc)` 零告警 + 跑一遍「测试与验证」里的命令。
- 本项目没有 PR 流程，改动直接进 `main`；但提交前要告诉用户改了哪些文件、验证到什么程度。
- 发版靠 tag：push `v*` tag 会自动两平台（Linux + Windows MSVC）编译并创建 Release。tag 仍由用户打（我不自行 `git tag`）；`git push` 按上方 2026-12-19 晚授权执行（阶段 B 起可代推 main 与 devlog）。
- tag 只在「当天文档写完 + 编译零告警 + 用户确认功能」之后打；版本号唯一来源是 `CMakeLists.txt` 的 `project(VERSION x.y.z)` + 可选 `MV_VERSION_SUFFIX`（预发布后缀，正常发布留空，一起拼成 `APP_VERSION` 打印），tag 名必须与它们一致，别用天数当版本号（`0.14.0` + `v0.2.0` 这种自相矛盾的事不要再出现）。
- **发版五步（收口日与提前发版都照走）**：① `git tag --sort=-v:refname | head -5` 取「下一个未用号」；② 改 `CMakeLists.txt` 的 `VERSION`；③ 在 `devlog` 分支 worktree（`../molecule-viewer-devlog`）里把这次 Release 覆盖的**所有天**的 `releasenotes/dayNN-主题.md` 的 `version` 从 `pending` 回填成该号，commit 并 `git push origin devlog`；④ 重建零告警 + 跑回归（授权期内自行 `git add`/`commit`/`push origin main`）；⑤ 确认 `origin/devlog` 与 `origin/main` 已推送后提醒用户打 tag（tag 仍由用户打）。
- **Release 正文来自 `devlog` 分支的 `releasenotes/dayNN-主题.md`**：CI 在 tag 时额外把 `devlog` 分支检出到 `devlog-src`，取 tag 名去掉 `v` 的版本号，把所有 `version:` 相同的文件按 `dayNN` 文件名顺序拼成一篇；一篇都没匹配到才退回 `generate_release_notes`。所以发布说明必须在打 tag **之前**提交并 push 到 `origin/devlog`，且 `version` 不能写错。`build.yml` 的 release job 里已增加 `检出 devlog 分支（发布说明）` 步骤，`find` 路径为 `devlog-src/releasenotes`。
- `.github/workflows/build.yml` 归用户维护：只有用户明确要求时才改，改完要把「为什么这样改、怎么本地验证」写进当天文档；CI 挂了先报告根因，不要顺手重写整个 workflow。

## 与用户协作

- 直接说结论，不要开场客套，不奉承；用户写错了就直说。
- 有不同意见就说，指出问题并给替代方案。
- 说「已验证」之前必须真的跑过；没跑过就说「静态分析，未实机验证」。
- 不确定就说不确定，不要编造 API 或命令。
- 中文为主，技术术语保留英文原文（framebuffer、winding order、half-vector）。
- 用户是从零学图形学，解释概念要打比方，但不要用错误类比。

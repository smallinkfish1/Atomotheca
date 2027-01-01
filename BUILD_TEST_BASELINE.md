---
doc: build-test-baseline
last_updated: 2027-01-01
baseline_commit: f7e3e70
version: 0.6.0
---

# BUILD_TEST_BASELINE — 构建、测试与回归基线

> 本文件是「怎么编、怎么测、什么算没坏、什么还没验」的唯一来源。环境与依赖的锁定选择见 [AGENTS.md](AGENTS.md)。
> 记录截至 2027-01-01 回退后（`main` `f7e3e70`，版本 `0.6.0`）的实测结果；代码改动后按 §9 更新。

## §1 环境与依赖

| 项 | 值 / 要求 |
|---|---|
| 本机 | Debian 13，NVIDIA GTX 1650，OpenGL 3.3.0；**无显示服务器**（AI 沙箱不能看 GUI） |
| 编译器基线 | GNU 14.2.0；要求 **0 warning**（`-Wall -Wextra`；Windows MSVC `/W4`） |
| 语言 / 构建 | C++17；CMake ≥ 3.16 |
| 图形 / 窗口 | OpenGL 3.3 Core；GLFW 3.4（原生优先系统 `libglfw3-dev`；`external/glfw/` 仅交叉编译时 clone） |
| UI | Dear ImGui **v1.90.9（非 docking）**，`external/imgui/` **需自行 clone 且被 gitignore**：`git clone --depth 1 --branch v1.90.9 https://github.com/ocornut/imgui.git external/imgui` |
| 随仓库提供 | `external/glad/`（GLAD）、`external/json/nlohmann/json.hpp`（3.11.3 单头）、`external/glm/`（Web 兜底也用） |
| 系统包（一次性） | `sudo apt install build-essential cmake git libglfw3-dev libgl1-mesa-dev libglm-dev` |
| 数据/测试脚本 | Python 3，只用于 `tests/` 资源生成与 `.dev/*.py`（不参与运行时） |
| Web 工具链（冻结） | Emscripten 3.1.69；本沙箱在 `~/.local/emscripten-root`，包装脚本 `~/.cache/mv-scripts/with_em.sh`（普通 `which emcc` 找不到是正常的） |

## §2 构建

```bash
# Linux 原生 Release（日常）
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)              # 必须 0 warning

# 全新构建：用独立目录，禁止 rm -rf build/
cmake -S . -B cmake-build-fresh -DCMAKE_BUILD_TYPE=Release
cmake --build cmake-build-fresh -j$(nproc)   # .gitignore 已覆盖 cmake-build-*/

# Windows 本地交叉编译（可选）
git clone --depth 1 --branch 3.4 https://github.com/glfw/glfw.git external/glfw
cmake -S . -B build-win -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain-mingw64.cmake
cmake --build build-win -j$(nproc)

# Web / WASM（FROZEN：web/、web.yml、input.cpp 改动不提交；仅阶段 I 解冻后使用）
emcmake cmake -S . -B build-web -DCMAKE_BUILD_TYPE=Release -DMV_BUILD_WEB=ON
cmake --build build-web -j$(nproc)
cd build-web && python3 -m http.server 8765   # 必须 HTTP；打开 http://localhost:8765/molecule_viewer.html
```

- 版本号：`CMakeLists.txt` `project(MoleculeViewer VERSION 0.6.0)`（无预发布后缀）→
  `--version` 打印 `Molecule Viewer v0.6.0`；预发布时再加 `MV_VERSION_SUFFIX`（如 `"-alpha1"`）拼 `MV_VERSION_STRING`。
- `assets/` 在配置/构建时拷到 `build/assets/`；**改源 JSON 必须重新 `cmake --build build`**，否则运行/测试读旧拷贝。
- CMake 缓存坑：若 `CMakeCache.txt` 里留下 `GLFW_BUILD_X11=OFF` 之类旧值，会编出 null 后端（能链接但 `glfwInit()` 必败）；
  原生构建应走 `find_package(glfw3)`，必要时用全新构建目录。
- 资源查找三级回退：cwd → exe 目录 → exe 上级；在仓库根或 `build/` 里都能找到 `assets/` 与 `src/shaders/`。

## §3 CTest 基线（5 组）

```bash
ctest --test-dir build --output-on-failure   # 期望 5/5 passed；当前实测 0.26 s
```

| 测试名 | 可执行文件 | 源文件 | 链接内容 | checks | 覆盖 |
|---|---|---|---|---|---|
| `element_data` | `build/tests/test_element` | `tests/test_element.cpp` | `mv_data`（化学 + 晶体 + json） | 6457 | 118 元素 schema/字段/分类/离子/例外 |
| `crystal_data` | `build/tests/test_crystal` | `tests/test_crystal.cpp` | `mv_data` | 48 | NaCl 晶体数据与加载校验 |
| `chemistry_data` | `build/tests/test_chemistry` | `tests/test_chemistry.cpp` | `mv_data` | 28170 | Aufbau 顺序、排布式、轨道填充、离子、跃迁、缓存、118 元素全局断言 |
| `command` | `build/tests/test_command` | `tests/test_command.cpp` | `mv_data` + `app/{command,command_table,mode}.cpp` + `orbital/{shape,cloud}.cpp` | 675 | **仅测试编译的保留纯逻辑**：行解析、缩写/前缀/歧义、27 条命令参数校验与动作、补全、helpText（不进入主程序） |
| `mode` | `build/tests/test_mode` | `tests/test_mode.cpp` | `app/mode.cpp` | 18 | **仅测试编译的保留纯逻辑**：`Mode` 枚举、`decideEsc` 7 级优先级、`modeName` |

- 5 个测试都**不链 glad / GLFW / ImGui**，无窗口可跑；`mv_data` 只链纯逻辑与 json。
- `command` / `mode` 是为保留命令纯逻辑而保留的测试目标（主程序不编译这些源文件）；`test_command` 额外 include `external/glm`（`app_state.h` 需要）。
- `MV_SOURCE_DIR` 是配置期写进编译器的源码路径；移动仓库后要重新配置。测试报 `cannot open .../assets/...` 即此原因。
- 单独看某组：`./build/tests/test_chemistry | tail -1`（输出 `OK (N checks, 0 failures)`）。

## §4 CLI 回归基线（30 条 + cache-stats）

日常回归用下面 30 条命令（逐条跑 `./build/molecule_viewer <args>`，比较 stdout+stderr 与退出码）：

| # | 命令 | # | 命令 |
|---|---|---|---|
| 1 | `--dump O` | 16 | `--dump-shells O -2` |
| 2 | `--dump Au` | 17 | `--dump-shells H 1` |
| 3 | `--dump Og` | 18 | `--dump-atom3d Fe` |
| 4 | `--dump Xx`（exit 255） | 19 | `--dump-atom3d Fe 2` |
| 5 | `--dump C` | 20 | `--dump-atom3d O -2` |
| 6 | `--dump H` | 21 | `--dump-crystal nacl` |
| 7 | `--dump-levels H` | 22 | `--dump-crystal nacl 0`（exit 255） |
| 8 | `--dump-levels Na` | 23 | `--dump-crystal nacl 2` |
| 9 | `--dump-levels Fe` | 24 | `--dump-transition Fe` |
| 10 | `--dump-levels U` | 25 | `--dump-transition H` |
| 11 | `--dump-shells Fe` | 26 | `--dump-transition H 0 2p 3s` |
| 12 | `--dump-shells Fe 2` | 27 | `--dump-transition Na 1` |
| 13 | `--dump-shells Fe 3` | 28 | `--dump-orbital pz` |
| 14 | `--dump-shells Fe 27`（exit 255） | 29 | `--dump-cloud 3dz2` |
| 15 | `--dump-shells Fe -4` | 30 | `--dump-table` |

关键断言（详细数值以实际输出为准，完整报告内其他字段也属于回归范围）：

| 命令 | 必须满足 |
|---|---|
| `--dump Fe` | `1s2 2s2 2p6 3s2 3p6 3d6 4s2`；Fe2+ `3d6` / Fe3+ `3d5`；neutron count 30；block d；covalent radius 1.32 A；Fe2+ 78 pm / Fe3+ 64.5 pm |
| `--dump Cr` / `Cu` | 例外排布 `3d5 4s1`（Cr3+ `3d3`）/ `3d10 4s1`（Cu+ `3d10`） |
| `--dump O` | `1s2 2s2 2p4`；electronegativity 3.44；oxidation states `-2,-1`；`--dump O` 与 `--dump 8`、`--dump o` 等价（大小写不敏感） |
| `--dump C` | `commonIons` 为空（碳不形成简单离子） |
| `--dump Xx` | exit 255，列出 118 个可用符号 |
| `--dump-table` | 1–7 周期 118 格；第 6/7 周期 f 区按 `group=3` 占位（`Cs Ba La Hf …` / `Fr Ra Ac Rf …`） |
| `--dump-levels` | 文本从上到下为高→低能量（4s 行在 3d 之后）；`Ca` 上方有空 3d 占位；`U` 19 行且 5f 在 6d 下方；每行亚层按 rank 单调 |
| `--dump-shells Fe` / `Fe 2` / `O` | `[2 8 14 2]`（26 p + 30 n）/ `[2 8 14]` 24 e-（4s 先失）/ `[2 6]`；`Fe 27` exit 255（超出 `[-4, 26]`） |
| `--dump-crystal nacl` | 8 ions / repeat 1；nearest Na+–Cl- 282.000 pm x6；`nacl 0` exit 255；`nacl 2` = 64 ions |
| `--dump-transition H 0 2p 3s` | `656.4 nm`、`1.889 eV`、`red`、`visible` |
| `--dump-orbital pz` | 2450 vertices、4608 triangles；bbox z=±1.000、x/y=±0.500；两瓣相接 |
| `--dump-cloud 3dz2` | `<r> ≈ 10.5`、`r nodes = 0` 等统计在误差内；20000 points |
| `--dump-cache-stats` | exit 0：`hits 11682 / misses 118`、`pointers: stable`、`results : all valid`（`--dump-cache-stats` 不计入 30 条，每次回归也跑） |

- 历史基线快照（本机 `build/regress/d41/`，不入 git）：本次 30 条中 29 条与快照逐字节一致（含 exit code），
  `--dump-levels U` 为补充覆盖项（f 区）。首次建立或更新基线时把 30 份输出保存到 `build/regress/<date>/`（不入库）。
- 回归对比必须把 **stdout 与 stderr 合并**（错误命令的 `[error] ...` 在 stderr；`element database: ...` 行在 stdout）。
- 预期内的功能变化（新命令、新字段）：在 [IMPLEMENTATION_STATUS.md](IMPLEMENTATION_STATUS.md) 与 devlog 记录后更新基线；非预期差异一律视为回归。

## §5 静态检查（每次收尾）

```bash
# 1) glad 只允许 3 个文件（锚行首，避免注释误命中）
grep -rnE "^[[:space:]]*#[[:space:]]*include[[:space:]]*<glad" src/
# 期望恰好：src/shader.h、src/render/renderer.cpp、src/main.cpp

# 2) nlohmann/json 只允许 3 个文件
grep -rln "nlohmann/json.hpp" src/
# 期望：src/chemistry/element_database.cpp、src/chemistry/transition.cpp、src/data/crystal_loader.cpp

# 3) 版本字符串
./build/molecule_viewer --version     # Molecule Viewer v0.6.0
git tag --sort=-v:refname | head -5   # 发版前确认下一个未用号（当前最新已用 v0.7.0-alpha2）
```

- **源码字符串字面量非 ASCII 为 0**：扫描 `src/` 下 `.cpp`/`.h` 的字符串字面量（不含注释）中的非 ASCII 字符，结果必须为 0
  （中文只允许进注释、文档与 JSON 数据；控制台/UI/报错一律英文 ASCII）。本机 2027-01-01 实测 `TOTAL 0`。
- **冻结文件检查**：`git status --short` 应显示 ` M src/app/input.cpp`（历史本地改动，保留）、`?? web/`、`?? .github/workflows/web.yml`；
  这些不得被 `git add`。其余已跟踪文件不应有未预期改动。
- 分层检查（必要时）：`grep -rnE "glad|imgui" src/chemistry src/data src/scene src/orbital src/app/command.cpp src/app/mode.cpp` 只应命中文档注释或为空。

## §6 最新基线记录（2027-01-01 回退到 v0.6.0 后重跑）

| 项 | 结果 |
|---|---|
| 构建 | `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j` 重新配置并构建成功，**0 warning**（代码 = v0.6.0 + 仅测试编译的命令纯逻辑） |
| CTest | `5/5` 通过：6457 + 48 + 28170 + 675 + 18（各组单独运行输出 `OK (N checks, 0 failures)`） |
| `--version` / `--help` | `Molecule Viewer v0.6.0`；`--help` 为 v0.6.0 文本（无启动页说明，Controls 含 `Esc clear selection; quit when nothing is selected`） |
| 30 条 CLI 回归 | 全部按预期退出码（3 条错误命令为 255：`--dump Xx`、`--dump-shells Fe 27`、`--dump-crystal nacl 0`）；29 条与 `build/regress/d41` 逐字节一致（stdout+stderr+exit）；`--dump-levels U` exit 0、29 行输出 |
| `--dump-cache-stats` | exit 0；hits 11682 / misses 118 / pointers stable / results all valid；lookup 约 0.225 ms |
| glad include | 3 行（shader.h / renderer.cpp / main.cpp） |
| JSON include | 3 文件（element_database.cpp / transition.cpp / crystal_loader.cpp） |
| ASCII 扫描 | `TOTAL 0` |
| git 状态 | 仅代码回退提交 + 文档同步；`src/` 无其他改动（`input.cpp` 为既有本地改动，`web/` 未跟踪） |

## §7 验证边界（明确 `UNVERIFIED` 的范围）

| 范围 | 已验到哪 | 未验 / 怎么验 |
|---|---|---|
| GUI 视觉与交互（旧式独立面板、拾取、测量、跃迁动画、晶体视觉、2D） | 只有代码、单测与历史真机截图（D22–D27）；**当前环境无显示服务器，本次未跑 GUI** | 用户在带显示的机器 `./build/molecule_viewer` 自查；操作与键位见 README 操作节与 `--help` |
| Windows MSVC | CI 编译（历史）；本地 MinGW 交叉编译可用 | 未实机运行；需一台 Windows 机跑 Release 产物 |
| Web / WASM | D27 曾用 Emscripten + 无头 Chromium 实测基础交互；本次冻结未重编 | 当前工作树 `web/`、`web.yml`、`input.cpp` 未提交；解冻后按阶段 I 验证（HTTP 服务、无头浏览器） |
| macOS | 无 | 未在 macOS 构建/运行；仅有路径适配代码 |
| 性能 / 大文件 | 无系统基准；仅缓存查找耗时与点云统计 | 未做帧率/大分子压力测试 |
| 发布包 | CI 配置存在（Linux + Windows MSVC；tag `v*` 发 Release） | 未在本地复现 tag 触发；tag 由用户打，`-alpha` 需手动勾 pre-release |

> 规则：没跑的测试不写通过；不能跑 GUI 时明确说明并把预期结果写进 devlog 供用户自查；不自动启动可见 GUI 窗口。

## §8 常见故障速查（Top 12）

| 现象 | 根因 / 处理 |
|---|---|
| `GLFW 初始化失败` 但显卡正常 | CMake 缓存留下 `GLFW_BUILD_X11=OFF` 编出 null 后端 → 全新构建目录或清缓存，确认走 `find_package(glfw3)` |
| 改了 JSON 但界面/`--dump` 不变 | `assets/` 被拷进 `build/assets/` → 重新 `cmake --build build` |
| 控制台/UI 出现 `?` 或方框 | 字符串里写了非 ASCII/中文 → UI 与控制台只用英文 ASCII（`name_cn` 不进界面） |
| `ctest` 报 `No tests were found` | 没重新配置 CMake 或 `-DBUILD_TESTING=OFF` → 重新 `cmake -S . -B build`，`ctest -N` 应列 5 组 |
| 测试报 `cannot open .../assets/...` | `MV_SOURCE_DIR` 指向旧路径 → 重新配置 CMake |
| 原子互相穿透 / 透明后画面异常 | 透明阶段结束未还原 `glDepthMask(GL_TRUE)`、`glDisable(GL_BLEND)`、`glCullFace(GL_BACK)`；或绘制顺序反了（必须不透明→点云→半透明） |
| Fe²⁺ 算成 `3d4 4s2` | 阳离子必须按最外层先失（n 大先失，同 n l 大先失），不是按 Aufbau 逆序删 |
| 能级图 4s 画在 3d 上面 | 用了书写/填充顺序；必须按 `key.rank`（能量）排序 |
| 面板里 mean r 永远 `--` | `main` 没把 `render::cloudStats()` 传给 `drawControlPanel()` |
| 点选总是偏一个原子 | 拾取用了上一帧相机；必须 `camera::viewAt(camera::position())` |
| 链接报 `multiple definition of g_app` | 头文件全局变量没写 `inline`（C++17） |
| Web 本地打开白屏 / 加载 `.wasm` 失败 | 必须 HTTP 服务（`file://` 被拦）；且 `IMGUI_IMPL_OPENGL_ES3`、`glPolygonMode` 需 `#ifndef __EMSCRIPTEN__` |
| MSVC 报 `min/max` 语法错误或中文乱码 | 加 `NOMINMAX` / `/utf-8`（CI 已配）；本地不跑 MSVC 时交 CI |

（更多历史排错细节在 git 历史中的旧 AGENTS.md 与 `devlog/archive/`，不在此重复。）

## §9 基线维护规则

1. 每次改代码收尾：重跑 §2 构建（0 warning）、§3 ctest、§4 30 条回归 + cache-stats、§5 静态检查；把结果写进 §6（日期、commit、版本）与本日 devlog。
2. 输出变化先判断是否预期：非预期必须修到一致；预期变化（新命令/字段/行为变化）才更新 §4 期望与基线快照，并在 [IMPLEMENTATION_STATUS.md](IMPLEMENTATION_STATUS.md) 记录。
3. 新增测试组 / 改变 checks 数：同步 §3 表格、[AGENTS.md](AGENTS.md) 命令注释、`IMPLEMENTATION_STATUS.md` §1。
4. 不在本文件重复写代码清单或架构规则；引用 [PROJECT_INVENTORY.md](PROJECT_INVENTORY.md) 与 [ARCHITECTURE_REVIEW.md](ARCHITECTURE_REVIEW.md)。

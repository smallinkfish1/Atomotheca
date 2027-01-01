# AGENTS.md

Atomotheca（原子典）是一个用 C++17 + OpenGL 3.3 手写的分子与原子结构 3D 可视化程序（学习导向，非工业级）。
本文件只放「代理干活必须知道的规则与入口」；细节一律在下列文档中，不在这里重复。

## 文档地图（开工先读）

| 文档 | 回答什么 |
|---|---|
| [HANDOVER_REPORT.md](HANDOVER_REPORT.md) | 现在在哪、等用户决定什么、下一步做什么、雷区 |
| [IMPLEMENTATION_STATUS.md](IMPLEMENTATION_STATUS.md) | 计划 vs 实际、阶段/版本状态、占位文案 |
| [ARCHITECTURE_REVIEW.md](ARCHITECTURE_REVIEW.md) | 分层与契约、状态所有权、技术债、风险、Blender 目标架构 |
| [BUILD_TEST_BASELINE.md](BUILD_TEST_BASELINE.md) | 环境、构建、CTest、30 条回归、静态检查、验证边界、排错 |
| [PROJECT_INVENTORY.md](PROJECT_INVENTORY.md) | 源码/数据/功能/命令/测试/文档清单 |
| [README.md](README.md) | 面向使用者的功能、操作、编译说明（功能变化时同步更新） |
| [docs/data-sources.md](docs/data-sources.md) | 元素数据来源与取舍 |

- 权威顺序：代码与实测 > 根目录 5 份主文档与 README > `devlog/archive/` 与 devlog 分支历史（**只读参考，非规范**）。
- 旧计划文档已归档到 `devlog/archive/`（含 Blender UI 方案原文）；逐日原理 `principles/`、发布说明 `releasenotes/`、截图 `screenshots/` 在 GitHub `devlog` 分支（本地 worktree `../molecule-viewer-devlog`）。
- 分支角色（2027-01-01 回退后）：`main` = v0.6.0 代码基线 + 保留命令纯逻辑（仅测试编译）；`dev-ui-vim` = 回退前的 Vim 式 Shell（D43–D45，`07ea1b5`）；`dev-ui-blender` = Blender 式 UI 开发分支（与 main 同基线）。
- 任务 / 技术债 / 待决策跟踪以根文档 + `docs/development/`（任务包与 `reports/`）为准；GitHub Issues / Milestones / Projects 暂缓（2027-01-01 决定，见 HANDOVER §9）。

## 项目定位

- 覆盖（main，v0.6.0 基线）：分子文件查看（`.mol` V2000 / `.pdb`）、球棍/空间填充、键长键角测量、118 元素周期表与电子排布引擎、能级图、s/p/d 轨道形状、电子云、2D 玻尔视图、3D 原子核与壳层、NaCl 晶体、电子跃迁示意。原 Vim 式 Shell 代码只在 `dev-ui-vim` 分支，不在 main。
- 非目标：量子化学计算、分子动力学、百万原子渲染、通用 GUI 框架、运行时依赖/包管理器、C++ 中硬编码大段化学数据。
- 最终形态包含网页版（同一份 C++ 经 Emscripten 编 WASM），但 Web 目前**冻结**到阶段 I。

## 技术栈（已锁定，不要更换）

| 用途 | 选型 | 说明 |
|---|---|---|
| 语言 | C++17 | 不用 C++20 特性 |
| 图形 API | OpenGL 3.3 Core | 不用 Vulkan / DirectX |
| 窗口与输入 | GLFW 3.4（≥3.3） | 不用 SDL / 平台原生窗口 API |
| 函数加载 | GLAD | `external/glad/` 随仓库 |
| 数学库 | GLM | 系统包或 `external/glm/` |
| UI | Dear ImGui 1.90.9（非 docking） | 不用 Qt / Web 前端；`external/imgui` 需自行 clone（gitignore） |
| 构建 | CMake ≥ 3.16 | |
| JSON | nlohmann/json 3.11.3 单头 | `external/json/nlohmann/json.hpp` 随仓库 |
| 脚本 | Python 3 | 只生成测试资源/数据，不参与运行时 |

- 禁止引入：Qt、SDL、Vulkan、bgfx、assimp、需要包管理器的运行时依赖、>5 MB 第三方库。

## 环境与构建速查

```bash
sudo apt install build-essential cmake git libglfw3-dev libgl1-mesa-dev libglm-dev
git clone --depth 1 --branch v1.90.9 https://github.com/ocornut/imgui.git external/imgui

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)                # 必须 0 warning（GNU 14.2.0 基线）；MSVC /W4
ctest --test-dir build --output-on-failure   # 期望 5/5：element_data 6457、crystal_data 48、
                                              # chemistry_data 28170、command 675、mode 18
./build/molecule_viewer --version             # Molecule Viewer v0.6.0（当前 main 回退基线）
```

- 全新构建用独立目录（`cmake-build-fresh` 等，已被 `.gitignore` 覆盖）；**禁止 `rm -rf build/`**。
- 改源 `assets/` 后必须重新构建（文件拷进 `build/assets/`）；GLFW 缓存坑、Web 命令等见 [BUILD_TEST_BASELINE.md](BUILD_TEST_BASELINE.md) §2。
- 完整验证清单（30 条 `--dump*` 回归、`--dump-cache-stats`、静态检查）见 [BUILD_TEST_BASELINE.md](BUILD_TEST_BASELINE.md) §4–§5。

## 硬约束（不可违反）

1. **分层单向**：`main → {render, ui} → app → orbital`；`chemistry/`、`data/` 为纯数据/规则层。
   `#include <glad/glad.h>` 只允许 `src/main.cpp`、`src/shader.h`、`src/render/renderer.cpp` 三个文件；
   `app/command.*`、`app/mode.*` 不 include ImGui / GLFW / glad / glm；`ui/` 不 include `render/`（GPU 数据由 `main` 传参）。
2. **英文 ASCII 输出**：控制台输出、报错、UI 文案、文件对话框标题一律英文 ASCII；`name_cn` 只留在 JSON 数据。中文只进注释、文档、JSON。
3. **数据在 JSON**：化学数据只放 `assets/data/*.json`；`elements.json` 由 `.dev/build_elements.py` 生成、不手改；
   只有 `chemistry/element_database.cpp`、`chemistry/transition.cpp`、`data/crystal_loader.cpp` 可 include `nlohmann/json.hpp`。
4. **版本与 tag**：版本唯一来源 `CMakeLists.txt` 的 `project(VERSION x.y.z)` + `MV_VERSION_SUFFIX`（如 `"-alpha3"`）；
   tag 名必须与 `--version` 一致；**tag 由用户打**，不自动 `git tag`、不 force push、不改写已推送历史；不动 `build.yml`（用户维护）。
5. **冻结项不提交不修改**：`src/app/input.cpp` 的既有本地改动、`web/`、`.github/workflows/web.yml`（阶段 I 才解冻）。
   每天 `git add` 只列当天文件，**禁止 `git add -A`**。
6. **状态与科学表述**：不做全局大重构；**新子系统自持状态，禁止往 `app_state.h` 新增 `g_*`**（`g_shell`→`g_workspace` 唯一替换待 Blender 方案）；
   不把启发式/示意模型说成事实（键推断来源、2D 玻尔/动画/能层缩放需标 schematic；见 ARCHITECTURE_REVIEW D-05/D-06）。
7. **安全**：不删用户数据/不改 `~/` `/etc` `~/.config`；不下载执行二进制；数据只走本地；不自动启动可见 GUI 或截图；需要装包时把命令交给用户。

## 代码风格

- 注释中文、标识符英文；注释写「为什么」；关键数学公式与 GL 状态操作必须注释。
- `#pragma once`；`.h` 只声明、实现放 `.cpp`；优先 `std::vector/string/unique_ptr`，不用裸 `new`；不用模板元编程/复杂宏/RTTI。
- 性能：渲染循环内禁止动态分配/扩容（网格与缓冲在循环外建）；GL 调用只在 renderer 层；透明批次结束还原 depthMask/blend/cull。
- 平台差异只在 `path_utils.h` / `file_dialog.h` 等适配文件用 `#ifdef` 隔离。
- 不要为了行数而拆文件或把逻辑塞进别处；行数是风险信号（超预算债务见 ARCHITECTURE_REVIEW §4）。

## 工作流与文档义务

- **默认一次只推进一项/一天**；用户没让连做就不顺手做后面；不确定的计划/科学/架构问题先提出来给选项，不擅自改方向。
- 开工前：读 HANDOVER_REPORT + IMPLEMENTATION_STATUS +（涉及架构时）ARCHITECTURE_REVIEW + BUILD_TEST_BASELINE，检查 `git status` 与 HEAD。
- 收尾必须：
  1. 跑验证并写清「跑过什么、没跑什么」（未跑 GUI 标 `UNVERIFIED`，预期结果写进 devlog 供用户自查）；
  2. 更新受影响的主文档：`IMPLEMENTATION_STATUS.md`（状态与证据）必改；本文件/其他 4 份按需；
  3. 功能/操作/CLI/目录变化时同步 `README.md`（其中 `--dump*` 示例须与实际输出逐字一致）；
  4. 按保留的 devlog 约定写 `principles/dayNN-主题.md` 与 `releasenotes/dayNN-主题.md`（在 `devlog` 分支 worktree `../molecule-viewer-devlog`，
     含原理、改动表、GUI 预期、发布说明 front matter `version/day/title`，非发版日 `version: pending`），并更新 devlog 根 `README.md` 索引；
     `main` 不再改 `devlog/archive/` 原文；
  5. 提交：Conventional Commits + 中文摘要（如 `feat(ui): ...`、`docs(devlog): ...`），代码与文档分开提交；
     授权用指定 SSH 命令推送 `origin main` / `origin devlog`；提交前检查 `git diff` 无意外文件。
- 发版五步（收口日/提前发版）：① `git tag --sort=-v:refname | head -5` 取未用号；② 改 `CMakeLists.txt` `VERSION`/后缀；
  ③ 在 devlog worktree 把本次覆盖的所有天 `releasenotes/*.md` 的 `version` 回填为同号并 `push origin devlog`（CI 按 tag 去后缀匹配拼 Release 正文）；
  ④ 重建 0 warning + 跑回归；⑤ 确认两端已推送后**提醒用户打 tag**（`-alpha` 需用户手动勾 pre-release，`-beta`/`-rc` 自动标）。
- 版本线：A `0.3` / B `0.4` / C `0.5` / D `0.6` / **E 收口即 `1.0.0`** / F `1.1.0` / P `1.2.0` / G `1.3.0` / H `1.4.0` / Web `web-v1.5.0` / 最终 `2.0.0`；
  第三位 = 阶段内第几次发布，只增不复用。当前 main 版本 `0.6.0`（回退基线）；`v0.7.0-alpha1` / `v0.7.0-alpha2` 是已保留的历史 Vim 预览 tag；
  Blender UI 阶段 E 的排期与预览版本线待用户定（Q7，避免复用已用过的 alpha 号）。

## 协作与验证底线

- 直接给结论，不客套、不奉承；不同意就指出并给替代方案；不确定就明说，不编造 API/结果；中文为主，术语保留英文。
- 说「已验证」必须真跑过；测试结果、行数、tag、哈希一律给实际输出，不凭记忆写。
- 不能验证的范围要明说（本环境无显示服务器：不能跑 GUI；Windows/macOS/Web 未实机）；未跑就说未跑。
- 已知坑速查见 [BUILD_TEST_BASELINE.md](BUILD_TEST_BASELINE.md) §8；历史排错细节查 git 历史或 `devlog/archive/`。

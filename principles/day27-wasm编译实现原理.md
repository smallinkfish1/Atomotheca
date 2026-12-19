# WebAssembly 构建实现原理（零基础向）

这份文档解释：**同一份 C++ 代码为什么能变成浏览器里打开的网页**、这次具体修了哪些东西、
以及怎样在不弹窗口的情况下验证它（原使用说明已随日志整理移除，运行方式与验证命令见第 6 节）。

## 1. 编译器换了，代码没换

桌面版用 g++ / MSVC 把 `src/*.cpp` 编成 x86 机器码；Web 版把同样的 `.cpp` 交给 **Emscripten**：

```
C++ 源码 ──em++──► LLVM IR ──► WebAssembly (.wasm) + JS 胶水 (.js) + 虚拟文件系统数据 (.data)
```

- `.wasm`：可执行的二进制指令（浏览器里的虚拟机执行它）；
- `.js`：启动器，负责加载 `.wasm`、创建 canvas / WebGL 上下文、把点击/键盘事件转发进 wasm；
- `.data`：用 `--preload-file` 打包进去的 `assets/` 与 `src/shaders/`，运行时会解到浏览器的
  内存文件系统 **MEMFS** 里，C++ 的 `std::ifstream` 照常 `open("src/shaders/sphere.vert")`。

触发方式只有一个：用 `emcmake` 代替 `cmake`。它会传入 `CMAKE_TOOLCHAIN_FILE=Emscripten.cmake`，
CMake 里 `if(EMSCRIPTEN)` 成立，于是进入早就写好的 Web 分支（链接参数、`.html` 后缀、跳过桌面 GLFW/GLAD）。
我们新增的 `-DMV_BUILD_WEB=ON` 只是防呆：如果某人用普通 gcc 加了这个开关，CMake 立刻 `FATAL_ERROR`，
免得编出一个「以为是网页版」的桌面 exe。

## 2. 图形栈怎么换的

桌面版是 `GLFW + GLAD + OpenGL 3.3 Core`；Web 版是 `GLFW 的 Emscripten 移植 + GLES3/WebGL2`：

| 桌面 | Web | 代码位置 |
|---|---|---|
| `#include <glad/glad.h>` | `#include <GLES3/gl3.h>` | `main.cpp` / `shader.h` / `renderer.cpp` 的 `#ifdef __EMSCRIPTEN__` |
| `glfwInit/glfwCreateWindow` | 同一套 GLFW API，由 `-sUSE_GLFW=3` 端口实现（内部创建 WebGL2 上下文） | `src/app/window.cpp` 不用改 |
| `gladLoadGLLoader(...)` 加载函数指针 | 跳过：GLES3 函数由浏览器直接提供 | `main.cpp` |
| `while (!glfwWindowShouldClose(w)) renderFrame();` | `emscripten_set_main_loop(renderFrame, 0, 1)`，由浏览器 `requestAnimationFrame` 驱动 | `main.cpp` |
| 着色器 `#version 330 core` | 运行时改为 `#version 300 es` + 片段着色器插 `precision highp float;` | `shader.h` 的 `adaptGLSL()`（D14 已写好） |
| `glEnable(GL_PROGRAM_POINT_SIZE)` | GLES3 不需要，已用 `#ifndef __EMSCRIPTEN__` 隔离 | `renderer.cpp` |

因为主循环不返回（simulate_infinite_loop=1），所有跨帧状态必须放在全局 `inline` 变量里 ——
这就是 D21/D23 把状态放进 `app_state.h` / `AtomState` 的原因之一。

## 3. 这次真正踩到并修掉的 5 个问题

### 3.1 `glPolygonMode` 在 WebGL2 里不存在

`renderer.cpp` 初始 GL 状态里调用了 `glPolygonMode(GL_FRONT_AND_BACK, GL_FILL)`。
桌面 OpenGL 支持，GLES3/WebGL2 根本没有这个函数 —— 编译直接报未定义。
WebGL2 的三角形默认就是实心填充，所以用 `#ifndef __EMSCRIPTEN__` 包起来即可。
plan2 §17.4 的差异表早就写了这一条，但旧代码漏了隔离，这是首次真编 wasm 的第一处报错。

### 3.2 ImGui 在 Emscripten 下默认选 ES2

`external/imgui/backends/imgui_impl_opengl3.h` 里有这段自动检测：

```c
#elif defined(__EMSCRIPTEN__) || defined(__amigaos4__)
#define IMGUI_IMPL_OPENGL_ES2     // Emscripten -> GL ES 2, "#version 100"
```

如果不干预，ImGui 后端会按 GLSL ES 1.00 编译，与我们的 WebGL2（`MIN_WEBGL_VERSION=2`）冲突。
我们在 CMake 里给 `imgui` 目标加 `target_compile_definitions(imgui PUBLIC IMGUI_IMPL_OPENGL_ES3)`，
配合 `window.cpp` 里已有的 `ImGui_ImplOpenGL3_Init("#version 300 es")`。
另外 `-sUSE_GLFW=3` 是链接设置，放到 imgui 的 *compile options* 里会产生
`linker setting ignored during compilation` 告警 —— 端口头文件本来就在 sysroot 里，删掉即可。

### 3.3 CMake 把第二个 `--preload-file` 吞了

原来的写法：

```cmake
target_link_options(molecule_viewer PRIVATE
    --preload-file ${...}/assets@assets
    --preload-file ${...}/src/shaders@src/shaders)
```

CMake 对 `target_link_options` 里**完全相同的 token 会去重**，于是第二行的 `--preload-file`
被删掉，最终命令变成：

```
... --preload-file /path/assets@assets /path/src/shaders@src/shaders ...
```

emcc 只认第一个，第二个路径被 clang 当成输入文件，报
`.../shaders@src/shaders: No such file or directory`。
改成 `--preload-file=路径@目标` 后两个 token 不同，不会被去重：

```cmake
--preload-file=${CMAKE_CURRENT_SOURCE_DIR}/assets@assets
--preload-file=${CMAKE_CURRENT_SOURCE_DIR}/src/shaders@src/shaders
```

### 3.4 Web 分支自己的编译告警

桌面编译不走的代码在 `-Wall -Wextra` 下会冒出未使用参数/函数告警（项目要求零告警）：

- `input.cpp` 的 `key_callback` 在 Web 分支不调用 `glfwSetWindowShouldClose(window, ...)` →
  在 `__EMSCRIPTEN__` 分支 `(void)window; (void)mods;`；
- `drop_callback` 只在桌面注册（Emscripten 的 GLFW 移植没有 drop）→ 整个函数包进 `#ifndef __EMSCRIPTEN__`；
- `main.cpp` 的 `argc/argv` 在 Web 分支不读 → `(void)argc; (void)argv;`。

### 3.5 Debian 打包的 emscripten 找不到 `html-minifier-terser`

Release 链接最后一步会用 npm 工具压缩 HTML。Debian 3.1.69 包的 `get_npm_cmd()` 查找逻辑有缺陷
（报 `html-minifier-terser was not found!`）。HTML 压缩只省几 KB，且这个设置在任何 emsdk 下都合法，
所以直接加 `-sMINIFY_HTML=0` 跳过，避免依赖宿主机的额外 npm 包。
（JS 压缩仍由 Emscripten 自带的 acorn 完成；Debian 环境里把 `system/nodejs` 链到 `tools/node_modules`
即可让 acorn ESM 导入成功。）

## 4. 资源与着色器怎么进浏览器

- Emscripten 用 `--preload-file` 生成一个 `.data` 包，页面加载时 JS 自动把它挂到 MEMFS 的 `/assets`
  与 `/src/shaders`；
- `path_utils.h` 在 `__EMSCRIPTEN__` 下直接返回相对路径（不需要找 exe 所在目录）；
  MEMFS 默认工作目录是 `/`，所以 `assets/methane.mol`、`src/shaders/sphere.vert` 都能直接打开；
- 数据/着色器更新后**重新执行 `cmake --build build-web`** 就会重新打包 `.data`，不需要改任何加载代码；
- 页面里新增的 JSON 数据（元素、晶体、跃迁）只要放在 `assets/` 下就会自动进包 —— 这也是
  从 D22 起坚持「化学数据只放 `assets/data/`」的原因之一。

## 5. 干净的外壳页面 `web/shell.html`

Emscripten 默认的 HTML 模板会生成一个带 “powered by emscripten” 顶栏、Resize 复选框和日志
textarea 的页面。我们用 `--shell-file=web/shell.html` 换成极简页面：

- 只有一个 `<canvas id="canvas" tabindex="-1">`，CSS 宽高 `100vw/100vh`，页面主体深色；
- `<div id="loading">` 是加载遮罩；
- 在加载 `molecule_viewer.js` **之前**定义全局 `Module`：
  - `canvas`：返回页面里的 canvas，并挂 `webglcontextlost` 提示；
  - `setStatus(text)`：加载完成（空串）时隐藏遮罩；
  - `onRuntimeInitialized`：再兜底隐藏一次遮罩；
- 点击 canvas 时 `canvas.focus()`，保证随后按键（`L`/`P`/`Tab` 等）能进 GLFW 回调；
- `<script>` 标签不手写，使用 Emscripten 要求的占位符 `{{{ SCRIPT }}}`，由链接器替换为
  `molecule_viewer.js` 的 `<script async src=...>`；
- `<link rel="icon" href="data:,">` 避免浏览器自动请求 `/favicon.ico` 产生 404 控制台报错；
- `<meta name="viewport" content="width=device-width, initial-scale=1">` 为后续移动端做准备。

## 6. 独立的 CI 线

`.github/workflows/web.yml` 与 `build.yml` 完全分开：

- `push main` / 手动触发；`permissions: contents: read`；
- `mymindstorm/setup-emsdk@v14` 安装 `3.1.69`；clone ImGui `v1.90.9`（`external/imgui` 不入库）；
- 配置时加 `-DMV_BUILD_WEB=ON`，编译后打印四个文件的原始/gzip 体积；
- 只上传 artifact `molecule-viewer-web`（4 个文件），**不创建 Release**。
  桌面两平台（Linux + Windows MSVC）发布仍然只由 `build.yml` 在 `v*` tag 时执行，两边互不拖累。

## 7. 为什么可以「无头」验证

浏览器里的 WebGL 不一定需要真实 GPU：Chromium 带 SwiftShader（软件光栅化）可以在
`--headless=new` 下创建 WebGL2 上下文。验证脚本用 `playwright-core` 驱动解包出来的 Chromium：

- flags：`--no-sandbox --disable-dev-shm-usage --enable-unsafe-swiftshader --use-angle=swiftshader`；
- 监听 `console` / `pageerror` / `requestfailed` 事件 —— `std::cout/std::cerr` 会被 Emscripten
  转到浏览器控制台，所以程序版本行、`Loaded:` 摘要、着色器编译错误、数据库错误都能直接读到；
- 用 `page.mouse.click` / `page.keyboard.press` 模拟交互，再 `page.screenshot()` 检查画面；
- 因为全程无头，不会在用户桌面弹窗。

## 8. C++ 异常与浏览器的注意点

Emscripten 默认 `DISABLE_EXCEPTION_CATCHING=1`：本项目的 `try/catch`（JSON 解析错误、着色器
文件读取失败）在 wasm 里不会真正捕获异常，出错时可能直接中止页面。当前 Web 版只加载预置的合法
数据和 5 个示例分子，所以不会走到失败路径；阶段 F 做「浏览器上传任意 `.mol/.pdb` / URL 参数」
时，需要评估开启 `-fexceptions`（体积会涨一些）或改用不抛异常的错误码解析。

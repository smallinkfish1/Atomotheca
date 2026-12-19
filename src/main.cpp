// src/main.cpp
// 第 21 天：架构拆分（Atomotheca 模块第 7 天）。
//
// 这一天没有加任何**功能**，只把 2200 行的 main.cpp 按层切开：
//
//   app/      全局状态、相机、应用逻辑（分子、元素库、几何）、输入回调、命令行
//   render/   全部 OpenGL：着色器、网格上传、三阶段绘制、资源释放
//   ui/       ImGui：控制面板、3D 标签、周期表、能级图、轨道/点云控件
//
// 切完之后 main.cpp 只剩四件事：窗口 → ImGui → 每帧调度 → 清理。
// 这就是 AGENTS.md 里「架构铁律 1」要求的形态：main 只是入口和调度器。
//
// 拆分的原则是**只挪不改**：每个函数原样搬走，注释跟着走。
// 渲染逻辑经过第 18–20 天三轮打磨，任何"顺手重写"都可能弄坏只有肉眼能看见的效果。
//
// 前情提要（全部沿用）：
//   第 20 天：电子云点云（径向函数 + 概率撒点 + 相位两色）
//   第 19 天：3D d 轨道（5 个球谐形状）
//   第 18 天：3D s / p 轨道形状 + 半透明两阶段
//   第 17 天：2D 能级图
//   第 16 天：元素周期表面板
//   第 15 天：元素数据库（JSON 驱动）
//   第 14 天：Emscripten / WebAssembly 适配
//
// 桌面与 Web 的功能完全一致：球棍/填充、光照、拾取、键长键角、元素面板、轨道形状、电子云。

// ---------- 平台相关的头 ----------
#ifdef __EMSCRIPTEN__
#  include <GLES3/gl3.h>
#  include <emscripten.h>
#  include <emscripten/html5.h>
#else
#  include <glad/glad.h>
#endif

#include <GLFW/glfw3.h>

#include "app/app_state.h"
#include "app/camera.h"
#include "app/cli.h"
#include "app/input.h"
#include "app/scene.h"
#include "path_utils.h"
#include "render/renderer.h"
#include "ui/atom_view_2d.h"
#include "ui/control_panel.h"
#include "ui/energy_diagram.h"
#include "ui/periodic_table.h"

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <string>

#ifndef APP_VERSION
#  define APP_VERSION "0.3.0-dev"
#endif

// ==================== GLFW 错误回调 ====================
// GLFW 的 API 大多是"失败只返回 0/false"，不抛异常、不打日志。
// 不挂这个回调，出错时只能看到一句"初始化失败"，排查全靠猜。
static void glfwErrorCallback(int code, const char* description)
{
    std::cerr << "[GLFW error " << code << "] " << description << std::endl;
}

// 窗口尺寸变化时同步视口。放在 main 而不是 render 层：
// 它只做一件事，且必须紧跟上下文创建之后才生效。
static void framebufferSizeCallback(GLFWwindow* /*window*/, int width, int height)
{
    glViewport(0, 0, width, height);
}

// ============================================================
//  一帧的全部工作
//
//  桌面：由 while 循环反复调用
//  Web ：由 emscripten_set_main_loop 反复调用
//
//  所以它不能有任何"局部持久状态"——所有跨帧数据都在 app_state.h 的全局里
// ============================================================
static void renderFrame()
{
    const float currentFrame = static_cast<float>(glfwGetTime());
    float       deltaTime    = currentFrame - g_lastFrame;
    g_lastFrame = currentFrame;
    if (deltaTime > 0.1f) deltaTime = 0.1f;   // 断点/切窗口回来时不要跳一大步

    // 第 26 天：跃迁演示按真实时间推进（吸收 500 ms → 回落 500 ms → 自动清空）。
    // 放在事件处理之前：这一帧 UI 点击刚触发的跃迁，下一帧才走到这里，时序一致。
    app::updateExcitation(glfwGetTime());

    glfwPollEvents();
    glfwGetWindowSize(g_app.window, &g_winW, &g_winH);
    if (g_winW <= 0 || g_winH <= 0) return;   // 最小化时窗口尺寸可能是 0

    if (g_ui.autoRotate)
        g_autoAngle += g_ui.rotateSpeed * deltaTime;

    g_spinMatrix = glm::mat4(1.0f);
    if (g_autoAngle != 0.0f)
        g_spinMatrix = glm::rotate(glm::mat4(1.0f), g_autoAngle,
                                   glm::vec3(0.0f, 1.0f, 0.0f));

    // ---------- ImGui ----------
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    if (g_ui.showPanel)
        ui::drawControlPanel(render::cloudStats());

    // 第 16 天：周期表是独立窗口，跟控制面板的显隐互不影响
    ui::drawPeriodicTable(g_elements, g_atom, g_periodic);

    // 第 17 天：能级图跟着周期表的选择走（同一个元素、同一个离子）。
    // 第 23 天起「看什么」只有 g_atom 一处，三个面板都不会各说各话。
    if (g_energy.visible && !g_elements.empty())
    {
        if (const orbital::Element* current = g_elements.findByZ(g_atom.z))
            ui::drawEnergyDiagram(g_elements, current->atomicNumber,
                                  g_atom.charge, g_energy);
    }

    // 第 23 天：2D 玻尔视图。
    // 注意这一行是切 2D/3D 时唯一的动作 —— 没有 render:: 调用、没有网格重建，
    // 所以「切换前后显存占用不变」是结构上成立的，不靠测试去守。
    if (g_atom.view == app::ViewMode::Atom2D)
        ui::drawAtomView2D(g_elements, g_atom);

    // 第 20 天：电子云只在参数变化时重采样。
    // 比对四个标量（n / 角向 / 点数 / 种子）就够了，不是比整块点坐标 ——
    // 几十万个 float 的逐字节比较每帧都要跑一遍，比重新采样还慢。
    if (g_cloud.visible)
        render::syncCloud();

    // 第 24 天：3D 原子模型。和点云同一个套路：逐帧调用，内部比对
    // (z, charge, 核开关, 壳层开关, 尺度)，变了才重建实例缓冲。
    const bool atomModel = g_atom.atomModelActive();
    if (atomModel)
        render::syncAtomScene();

    // 第 25 天：离子晶体。同样是「逐帧调用、内部比对」，
    // 比对 (哪个晶体, 复制次数, 球半径缩放, 目标尺寸) 四个量。
    const bool ionic = ionicActive();
    if (ionic)
        render::syncIonicScene();

    // ---------- 相机 ----------
    // 注意：必须放在面板之后。
    // 面板里可能刚加载了新分子（改了 g_radius / g_app.molR），
    // 如果相机参数在面板之前算，加载后的第一帧会用旧距离，出现一帧缩放错乱。
    camera::update();

    const glm::mat4 view       = camera::view();
    const glm::mat4 projection = camera::projection();

    const float lightScale = std::max(1.0f, g_app.molR);
    const glm::vec3 lightPos     = g_cameraPos + KEY_LIGHT_OFFSET  * lightScale;
    const glm::vec3 fillLightPos = g_cameraPos + FILL_LIGHT_OFFSET * lightScale;
    const glm::vec3 fillColor    = FILL_LIGHT_BASE * g_ui.fillStrength;

    // 分子被隐藏时，标签也不能留 —— 否则几个字母会浮在轨道形状上，
    // 指向根本不存在的原子。（形状外壳、电子云、原子模型共用同一个判断）
    const bool moleculeVisible = !scene::moleculeHidden();

    if (moleculeVisible)
        ui::drawAtomLabels(view, projection);

    ImGui::Render();

    // ---------- 场景 ----------
    glClearColor(g_ui.bgColor[0], g_ui.bgColor[1], g_ui.bgColor[2], 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // 分三个阶段：先不透明（原子、键），再点云，最后半透明外壳。
    // 顺序不能颠倒 —— 透明物体必须最后画，否则会被先画的原子盖掉。
    // 点云排在轨道形状之前：外壳是「包在外面的壳」，让壳压在云上面更符合直觉。
    if (moleculeVisible)
        render::drawMoleculeOpaque(view, projection, lightPos, fillLightPos, fillColor);

    // 第 24 天的原子模型也分两批：核子/电子不透明（跟原子同一阶段），
    // 壳层透明（跟轨道外壳同一阶段，排在它后面）。
    if (atomModel)
        render::drawAtomSceneSolid(view, projection, lightPos, fillLightPos, fillColor);

    // 第 25 天的离子晶体：全不透明，一批画完（一次 draw call）。
    if (ionic)
        render::drawIonicSolid(view, projection, lightPos, fillLightPos, fillColor);

    if (g_cloud.visible)
        render::drawCloud(view, projection);

    if (g_orbital.visible)
        render::drawOrbitals(view, projection, lightPos);

    if (atomModel)
        render::drawAtomSceneShells(view, projection, lightPos);

    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

    glfwSwapBuffers(g_app.window);
}

// 初始化失败时的统一收尾。少写一行 ImGui_ImplOpenGL3_Shutdown 会泄漏上下文，
// 而这种泄漏在进程退出时看不出来，只能在 valgrind 里发现 —— 所以统一走这里。
static void shutdownImGui(GLFWwindow* window)
{
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
}

// ==================== main ====================
int main(int argc, char** argv)
{
    // ---------- 命令行 ----------
    // --help / --version / --dump* 在这里就全部处理完（含元素数据库加载），
    // opt.exitNow 为真时直接退出，连窗口都不开。
#ifdef __EMSCRIPTEN__
    const cli::Options opt;      // Web 没有命令行参数

    // Web：资源已打包进虚拟文件系统，路径固定
    std::string dbError;
    if (!scene::loadElementDatabase(&dbError))
        std::cerr << "[error] failed to load element database: " << dbError << std::endl;

    // 第 25 天：晶体清单同理。失败只影响晶体面板，不影响分子查看器。
    if (!scene::loadCrystalDatabase(&dbError))
        std::cerr << "[error] failed to load crystal database: " << dbError << std::endl;

    // 第 26 天：跃迁参考波长（transitions.json）。非类氢元素的跃迁靠它出波长；
    // 加载失败只意味着这些元素「没有可点的跃迁」，类氢体系（Rydberg 现算）照常工作。
    if (!scene::loadTransitionDatabase(&dbError))
        std::cerr << "[error] failed to load transition database: " << dbError << std::endl;
#else
    const cli::Options opt = cli::parse(argc, argv);
    if (opt.exitNow)
        return opt.exitCode;
#endif

    // ---------- 资源路径 ----------
    // 三级回退：当前工作目录 → exe 目录 → exe 上级目录。
    // 所以从项目根目录或 build/ 里运行都能找到 assets/ 与 src/shaders/。
    const std::string molPath = pathutil::resolveResource(opt.moleculePath);
    if (molPath.empty())
    {
        std::cerr << "[error] molecule file not found: " << opt.moleculePath << "\n";
#ifndef __EMSCRIPTEN__
        std::cerr << "       working directory: " << std::filesystem::current_path() << "\n";
#endif
        return -1;
    }

    // ---------- GLFW ----------
    // 先挂错误回调：glfwInit() / glfwCreateWindow() 失败时只返回 false，
    // 不告诉你原因。挂上之后 GLFW 会把具体错误打到 stderr，
    // 例如 "No supported platform was found"（GLFW 没编进任何窗口后端）。
    glfwSetErrorCallback(glfwErrorCallback);

    if (!glfwInit())
    {
        std::cerr << "[error] GLFW init failed!" << std::endl;
        std::cerr << "       common causes:" << std::endl;
        std::cerr << "       1. no display (SSH / plain TTY); DISPLAY is not set" << std::endl;
        std::cerr << "       2. GLFW was built without the X11 / Wayland backend (see GLFW error code above)" << std::endl;
        std::cerr << "       3. missing libGL / GPU driver" << std::endl;
        return -1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_DEPTH_BITS, 24);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    // 标题以前写死成 "Day 14"，从第 15 天起就没人改过 —— 已经和实际内容无关。
    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT,
                                          "Atomotheca - Molecular & Orbital Viewer",
                                          nullptr, nullptr);
    if (!window)
    {
        std::cerr << "[error] failed to create window!" << std::endl;
        std::cerr << "       GLFW initialised, but no OpenGL 3.3 Core context is available." << std::endl;
        std::cerr << "       If 'GLX: Failed to create context' appears above, it is a driver / GLX problem:" << std::endl;
        std::cerr << "         - VMs, remote desktops and GPU-less machines often cannot provide 3.3 Core" << std::endl;
        std::cerr << "         - check with glxinfo -B: Renderer = llvmpipe or an outright error means software rendering" << std::endl;
        std::cerr << "         - NVIDIA cards need the proprietary driver; nouveau usually stops before 3.3 Core" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);          // 垂直同步：不开会跑满 GPU，风扇狂转

    g_app.window = window;

    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    input::attach(window);        // 鼠标 / 滚轮 / 键盘 / 拖拽

#ifndef __EMSCRIPTEN__
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cerr << "[error] GLAD init failed!" << std::endl;
        glfwTerminate();
        return -1;
    }
    std::cout << "Molecule Viewer v" << APP_VERSION << std::endl;
    std::cout << "OpenGL: " << glGetString(GL_VERSION)
              << " | " << glGetString(GL_RENDERER) << std::endl;
#else
    std::cout << "Molecule Viewer v" << APP_VERSION << " (WebAssembly)" << std::endl;
    std::cout << "OpenGL ES: " << glGetString(GL_VERSION) << std::endl;
#endif

    glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    // 第 20 天：Core Profile 里 gl_PointSize 默认**不生效** ——
    // 不开这个开关，所有点都会是最小的 1 像素，点云看起来像一层噪点。
    // 它不是渲染循环里的逐帧状态，只在启动时开一次。
    //
    // Web（GLES3）不需要也不该调：那边 gl_PointSize 一直有效，
    // 而且 ES 的头文件里不一定有这个常量。
#ifndef __EMSCRIPTEN__
    glEnable(GL_PROGRAM_POINT_SIZE);
#endif

    // ---------- ImGui ----------
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;      // 不写 imgui.ini，省得在别人机器上留下一堆窗口位置

#ifdef __EMSCRIPTEN__
    // Web 上让 ImGui 跟随 canvas 尺寸
    io.DisplaySize = ImVec2(static_cast<float>(SCR_WIDTH),
                            static_cast<float>(SCR_HEIGHT));
#endif

    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForOpenGL(window, true);
#ifdef __EMSCRIPTEN__
    ImGui_ImplOpenGL3_Init("#version 300 es");
#else
    ImGui_ImplOpenGL3_Init("#version 330");
#endif

    // ---------- 加载分子 ----------
    if (!scene::loadMoleculeFile(molPath))
    {
        std::cerr << "[error] failed to load molecule file, exiting." << std::endl;
        shutdownImGui(window);
        return -1;
    }

    std::cout << "Loaded: " << g_app.fileName << std::endl;
    std::cout << "  atoms: " << g_app.molecule.atoms.size()
              << ", bonds: " << g_app.molecule.bonds.size() << std::endl;
    std::cout << "  elements: ";
    for (const auto& el : g_app.elements) std::cout << el << " ";
    std::cout << std::endl;
    std::cout << "  molecule radius: " << g_app.molR
              << ", camera distance: " << g_radius << std::endl;

    // ---------- 渲染资源（着色器 + 网格）----------
    std::string renderError;
    if (!render::init(&renderError))
    {
        std::cerr << "[error] " << renderError << std::endl;
        shutdownImGui(window);
        return -1;
    }

    g_lastFrame = static_cast<float>(glfwGetTime());

    // ==================== 启动主循环 ====================
#ifdef __EMSCRIPTEN__
    // Web：交给浏览器驱动。
    //   第 2 个参数 0 = 跟随显示器刷新率（requestAnimationFrame）
    //   第 3 个参数 1 = 不返回（内部用异常阻止 main 继续执行）
    //   ★ 正因如此，渲染所需的所有状态必须在全局，不能是 main 的局部变量
    emscripten_set_main_loop(renderFrame, 0, 1);
#else
    while (!glfwWindowShouldClose(window))
        renderFrame();
#endif

    // ==================== 清理（Web 上不会执行到这里）====================
    render::shutdown();
    shutdownImGui(window);

    std::cout << "Normal exit." << std::endl;
    return 0;
}

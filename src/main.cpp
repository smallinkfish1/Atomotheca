// src/main.cpp
// 第 21 天：架构拆分（Atomotheca 模块第 7 天）→ 第 27 天阶段 A 收口。
//
// 第 21 天把 2200 行的 main.cpp 按层切开：
//
//   app/      全局状态、相机、应用逻辑（分子、元素库、几何）、输入回调、命令行
//   render/   全部 OpenGL：着色器、网格上传、三阶段绘制、资源释放
//   ui/       ImGui：控制面板、3D 标签、周期表、能级图、轨道/点云控件
//
// 第 27 天再把「窗口与 ImGui 生命周期」搬到 app/window、把「GL 初始状态 + 整帧
// 绘制编排」搬到 render/renderer：main 只剩四件事 ——
// 读输入 → 更新 AtomState → 同步/调度场景 → 画面板。
//
// 分层铁律：glad 只能出现在 main.cpp / shader.h / render/renderer.cpp 三处。
// main 里剩下两处 GL 调用：framebuffer 回调的 glViewport、装载用的 gladLoadGLLoader。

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
#include "app/window.h"
#include "path_utils.h"
#include "render/renderer.h"
#include "ui/atom_view_2d.h"
#include "ui/control_panel.h"
#include "ui/energy_diagram.h"
#include "ui/periodic_table.h"
#include "ui/theme_min.h"
#include "ui/viewport_rect.h"
#include "ui/workspace_host.h"

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <cmath>
#include <filesystem>
#include <iostream>
#include <string>

// 窗口尺寸变化时同步视口。放在 main 而不是 render 层：
// 它只做一件事，且必须紧跟上下文创建之后才生效（也是 main 保留 glad 的两处之一）。
static void framebufferSizeCallback(GLFWwindow* /*window*/, int width, int height)
{
    glViewport(0, 0, width, height);
}

// W0 原型开关（--w0-prototype）：文件级静态，仅桌面 CLI 可置 true；Web 默认 false。
// 为 false 时 renderFrame 完全走 v0.6.0 旧路径，行为不变。
static bool g_prototypeMode = false;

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

    // ---------- ImGui：画面板 ----------
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    app::Rect prototypeViewport{};
    bool hasPrototypeViewport = false;
    if (g_prototypeMode)
    {
        // W1（--w0-prototype 入口暂沿用）：完整工作台宿主（顶栏工作区标签 + 区域 + 菜单 + 分隔条）。
        // 旧独立面板一律不画，避免与布局重叠；同时收集本帧 View3D 的逻辑矩形。
        hasPrototypeViewport = ui::drawWorkspaceHost(&prototypeViewport, &render::cloudStats());
    }
    else
    {
        if (g_ui.showPanel)
            ui::drawControlPanel(render::cloudStats());

        // 第 16 天：周期表是独立窗口，跟控制面板的显隐互不影响
        ui::drawPeriodicTable(g_elements, g_configEngine, g_atom, g_periodic);

        // 第 17 天：能级图跟着周期表的选择走（同一个元素、同一个离子）。
        // 第 23 天起「看什么」只有 g_atom 一处，三个面板都不会各说各话。
        if (g_energy.visible && !g_elements.empty())
        {
            if (const chemistry::ElementMeta* current = g_elements.findByZ(g_atom.z))
                ui::drawEnergyDiagram(g_elements, g_configEngine, current->Z,
                                      g_atom.charge, g_energy);
        }

        // 第 23 天：2D 玻尔视图。
        // 注意这一行是切 2D/3D 时唯一的动作 —— 没有 render:: 调用、没有网格重建。
        if (g_atom.view == app::ViewMode::Atom2D)
            ui::drawAtomView2D(g_elements, g_atom);
    }

    // ---------- 场景同步：逐帧调用，参数没变就立刻返回 ----------
    // 点云（D20）、原子模型（D24）、离子晶体（D25）都是「内部比对标量，变了才重建」。
    if (g_cloud.visible)
        render::syncCloud();

    const bool atomModel = g_atom.atomModelActive();
    if (atomModel)
        render::syncAtomScene();

    const bool ionic = ionicActive();
    if (ionic)
        render::syncIonicScene();

    // ---------- 相机 ----------
    // 必须放在面板之后：面板里可能刚加载了新分子（改了 g_radius / g_app.molR），
    // 面板之前算会用旧距离，出现一帧缩放错乱。
    camera::update();

    const glm::mat4 view       = camera::view();
    const glm::mat4 projection = camera::projection();

    // 分子被隐藏时标签也不能留 —— 否则字母会浮在轨道形状上，指向不存在的原子。
    const bool moleculeVisible = !scene::moleculeHidden();
    if (moleculeVisible)
    {
        if (!g_prototypeMode)
        {
            ui::drawAtomLabels(view, projection);
        }
        else if (hasPrototypeViewport && prototypeViewport.w > 0.0f && prototypeViewport.h > 0.0f)
        {
            // W1-08：标签坐标换算用 View3D 矩形宽高 + 与 render::drawView 相同的视口宽高比投影，
            // 并裁剪到视口矩形内（不溢出到相邻编辑器）。
            const glm::mat4 viewportProjection =
                camera::projection(prototypeViewport.w / prototypeViewport.h);
            ui::drawAtomLabelsInRect(prototypeViewport, view, viewportProjection);
        }
    }

    ImGui::Render();

    // ---------- 场景绘制 ----------
    // 不透明 → 点云 → 半透明 三阶段的顺序在 render::drawScene() 内固定，
    // 与 D20–D26 的 main 完全一致。
    if (!g_prototypeMode)
    {
        render::drawScene(view, projection);
    }
    else
    {
        // W0 T2-03：3D 场景只画在 View3D 区域矩形内（scissor + viewport + 按视口宽高比投影）。
        int fbW = 0, fbH = 0;
        glfwGetFramebufferSize(g_app.window, &fbW, &fbH);
        if (fbW > 0 && fbH > 0)
        {
            // 先整窗清 UI 底色（宿主窗口底色透明，分隔条/空隙不能残留上一帧 3D），
            // 再在视口矩形里画场景；没有 View3D 区域时只剩这层清屏。
            render::clearFrame(fbW, fbH, ui::kThemeMin.background.r, ui::kThemeMin.background.g,
                               ui::kThemeMin.background.b);
            if (hasPrototypeViewport && prototypeViewport.w > 0.0f && prototypeViewport.h > 0.0f)
            {
                const float scaleX = (g_winW > 0) ? static_cast<float>(fbW) / static_cast<float>(g_winW) : 1.0f;
                const float scaleY = (g_winH > 0) ? static_cast<float>(fbH) / static_cast<float>(g_winH) : 1.0f;
                const ui::RectPx px = ui::logicalRectToFramebuffer(prototypeViewport, fbW, fbH, scaleX, scaleY);
                const float aspect = prototypeViewport.w / prototypeViewport.h;
                const glm::mat4 viewportProjection = camera::projection(aspect);
                render::drawView(px.x, px.y, px.w, px.h, fbW, fbH, view, viewportProjection);
            }
        }
    }

    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    glfwSwapBuffers(g_app.window);
}

// ==================== main ====================
int main(int argc, char** argv)
{
    // ---------- 命令行 ----------
    // --help / --version / --dump* 在这里就全部处理完（含三个数据库的加载），
    // opt.exitNow 为真时直接退出，连窗口都不开。
#ifdef __EMSCRIPTEN__
    (void)argc;                  // Web 没有命令行参数，忽略 main 的两个参数
    (void)argv;
    const cli::Options opt;      // Web 没有命令行参数
    app::preloadDatabases();     // 元素 / 晶体 / 跃迁三个库，失败只打 [error]
#else
    const cli::Options opt = cli::parse(argc, argv);
    if (opt.exitNow)
        return opt.exitCode;
#endif
    g_prototypeMode = opt.prototype;

    // ---------- 资源路径 ----------
    // 三级回退：当前工作目录 → exe 目录 → exe 上级目录。
    const std::string molPath = pathutil::resolveResource(opt.moleculePath);
    if (molPath.empty())
    {
        std::cerr << "[error] molecule file not found: " << opt.moleculePath << "\n";
#ifndef __EMSCRIPTEN__
        std::cerr << "       working directory: " << std::filesystem::current_path() << "\n";
#endif
        return -1;
    }

    // ---------- 窗口 + OpenGL 上下文 ----------
    std::string winError;
    GLFWwindow* window = app::createMainWindow(&winError);
    if (!window)
    {
        std::cerr << "[error] " << winError << std::endl;
        return -1;
    }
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
#endif
    render::printContextInfo();

    // ---------- ImGui ----------
    app::initImGui(window);

    // ---------- 加载分子 ----------
    if (!scene::loadMoleculeFile(molPath))
    {
        std::cerr << "[error] failed to load molecule file, exiting." << std::endl;
        app::destroyWindow(window);
        return -1;
    }
    scene::printMoleculeSummary();

    // ---------- 渲染资源（GL 初始状态 + 着色器 + 网格）----------
    std::string renderError;
    if (!render::init(&renderError))
    {
        std::cerr << "[error] " << renderError << std::endl;
        app::destroyWindow(window);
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
    app::destroyWindow(window);

    std::cout << "Normal exit." << std::endl;
    return 0;
}

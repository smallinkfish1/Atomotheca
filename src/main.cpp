// src/main.cpp
// 第 21 天：架构拆分 → 第 27 天阶段 A 收口 → W1-11：默认进入 Blender 式新工作台。
// 分层铁律：glad 只能出现在 main.cpp / shader.h / render/renderer.cpp 三处；
// main 里剩下两处 GL 调用：framebuffer 回调的 glViewport、装载用的 gladLoadGLLoader。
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
#include "ui/control_panel.h"
#include "ui/legacy_ui.h"
#include "ui/theme_min.h"
#include "ui/viewport_rect.h"
#include "ui/workspace_host.h"
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <filesystem>
#include <iostream>
#include <string>

// 窗口尺寸变化时同步视口（main 保留 glad 的两处之一）。
static void framebufferSizeCallback(GLFWwindow* /*window*/, int width, int height)
{
    glViewport(0, 0, width, height);
}
// W1-11：默认新工作台；--legacy-ui 临时回退旧独立面板（W2-07 删除）；Web 冻结期保持旧界面。
static bool g_workbenchMode = true;
static bool g_startWithSplash = false;

// 新工作台：3D 场景只画在 View3D 区域矩形内（scissor + viewport + 视口宽高比投影）。
static void drawWorkbenchScene(const app::Rect& viewport, bool hasViewport, const glm::mat4& view)
{
    int fbW = 0, fbH = 0;
    glfwGetFramebufferSize(g_app.window, &fbW, &fbH);
    if (fbW <= 0 || fbH <= 0) return;

    // 先整窗清 UI 底色（宿主窗口底色透明，分隔条/空隙不能残留上一帧 3D），再画视口矩形。
    render::clearFrame(fbW, fbH, ui::kThemeMin.background.r, ui::kThemeMin.background.g,
                       ui::kThemeMin.background.b);
    if (hasViewport && viewport.w > 0.0f && viewport.h > 0.0f)
    {
        const float scaleX = (g_winW > 0) ? static_cast<float>(fbW) / static_cast<float>(g_winW) : 1.0f;
        const float scaleY = (g_winH > 0) ? static_cast<float>(fbH) / static_cast<float>(g_winH) : 1.0f;
        const ui::RectPx px = ui::logicalRectToFramebuffer(viewport, fbW, fbH, scaleX, scaleY);
        render::drawView(px.x, px.y, px.w, px.h, fbW, fbH, view,
                         camera::projection(viewport.w / viewport.h));
    }
}

// 一帧的全部工作（桌面 while 循环 / Web emscripten_set_main_loop；跨帧状态全在 app_state 全局里）。
static void renderFrame()
{
    const float currentFrame = static_cast<float>(glfwGetTime());
    float       deltaTime    = currentFrame - g_lastFrame;
    g_lastFrame = currentFrame;
    if (deltaTime > 0.1f) deltaTime = 0.1f;   // 断点/切窗口回来时不要跳一大步

    // 跃迁演示按真实时间推进（在事件处理之前，点击触发的跃迁下一帧才走到这里）。
    app::updateExcitation(glfwGetTime());

    glfwPollEvents();
    glfwGetWindowSize(g_app.window, &g_winW, &g_winH);
    if (g_winW <= 0 || g_winH <= 0) return;   // 最小化时窗口尺寸可能是 0

    if (g_ui.autoRotate) g_autoAngle += g_ui.rotateSpeed * deltaTime;
    g_spinMatrix = glm::mat4(1.0f);
    if (g_autoAngle != 0.0f)
        g_spinMatrix = glm::rotate(glm::mat4(1.0f), g_autoAngle, glm::vec3(0.0f, 1.0f, 0.0f));

    // ---------- ImGui：画面板 ----------
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    app::Rect viewport{};
    bool hasViewport = false;
    if (g_workbenchMode)
    {
        hasViewport = ui::drawWorkspaceHost(&viewport, &render::cloudStats(), g_startWithSplash);
        g_startWithSplash = false;   // 只在启动首帧请求打开 Splash（host 自己保持打开态）
    }
    else
    {
        ui::drawLegacyPanels(render::cloudStats());
    }

    // 场景同步：逐帧调用，参数没变就立刻返回。
    if (g_cloud.visible) render::syncCloud();
    if (g_atom.atomModelActive()) render::syncAtomScene();
    if (ionicActive()) render::syncIonicScene();

    // ---------- 相机（必须在面板之后：面板可能刚加载新分子改了半径）----------
    camera::update();
    const glm::mat4 view       = camera::view();
    const glm::mat4 projection = camera::projection();

    // 分子被隐藏时标签也不能留。
    if (!scene::moleculeHidden())
    {
        if (!g_workbenchMode)
            ui::drawAtomLabels(view, projection);
        else if (hasViewport && viewport.w > 0.0f && viewport.h > 0.0f)
            ui::drawAtomLabelsInRect(viewport, view, camera::projection(viewport.w / viewport.h));
    }

    ImGui::Render();

    // ---------- 场景绘制 ----------
    if (!g_workbenchMode)
        render::drawScene(view, projection);
    else
        drawWorkbenchScene(viewport, hasViewport, view);

    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    glfwSwapBuffers(g_app.window);
}

// ==================== main ====================
int main(int argc, char** argv)
{
    // ---------- 命令行（--help / --version / --dump* 在这里就处理完并退出）----------
#ifdef __EMSCRIPTEN__
    (void)argc;
    (void)argv;
    const cli::Options opt;          // Web 没有命令行参数
    app::preloadDatabases();         // 元素 / 晶体 / 跃迁三个库
    g_workbenchMode = false;         // Web 冻结期维持旧界面（阶段 I 再切新工作台）
#else
    const cli::Options opt = cli::parse(argc, argv);
    if (opt.exitNow)
        return opt.exitCode;
    g_workbenchMode = !opt.legacyUi; // 默认新工作台；--legacy-ui 临时回退旧界面
#endif
    g_startWithSplash = g_workbenchMode && !opt.explicitFile;

    // ---------- 资源路径（当前目录 → exe 目录 → exe 上级目录）----------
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

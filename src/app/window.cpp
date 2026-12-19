// src/app/window.cpp
// 第 27 天：从 main.cpp 搬出的窗口与 ImGui 生命周期。
//
// 搬的是**原样**：错误文案、窗口标题、窗口提示（hint）都逐字保留，
// 所以 GLFW 初始化失败时终端看到的输出和昨天一模一样。
//
// 本文件只用 GLFW 的窗口/事件 API，不调用任何 gl* ——
// GLFW_INCLUDE_NONE 让 glfw3.h 不把 GL 头带进来，维持「app 层不碰 OpenGL」。

#define GLFW_INCLUDE_NONE
#include "app/window.h"

#include "app/app_state.h"
#include "app/scene.h"

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#ifdef __EMSCRIPTEN__
#  include <emscripten/html5.h>
#endif

#include <iostream>
#include <string>

namespace app
{

namespace
{

// GLFW 的 API 大多是「失败只返回 0/false」，不抛异常、不打日志。
// 不挂这个回调，出错时只能看到一句初始化失败，排查全靠猜。
void glfwErrorCallback(int code, const char* description)
{
    std::cerr << "[GLFW error " << code << "] " << description << std::endl;
}

#ifdef __EMSCRIPTEN__
// Emscripten 的 GLFW 不会自动跟随浏览器窗口 resize：canvas 的 CSS 被 100vw/100vh 拉伸了，
// 但绘图缓冲（canvas.width/height）和 GLFW 记录的窗口尺寸还是旧的，于是整个 UI 与 3D 画面
// 被浏览器按比例拉伸（放大时发糊、缩小时发小），HiDPI / 浏览器缩放下也会糊。
// window resize 时把 CSS 视口尺寸转给 glfwSetWindowSize：Emscripten 会按 devicePixelRatio
// 重设 canvas 后备缓冲、更新 GLFW 的 window/framebuffer 尺寸并触发 framebufferSizeCallback。
bool onWindowResize(int /*eventType*/, const EmscriptenUiEvent* event, void* userData)
{
    GLFWwindow* window = static_cast<GLFWwindow*>(userData);
    if (window != nullptr && event->windowInnerWidth > 0 && event->windowInnerHeight > 0)
        glfwSetWindowSize(window, event->windowInnerWidth, event->windowInnerHeight);
    return true;
}
#endif

} // namespace

GLFWwindow* createMainWindow(std::string* error)
{
    glfwSetErrorCallback(glfwErrorCallback);

    if (!glfwInit())
    {
        *error = "GLFW init failed!\n"
                 "       common causes:\n"
                 "       1. no display (SSH / plain TTY); DISPLAY is not set\n"
                 "       2. GLFW was built without the X11 / Wayland backend (see GLFW error code above)\n"
                 "       3. missing libGL / GPU driver";
        return nullptr;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_DEPTH_BITS, 24);
#ifdef __EMSCRIPTEN__
    // Web：让 Emscripten 的 GLFW 把 canvas 后备缓冲按 devicePixelRatio 放大（HiDPI / 浏览器缩放清晰），
    // 同时让 glfwGetWindowSize 保持 CSS 像素、glfwGetFramebufferSize 返回物理像素，
    // ImGui 后端才能按 DisplayFramebufferScale 正确渲染。
    // 桌面不设这个 hint：窗口尺寸本来就是逻辑像素，GLFW 自己处理 HiDPI。
    glfwWindowHint(GLFW_SCALE_TO_MONITOR, GLFW_TRUE);
#endif
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    // 标题第 15 天之后就没改过，已经和实际内容无关 —— 保留以免观感变化。
    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT,
                                          "Atomotheca - Molecular & Orbital Viewer",
                                          nullptr, nullptr);
    if (!window)
    {
        *error = "failed to create window!\n"
                 "       GLFW initialised, but no OpenGL 3.3 Core context is available.\n"
                 "       If 'GLX: Failed to create context' appears above, it is a driver / GLX problem:\n"
                 "         - VMs, remote desktops and GPU-less machines often cannot provide 3.3 Core\n"
                 "         - check with glxinfo -B: Renderer = llvmpipe or an outright error means software rendering\n"
                 "         - NVIDIA cards need the proprietary driver; nouveau usually stops before 3.3 Core";
        glfwTerminate();
        return nullptr;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);          // 垂直同步：不开会跑满 GPU，风扇狂转
#ifdef __EMSCRIPTEN__
    emscripten_set_resize_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, window, false,
                                   onWindowResize);
#endif
    return window;
}

void initImGui(GLFWwindow* window)
{
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;      // 不写 imgui.ini，省得在别人机器上留下一堆窗口位置

#ifdef __EMSCRIPTEN__
    // Web 上让 ImGui 用实际的窗口尺寸初始化；之后每帧 ImGui_ImplGlfw_NewFrame 都会按
    // glfwGetWindowSize / glfwGetFramebufferSize 更新 DisplaySize 与 DisplayFramebufferScale。
    int winW = static_cast<int>(SCR_WIDTH);
    int winH = static_cast<int>(SCR_HEIGHT);
    glfwGetWindowSize(window, &winW, &winH);
    if (winW > 0 && winH > 0)
        io.DisplaySize = ImVec2(static_cast<float>(winW), static_cast<float>(winH));
#endif

    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForOpenGL(window, true);
#ifdef __EMSCRIPTEN__
    ImGui_ImplOpenGL3_Init("#version 300 es");
#else
    ImGui_ImplOpenGL3_Init("#version 330");
#endif
}

void destroyWindow(GLFWwindow* window)
{
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
}

void preloadDatabases()
{
    std::string dbError;
    if (!scene::loadElementDatabase(&dbError))
        std::cerr << "[error] failed to load element database: " << dbError << std::endl;
    if (!scene::loadCrystalDatabase(&dbError))
        std::cerr << "[error] failed to load crystal database: " << dbError << std::endl;
    if (!scene::loadTransitionDatabase(&dbError))
        std::cerr << "[error] failed to load transition database: " << dbError << std::endl;
}

} // namespace app

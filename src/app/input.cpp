// src/app/input.cpp
// 第 21 天：从 main.cpp 原样搬过来的 GLFW 回调 + 拾取。
//
// 这里只有「读事件、改全局状态」两件事，没有任何绘制代码。
// 唯一的例外是拾取：它需要当前的视图 / 投影矩阵，而那正是相机的输出，
// 所以它读 app/camera.h —— 仍然不碰 OpenGL。

#include "app/input.h"

#include "app/app_state.h"
#include "app/camera.h"
#include "app/scene.h"
#include "picking.h"

#ifndef __EMSCRIPTEN__
#  include "file_dialog.h"     // Ctrl+O 打开文件（拖拽之外的第二入口）
#endif

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <string>

namespace {

bool imguiWantsMouse()
{
    ImGuiContext* ctx = ImGui::GetCurrentContext();
    return ctx != nullptr && ImGui::GetIO().WantCaptureMouse;
}

bool imguiWantsKeyboard()
{
    ImGuiContext* ctx = ImGui::GetCurrentContext();
    return ctx != nullptr && ImGui::GetIO().WantCaptureKeyboard;
}

// ==================== 拾取 ====================
// 屏幕坐标 → 射线 → 最近的原子球，结果写进 g_selected。
void doPick(float sx, float sy, bool additive)
{
    if (g_app.molecule.atoms.empty()) return;

    // 分子被隐藏时（只看轨道形状 / 电子云）不参与拾取。否则会出现
    // "点了空处却选中一个看不见的原子、右侧面板冒出原子信息"的怪状态。
    if (scene::moleculeHidden()) return;

    // 用「此刻」的球坐标算视图矩阵：拖拽刚转完就点，不能拿上一帧的相机。
    const glm::mat4 view       = camera::viewAt(camera::position());
    const glm::mat4 projection = camera::projection();

    picking::Ray ray = picking::makeRay(
        sx, sy,
        static_cast<float>(g_winW), static_cast<float>(g_winH),
        view, projection);

    int   hitIndex = -1;
    float nearestT = 1e30f;

    for (int i = 0; i < static_cast<int>(g_app.molecule.atoms.size()); ++i)
    {
        const Atom& atom = g_app.molecule.atoms[i];
        const float t = picking::raySphere(ray, scene::atomWorldPos(atom),
                                           scene::displayRadius(atom));
        if (t > 0.0f && t < nearestT)
        {
            nearestT = t;
            hitIndex = i;
        }
    }

    if (hitIndex < 0)
    {
        if (!additive) g_selected.clear();
        return;
    }

    if (!additive)
    {
        g_selected.clear();
        g_selected.push_back(hitIndex);
    }
    else
    {
        auto it = std::find(g_selected.begin(), g_selected.end(), hitIndex);
        if (it != g_selected.end())
        {
            g_selected.erase(it);
        }
        else
        {
            if (g_selected.size() >= MAX_SELECTION)
                g_selected.erase(g_selected.begin());
            g_selected.push_back(hitIndex);
        }
    }
}

// ==================== 回调 ====================
void mouse_callback(GLFWwindow* window, double xpos, double ypos)
{
    g_mouseX = static_cast<float>(xpos);
    g_mouseY = static_cast<float>(ypos);

    if (g_firstMouse)
    {
        g_lastX = g_mouseX;
        g_lastY = g_mouseY;
        g_firstMouse = false;
        return;
    }

    float xoffset = g_mouseX - g_lastX;
    float yoffset = g_lastY - g_mouseY;
    g_lastX = g_mouseX;
    g_lastY = g_mouseY;

    if (imguiWantsMouse()) return;
    if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) != GLFW_PRESS) return;

    xoffset *= SENSITIVITY;
    yoffset *= SENSITIVITY;

    g_yaw   += xoffset;
    g_pitch += yoffset;

    if (g_pitch >  PITCH_LIMIT) g_pitch =  PITCH_LIMIT;
    if (g_pitch < -PITCH_LIMIT) g_pitch = -PITCH_LIMIT;
}

void mouse_button_callback(GLFWwindow* /*window*/, int button, int action, int mods)
{
    if (button != GLFW_MOUSE_BUTTON_LEFT) return;
    if (imguiWantsMouse()) return;

    if (action == GLFW_PRESS)
    {
        g_leftPressed = true;
        g_pressX = g_mouseX;
        g_pressY = g_mouseY;
    }
    else if (action == GLFW_RELEASE && g_leftPressed)
    {
        g_leftPressed = false;

        // 拖拽超过阈值就算「转视角」，不算「点选」——
        // 否则每次转动视角都会顺便选中鼠标松开处的原子。
        const float dx = g_mouseX - g_pressX;
        const float dy = g_mouseY - g_pressY;

        if (dx * dx + dy * dy <= CLICK_THRESHOLD * CLICK_THRESHOLD)
            doPick(g_mouseX, g_mouseY, (mods & GLFW_MOD_SHIFT) != 0);
    }
}

void scroll_callback(GLFWwindow* /*window*/, double /*xoffset*/, double yoffset)
{
    if (imguiWantsMouse()) return;

    const float factor = 1.0f - static_cast<float>(yoffset) * 0.12f;
    g_radius *= factor;

    if (g_radius < g_radiusMin) g_radius = g_radiusMin;
    if (g_radius > g_radiusMax) g_radius = g_radiusMax;
}

void key_callback(GLFWwindow* window, int key, int /*scancode*/, int action, int mods)
{
    if (action != GLFW_PRESS) return;

#ifndef __EMSCRIPTEN__
    // Ctrl+O：打开文件。
    // 这一条要放在 ImGui 焦点判断【之前】——否则刚点过面板、
    // ImGui 还握着键盘焦点时，快捷键就按不出来了。
    if (key == GLFW_KEY_O && (mods & GLFW_MOD_CONTROL))
    {
        const std::string picked = filedialog::openMoleculeDialog("Open molecule file");
        if (!picked.empty())
            scene::loadMoleculeFile(picked);
        else if (!filedialog::lastError().empty())
            scene::setStatus(filedialog::lastError(), true);
        return;
    }
#else
    (void)mods;   // Web 构建下不会用到
#endif

    if (imguiWantsKeyboard()) return;

    if (key == GLFW_KEY_SPACE)
    {
        g_ui.renderMode = (g_ui.renderMode == 0) ? 1 : 0;
    }
    else if (key == GLFW_KEY_TAB)
    {
        g_ui.showPanel = !g_ui.showPanel;
    }
    else if (key == GLFW_KEY_P)
    {
        // 第 16 天：周期表是独立窗口，单独一个开关，不和 Tab 绑在一起
        g_periodic.visible = !g_periodic.visible;
    }
    else if (key == GLFW_KEY_L)
    {
        // 第 17 天：能级图同样独立开关
        g_energy.visible = !g_energy.visible;
    }
    else if (key == GLFW_KEY_O)
    {
        // 第 18 天：3D 轨道形状。Ctrl+O 是打开文件，在上面已经 return 了，
        // 所以这里只可能是单独按 O。
        g_orbital.visible = !g_orbital.visible;
    }
    else if (key == GLFW_KEY_C)
    {
        // 第 20 天：电子云。和 O 并列，可以同时开（云 + 外壳一起看）
        g_cloud.visible = !g_cloud.visible;
    }
    else if (key == GLFW_KEY_V)
    {
        // 第 23 天：2D 玻尔视图 ↔ 3D。只改枚举，不动相机、不动网格。
        g_atom.view = (g_atom.view == app::ViewMode::Atom2D)
                          ? app::ViewMode::Atom3D
                          : app::ViewMode::Atom2D;
    }
    else if (key == GLFW_KEY_A)
    {
        // 第 24 天：3D 玻尔模型总开关。
        // 打开时顺手切到 3D —— 否则在 2D 视图里按 A 什么都不会发生，
        // 用户只会以为按键坏了。关掉时不切视图：关掉一个东西不该把你带走。
        // 第 25 天起「打开 A」还要把晶体让位，所以走 app_state 里的统一入口。
        setAtomModelVisible(!g_atom.showAtom3D);
    }
    else if (key == GLFW_KEY_I)
    {
        // 第 25 天：离子晶体。和 A 互斥（同一个入口里处理）。
        // 数据没加载成功时按了也不动：否则会出现「面板亮着、画面什么都没有」。
        if (!g_crystals.empty())
            setIonicVisible(!g_ionic.visible);
    }
    else if (key == GLFW_KEY_N)
    {
        // 第 24 天：只关核子，留下壳层 —— 数电子时核很碍事
        g_atom.showNucleus = !g_atom.showNucleus;
    }
    else if (key == GLFW_KEY_E)
    {
        // 第 24 天：壳层球面 + 层上的电子一起开关（电子的位置就是壳层的位置）
        g_atom.showShells = !g_atom.showShells;
    }
    else if (key == GLFW_KEY_EQUAL || key == GLFW_KEY_KP_ADD)
    {
        // 第 23 天：电荷 +1。'=' 键不按 Shift 也认 —— 键盘上它就是 + 那个键，
        // 要求用户按住 Shift 才能加电荷属于故意刁难。
        g_atom.addCharge(+1);
    }
    else if (key == GLFW_KEY_MINUS || key == GLFW_KEY_KP_SUBTRACT)
    {
        g_atom.addCharge(-1);
    }
    else if (key == GLFW_KEY_ESCAPE)
    {
        if (!g_selected.empty())
            g_selected.clear();
#ifndef __EMSCRIPTEN__
        else
            glfwSetWindowShouldClose(window, true);
#endif
        // Web 上 Esc 不关页面（浏览器里没有"关窗口"这回事）
    }
}

// GLFW 会把拖进来的文件以 UTF-8 绝对路径传进来；可能一次拖多个
void drop_callback(GLFWwindow* /*window*/, int count, const char** paths)
{
    if (count <= 0 || paths == nullptr)
        return;

    bool tried = false;

    for (int i = 0; i < count; ++i)
    {
        if (paths[i] == nullptr) continue;

        const std::string path = paths[i];
        if (!scene::hasMoleculeExtension(path)) continue;

        tried = true;
        if (scene::loadMoleculeFile(path))
            return;                       // 成功一个就够了
    }

    // 如果是"解析失败"，loadMoleculeFile 已经写过具体原因，不要覆盖
    if (!tried)
        scene::setStatus("Dropped file is not .mol / .pdb", true);
}

}   // namespace

namespace input {

void attach(GLFWwindow* window)
{
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetKeyCallback(window, key_callback);

#ifndef __EMSCRIPTEN__
    // 拖拽文件进窗口即加载（Emscripten 的 GLFW 移植没有实现 drop，仅桌面版注册）
    glfwSetDropCallback(window, drop_callback);
#endif
}

}   // namespace input

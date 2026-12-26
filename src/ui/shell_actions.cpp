// src/ui/shell_actions.cpp
// 阶段 E（D45）：命令动作 → 全局状态副作用。
//
// 分层：ui 层，可以读 app_state / scene，可以调 app 的加载函数；
// 不直接碰 OpenGL（渲染由 render 层按状态现算）。

#include "ui/shell_actions.h"

#include "app/app_state.h"
#include "app/scene.h"
#include "orbital/cloud.h"
#include "orbital/shape.h"
#include "path_utils.h"

#ifndef __EMSCRIPTEN__
#  include "file_dialog.h"
#endif

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace ui::shell_actions
{
using app::ActionKind;

namespace
{

// 旧面板的临时注册表（D47 换成 PanelId 枚举 + PanelSpec 表）。
// 只包含 D45 真正画得出来的窗口：Control Panel（含轨道 / 电子云控制段）、
// Periodic Table、Energy Levels、Molecules。atom2d 是视图不是面板，不在这里。
bool* visibilityOf(const std::string& id)
{
    if (id == "control")   return &g_ui.showPanel;
    if (id == "periodic")  return &g_periodic.visible;
    if (id == "levels")    return &g_energy.visible;
    if (id == "molecules") return &g_molecules.visible;
    return nullptr;
}

std::vector<std::string>& order()
{
    return g_shell.panelOrder;
}

void pushOpened(const std::string& id)
{
    std::vector<std::string>& ord = order();
    ord.erase(std::remove(ord.begin(), ord.end(), id), ord.end());
    ord.push_back(id);
}

void eraseId(const std::string& id)
{
    std::vector<std::string>& ord = order();
    ord.erase(std::remove(ord.begin(), ord.end(), id), ord.end());
}

}   // namespace

void syncPanelOrder()
{
    std::vector<std::string>& ord = order();
    ord.erase(std::remove_if(ord.begin(), ord.end(),
                             [](const std::string& id)
                             {
                                 const bool* vis = visibilityOf(id);
                                 return vis == nullptr || !*vis;
                             }),
              ord.end());
}

void notifyPanelOpened(const std::string& id)
{
    if (visibilityOf(id) == nullptr)
        return;
    syncPanelOrder();
    pushOpened(id);
}

void notifyPanelClosed(const std::string& id)
{
    eraseId(id);
}

void openPanel(const std::string& id)
{
    bool* vis = visibilityOf(id);
    if (vis == nullptr)
        return;
    *vis = true;
    syncPanelOrder();
    pushOpened(id);
}

void togglePanel(const std::string& id)
{
    bool* vis = visibilityOf(id);
    if (vis == nullptr)
        return;
    syncPanelOrder();
    if (*vis)
    {
        *vis = false;
        eraseId(id);
    }
    else
    {
        *vis = true;
        pushOpened(id);
    }
}

bool anyPanelOpen()
{
    syncPanelOrder();
    return !order().empty();
}

void closeTopPanel()
{
    syncPanelOrder();
    if (order().empty())
        return;
    const std::string id = order().back();
    order().pop_back();
    if (bool* vis = visibilityOf(id))
        *vis = false;
}

void closeOtherPanels()
{
    syncPanelOrder();
    if (order().size() <= 1)
        return;
    const std::string keep = order().back();
    for (const std::string& id : order())
        if (id != keep)
            if (bool* vis = visibilityOf(id))
                *vis = false;
    order().clear();
    order().push_back(keep);
}

bool applyCommandAction(const app::CommandAction& action, app::Mode& nextMode,
                        std::string& message)
{
    message.clear();

    switch (action.kind)
    {
    case ActionKind::None:
        return true;

    case ActionKind::OpenFile:
    {
        const std::string path = pathutil::resolveResource(action.sarg);
        if (path.empty())
        {
            message = "E: file not found: " + action.sarg;
            return false;
        }
        if (!scene::loadMoleculeFile(path))
        {
            message = "E: cannot load: " + scene::baseName(action.sarg);
            return false;
        }
        // 加载成功时 scene::loadMoleculeFile 已写入 "Loaded ..." 消息，不要覆盖
        message.clear();
        nextMode = app::Mode::Normal;
        return true;
    }

    case ActionKind::OpenDialog:
    {
#ifndef __EMSCRIPTEN__
        const std::string picked = filedialog::openMoleculeDialog("Open molecule file");
        if (picked.empty())
        {
            if (!filedialog::lastError().empty())
            {
                message = "E: " + filedialog::lastError();
                return false;
            }
            return true;   // 取消对话框：无操作，按成功返回原模式
        }
        if (!scene::loadMoleculeFile(picked))
        {
            message = "E: cannot load: " + scene::baseName(picked);
            return false;
        }
        message.clear();
        nextMode = app::Mode::Normal;
        return true;
#else
        message = "E: file dialog is not available in the Web build";
        return false;
#endif
    }

    case ActionKind::Reload:
    {
        if (g_app.filePath.empty())
        {
            message = "E: no file to reload";
            return false;
        }
        if (!scene::loadMoleculeFile(g_app.filePath))
        {
            message = "E: cannot reload " + scene::baseName(g_app.filePath);
            return false;
        }
        message.clear();
        nextMode = app::Mode::Normal;
        return true;
    }

    case ActionKind::GoStartup:
        nextMode = app::Mode::Startup;
        return true;

    case ActionKind::Quit:
#ifndef __EMSCRIPTEN__
        if (g_app.window != nullptr)
            glfwSetWindowShouldClose(g_app.window, true);
#endif
        return true;

    case ActionKind::OpenPanel:
    {
        std::string id = action.sarg;
        // D47 之前 orbital / cloud 的控制项仍住在 Control Panel 里
        if (id == "orbital" || id == "cloud")
            id = "control";
        if (id == "levels" && action.iarg > 0)
            g_atom.select(action.iarg);
        if (visibilityOf(id) == nullptr)
        {
            message = "E: unknown panel: " + action.sarg;
            return false;
        }
        openPanel(id);
        nextMode = app::Mode::Normal;
        return true;
    }

    case ActionKind::CloseTop:
        closeTopPanel();
        return true;

    case ActionKind::CloseOthers:
        closeOtherPanels();
        return true;

    case ActionKind::ShowSwitcher:
        message = "E: Panels & Views switcher is available from day 47";
        return false;

    case ActionKind::SetCharge:
    {
        if (action.sarg == "reset")
            g_atom.charge = 0;
        else
            g_atom.addCharge(action.iarg);

        const chemistry::ElementMeta* el = g_elements.findByZ(g_atom.z);
        const std::string sym = el != nullptr ? el->symbol : std::string("?");
        char buf[96];
        if (g_atom.charge == 0)
            std::snprintf(buf, sizeof(buf), "%s  neutral  (%d p, %d e-)",
                          sym.c_str(), g_atom.z, g_atom.electronCount());
        else
            std::snprintf(buf, sizeof(buf), "%s  charge %+d  (%d p, %d e-)",
                          sym.c_str(), g_atom.charge, g_atom.z, g_atom.electronCount());
        message = buf;
        nextMode = app::Mode::Normal;
        return true;
    }

    case ActionKind::SelectElement:
    {
        const chemistry::ElementMeta* el = g_elements.findByZ(action.iarg);
        if (el == nullptr)
        {
            message = "E: unknown element: Z=" + std::to_string(action.iarg);
            return false;
        }
        g_atom.select(action.iarg);
        if (message.empty())
            message = el->symbol + "  (Z=" + std::to_string(el->Z) + ")";
        nextMode = app::Mode::Normal;
        return true;
    }

    case ActionKind::SetView:
        g_atom.view = (action.sarg == "2d") ? app::ViewMode::Atom2D : app::ViewMode::Atom3D;
        message = std::string("View: ") + (action.sarg == "2d" ? "2D" : "3D");
        nextMode = app::Mode::Normal;
        return true;

    case ActionKind::SetModel:
        g_ui.renderMode = (action.iarg == 0) ? 0 : 1;
        message = std::string("Model: ") + (g_ui.renderMode == 0 ? "ball-and-stick" : "space-filling");
        nextMode = app::Mode::Normal;
        return true;

    case ActionKind::SetLabels:
        if (action.sarg == "all")
        {
            g_ui.showSelectedLabels = true;
            g_ui.showAllLabels = true;
        }
        else if (action.sarg == "selected")
        {
            g_ui.showSelectedLabels = true;
            g_ui.showAllLabels = false;
        }
        else
        {
            g_ui.showSelectedLabels = false;
            g_ui.showAllLabels = false;
        }
        message = "Labels: " + action.sarg;
        nextMode = app::Mode::Normal;
        return true;

    case ActionKind::SetRotate:
        if (action.iarg < 0)
            g_ui.autoRotate = !g_ui.autoRotate;
        else
            g_ui.autoRotate = (action.iarg != 0);
        message = std::string("Auto rotate: ") + (g_ui.autoRotate ? "on" : "off");
        nextMode = app::Mode::Normal;
        return true;

    case ActionKind::SetOrbital:
    {
        if (action.iarg < 0 || action.iarg >= orbital::SHAPE_COUNT)
        {
            message = "E: invalid orbital shape id";
            return false;
        }
        g_orbital.kind = static_cast<orbital::ShapeKind>(action.iarg);
        g_orbital.visible = true;
        message = "Orbital: " + action.sarg;
        nextMode = app::Mode::Normal;
        return true;
    }

    case ActionKind::SetCloud:
    {
        if (action.iarg > 0)
        {
            orbital::ShapeKind kind = orbital::ShapeKind::S;
            if (!orbital::parseShapeKind(action.sarg, &kind))
            {
                message = "E: invalid orbital: " + action.sarg;
                return false;
            }
            g_cloud.n = action.iarg;
            g_cloud.angular = kind;
        }
        g_cloud.visible = true;
        message = "Cloud: " + orbital::cloudLabel(g_cloud.n, g_cloud.angular);
        nextMode = app::Mode::Normal;
        return true;
    }

    case ActionKind::SetCrystal:
    {
        const std::vector<data::Crystal>& list = g_crystals.crystals();
        if (list.empty())
        {
            message = "E: crystal database is not loaded";
            return false;
        }

        int index = -1;
        if (action.sarg.empty())
        {
            index = std::clamp(g_ionic.crystalIndex, 0, static_cast<int>(list.size()) - 1);
        }
        else
        {
            const data::Crystal* found = g_crystals.find(action.sarg);
            for (std::size_t i = 0; i < list.size(); ++i)
                if (&list[i] == found)
                    index = static_cast<int>(i);
            if (index < 0)
            {
                message = "E: unknown crystal: " + action.sarg;
                return false;
            }
        }

        g_ionic.crystalIndex = index;
        setIonicVisible(true);
        message = "Crystal: " + list[static_cast<std::size_t>(index)].name;
        nextMode = app::Mode::Normal;
        return true;
    }

    case ActionKind::SetOption:
    case ActionKind::Output:
    default:
        message = "E: action is not available yet";
        return false;
    }
}

}   // namespace ui::shell_actions

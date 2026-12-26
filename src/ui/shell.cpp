// src/ui/shell.cpp
// 阶段 E（D43–D45）：Shell 骨架 / 启动页接线 / 底部两行 / Command 模式与快捷路由。
//
// 画面固定三件套：
//   启动页（Startup）：~ 列 + ATOMOTHECA 标题 + 5 项菜单 + 底部键位提示；
//   3D 视口（Normal / Command / Edit）：占满窗口；
//   底部两行：32 px 状态栏 + 30 px 命令行（短消息优先 / Command 输入框 / 提示）。
//
// D45 的职责划分：
//   - 命令解析与命令表在 app/command.*（纯逻辑，可单测）；
//   - 命令动作的副作用（开文件 / 开面板 / 改电荷）在 ui/shell_actions.*；
//   - Command 输入缓冲 / 历史 / 补全在 ui/command_line.*；
//   - 本文件只负责：模式切换、Esc 优先级执行（app::decideEsc）、旧快捷键路由、
//     启动页菜单 → 命令映射、底部两行与面板绘制。
//
// 键盘路由：Normal / Command / Startup 下由 Shell 把 io.WantCaptureKeyboard 置真，
// 这样冻结的 app/input.cpp 里旧快捷键与「Esc 关窗」不会重复生效（Ctrl+O 仍在
// input.cpp 的 capture 判断之前处理）。字母 / 回车 / Tab / 历史等全部靠 ImGui 键事件。

#include "ui/shell.h"

#include "app/app_state.h"
#include "app/command.h"
#include "app/mode.h"
#include "app/scene.h"
#include "ui/atom_view_2d.h"
#include "ui/command_line.h"
#include "ui/control_panel.h"
#include "ui/energy_diagram.h"
#include "ui/molecules_panel.h"
#include "ui/periodic_table.h"
#include "ui/shell_actions.h"
#include "ui/startup.h"
#include "ui/theme.h"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <imgui.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <string>

namespace ui
{
namespace
{

const char* modeLabel(app::Mode mode)
{
    switch (mode)
    {
    case app::Mode::Startup: return "STARTUP";
    case app::Mode::Command: return "COMMAND";
    case app::Mode::Edit:    return "EDIT";
    case app::Mode::Normal:
    default:                 return "NORMAL";
    }
}

ImU32 modeBlockColor(app::Mode mode)
{
    switch (mode)
    {
    case app::Mode::Startup: return theme::kModeStartup;
    case app::Mode::Command: return theme::kModeCommand;
    case app::Mode::Edit:    return theme::kModeEdit;
    case app::Mode::Normal:
    default:                 return theme::kModeNormal;
    }
}

// 上下文：文件名 | 原子数 | 键数（只读 g_app，不复制字段）。
std::string contextText()
{
    const char* name = g_app.fileName.empty() ? "untitled" : g_app.fileName.c_str();
    char buf[192];
    std::snprintf(buf, sizeof(buf), "%s  |  %zu atoms  |  %zu bonds",
                  name,
                  g_app.molecule.atoms.size(),
                  g_app.molecule.bonds.size());
    return std::string(buf);
}

// 右侧：3D/2D | 缩放百分比 | 1,1 占位（缩放 = 相机距离相对刚加载时的贴合距离）。
std::string rightText(float width)
{
    const char* view = (g_atom.view == app::ViewMode::Atom2D) ? "2D" : "3D";

    float zoomPct = 100.0f;
    if (g_app.molR > 1e-6f && g_radius > 1e-6f)
    {
        const float kDegToRad = 0.0174532925f;
        const float base = g_app.molR / std::tan(FOV_DEG * 0.5f * kDegToRad) * 1.55f;
        zoomPct = base / g_radius * 100.0f;
    }

    char buf[64];
    if (width < 560.0f)
        std::snprintf(buf, sizeof(buf), "%s", view);
    else
        std::snprintf(buf, sizeof(buf), "%s  %d%%  1,1", view,
                      static_cast<int>(std::lround(zoomPct)));
    return std::string(buf);
}

// 把一段 ASCII 文本裁到 maxWidth 内，末尾用 "..." 表示还有内容。
std::string fitText(const std::string& text, float maxWidth)
{
    if (maxWidth <= 0.0f)
        return std::string();
    if (ImGui::CalcTextSize(text.c_str()).x <= maxWidth)
        return text;

    const std::string suffix = "...";
    const float suffixW = ImGui::CalcTextSize(suffix.c_str()).x;
    if (suffixW >= maxWidth)
        return std::string();

    std::string out = text;
    while (!out.empty() &&
           ImGui::CalcTextSize((out + suffix).c_str()).x > maxWidth)
        out.pop_back();
    return out + suffix;
}

bool statusActive()
{
    return !g_app.statusMsg.empty() && glfwGetTime() < g_app.statusTime;
}

void clearStatus()
{
    g_app.statusMsg.clear();
    g_app.statusTime = 0.0;
}

void drawStatusBar(ImDrawList* dl, float width, float height, float textH, app::Mode mode)
{
    const float y0 = height - theme::kStatusBarH - theme::kCommandLineH;
    const float y1 = height - theme::kCommandLineH;

    dl->AddRectFilled(ImVec2(0.0f, y0), ImVec2(width, y1), theme::kStatusBg);
    dl->AddLine(ImVec2(0.0f, y0), ImVec2(width, y0), theme::kBorder, 1.0f);

    // 模式块：左端固定一块，宽度按窗口略缩（窄屏不挤占上下文）
    const float blockW = std::clamp(width * 0.18f, 96.0f, 124.0f);
    char label[32];
    std::snprintf(label, sizeof(label), "-- %s --", modeLabel(mode));
    theme::drawModeBlock(dl, ImVec2(0.0f, y0), ImVec2(blockW, y1),
                         modeBlockColor(mode), label);

    // 启动页 / 从启动页进入 Command 时没有分子可报：显示 Atomotheca 与占位坐标
    const bool startupLike = (mode == app::Mode::Startup) ||
                             (mode == app::Mode::Command &&
                              g_shell.commandReturn == app::Mode::Startup);
    const std::string right = startupLike ? std::string("0,0 All") : rightText(width);
    const std::string context = startupLike ? std::string("Atomotheca") : contextText();

    const float rightW = ImGui::CalcTextSize(right.c_str()).x;
    const float rightPad = 14.0f;
    const float rightX = std::max(blockW + 8.0f, width - rightPad - rightW);

    const float ctxX = blockW + 14.0f;
    const float ctxMaxW = rightX - ctxX - 12.0f;
    const std::string ctx = fitText(context, ctxMaxW);

    const float ty = y0 + (theme::kStatusBarH - textH) * 0.5f;
    if (!ctx.empty())
        dl->AddText(ImVec2(ctxX, ty), theme::kSubText, ctx.c_str());
    dl->AddText(ImVec2(rightX, ty), theme::kWeakText, right.c_str());
}

// 命令行行：状态消息优先；Command 模式画输入框 + 补全；其余画提示。
void drawCommandRow(ImDrawList* dl, float width, float height, float textH,
                    app::Mode mode, const CommandLineState& st)
{
    const float y0 = height - theme::kCommandLineH;

    dl->AddRectFilled(ImVec2(0.0f, y0), ImVec2(width, height), theme::kCommandBg);
    dl->AddLine(ImVec2(0.0f, y0), ImVec2(width, y0), theme::kDivider, 1.0f);

    const float ty = y0 + (theme::kCommandLineH - textH) * 0.5f;

    if (statusActive())
    {
        const std::string msg = fitText(g_app.statusMsg, width - 2.0f * theme::kPadX);
        dl->AddText(ImVec2(theme::kPadX, ty),
                    g_app.statusIsError ? theme::kErrorRed : theme::kSuccessGreen,
                    msg.c_str());
        return;
    }

    if (mode == app::Mode::Startup)
    {
        dl->AddText(ImVec2(theme::kPadX, ty), theme::kWeakText,
                    ": Type a command and press Enter");
        return;
    }

    if (mode == app::Mode::Command)
    {
        drawCommandInput(dl, width, height, textH, st);
        return;
    }

    // Normal 提示行：窄窗口（640 档）只留最短提示
    const char* hint = (width < 700.0f)
        ? ": commands  |  Esc panels"
        : ": for commands  |  Esc for panels  |  h j k l rotate  |  Space model";
    dl->AddText(ImVec2(theme::kPadX, ty), theme::kWeakText, hint);
}

// 执行一行命令并按结果改状态 / 写消息。returnMode 是「命令结束后回哪」：
// Command 用 commandReturn，启动页菜单用 Startup。
// 失败时只写红色错误、不改模式（Command 留在 Command，Startup 留在 Startup）。
void executeCommandLine(const std::string& line, app::Mode returnMode)
{
    const app::CommandResult result = app::CommandRegistry::execute(line);
    if (!result.ok)
    {
        scene::setStatus(result.message, true);
        return;
    }

    app::Mode nextMode = returnMode;
    std::string actionMessage;
    if (result.action.kind != app::ActionKind::None)
    {
        if (!shell_actions::applyCommandAction(result.action, nextMode, actionMessage))
        {
            scene::setStatus(actionMessage, true);
            return;
        }
    }

    if (!actionMessage.empty())
        scene::setStatus(actionMessage, false);
    else if (!result.message.empty())
        scene::setStatus(result.message, false);

    g_shell.mode = nextMode;
}

// 启动页菜单动作 → 复用命令表（同一套动作与错误消息，不写两份）。
void applyStartupAction(StartupAction action)
{
    switch (action)
    {
    case StartupAction::PeriodicTable:
        executeCommandLine("table", app::Mode::Startup);
        break;
    case StartupAction::Molecules:
        executeCommandLine("molecules", app::Mode::Startup);
        break;
    case StartupAction::IonicCrystal:
        executeCommandLine("crystal", app::Mode::Startup);
        break;
    case StartupAction::Settings:
        executeCommandLine("settings", app::Mode::Startup);
        break;
    case StartupAction::Help:
        executeCommandLine("help", app::Mode::Startup);
        break;
    case StartupAction::Command:
        g_shell.commandReturn = app::Mode::Startup;
        g_shell.mode = app::Mode::Command;
        resetCommandLine(g_shell.commandLine);
        clearStatus();
        break;
    case StartupAction::None:
    default:
        break;
    }
}

// Normal 下的 Esc：按 decideEsc 的优先级执行（清选中 / 关最上层 / 开选择器占位）。
void handleEscNormal()
{
    app::EscContext ctx;
    ctx.mode = app::Mode::Normal;
    ctx.panelOpen = shell_actions::anyPanelOpen();
    ctx.hasSelection = !g_selected.empty();
    // completionOpen / overlayOpen 在 Normal 下恒为 false（Command / D46–D47 用）

    switch (app::decideEsc(ctx))
    {
    case app::EscAction::ClearSelection:
        g_selected.clear();
        break;
    case app::EscAction::ClosePanel:
        shell_actions::closeTopPanel();
        break;
    case app::EscAction::OpenSwitcher:
        // D47 接真正选择器；现在给一行提示，避免用户以为 Esc 失灵
        scene::setStatus("Panels & Views switcher is coming on day 47", false);
        break;
    case app::EscAction::None:
    default:
        break;
    }
}

// Normal / Edit 的键盘：接管旧 input.cpp 的按键路由（旧面板快捷键语义不变）。
void handleNormalKeys()
{
    ImGuiIO& io = ImGui::GetIO();
    io.WantCaptureKeyboard = true;   // 下一帧 input.cpp 不再处理旧快捷键 / Esc 关窗
    if (io.WantTextInput)
        return;                      // 面板里的文本输入框优先

    if (ImGui::IsKeyPressed(ImGuiKey_Escape, false))
    {
        handleEscNormal();
        return;
    }

    const bool withModifier = io.KeyCtrl || io.KeyAlt;
    if (!withModifier)
    {
        if (ImGui::IsKeyPressed(ImGuiKey_Semicolon, false))
        {
            g_shell.commandReturn = app::Mode::Normal;
            g_shell.mode = app::Mode::Command;
            resetCommandLine(g_shell.commandLine);
            clearStatus();
            return;
        }

        if (ImGui::IsKeyPressed(ImGuiKey_Space, false))
            g_ui.renderMode = (g_ui.renderMode == 0) ? 1 : 0;
        else if (ImGui::IsKeyPressed(ImGuiKey_Tab, false))
            shell_actions::togglePanel("control");
        else if (ImGui::IsKeyPressed(ImGuiKey_P, false))
            shell_actions::togglePanel("periodic");
        else if (ImGui::IsKeyPressed(ImGuiKey_L, false))
            shell_actions::togglePanel("levels");
        else if (ImGui::IsKeyPressed(ImGuiKey_O, false))
            g_orbital.visible = !g_orbital.visible;
        else if (ImGui::IsKeyPressed(ImGuiKey_C, false))
            g_cloud.visible = !g_cloud.visible;
        else if (ImGui::IsKeyPressed(ImGuiKey_V, false))
            g_atom.view = (g_atom.view == app::ViewMode::Atom2D)
                              ? app::ViewMode::Atom3D
                              : app::ViewMode::Atom2D;
        else if (ImGui::IsKeyPressed(ImGuiKey_A, false))
            setAtomModelVisible(!g_atom.showAtom3D);
        else if (ImGui::IsKeyPressed(ImGuiKey_I, false))
        {
            if (!g_crystals.empty())
                setIonicVisible(!g_ionic.visible);
        }
        else if (ImGui::IsKeyPressed(ImGuiKey_N, false))
            g_atom.showNucleus = !g_atom.showNucleus;
        else if (ImGui::IsKeyPressed(ImGuiKey_E, false))
            g_atom.showShells = !g_atom.showShells;
    }

    // + / - 不要求 Shift（键盘上就是 + 那个键；与旧 input.cpp 一致）
    if (ImGui::IsKeyPressed(ImGuiKey_Equal, false) ||
        ImGui::IsKeyPressed(ImGuiKey_KeypadAdd, false))
    {
        g_atom.addCharge(+1);
    }
    else if (ImGui::IsKeyPressed(ImGuiKey_Minus, false) ||
             ImGui::IsKeyPressed(ImGuiKey_KeypadSubtract, false))
    {
        g_atom.addCharge(-1);
    }
}

// Command 模式：输入处理 → 提交 / 取消。失败留在 Command 并显示红色消息。
void handleCommandMode()
{
    ImGuiIO& io = ImGui::GetIO();
    io.WantCaptureKeyboard = true;
    io.WantCaptureMouse = true;      // 输入命令时不拖相机 / 不拾取

    bool edited = false;
    const CommandLineEvent ev = handleCommandLineInput(g_shell.commandLine, &edited);
    if (edited && statusActive())
        clearStatus();               // 一开始改字就收起旧错误

    if (ev == CommandLineEvent::Cancel)
    {
        resetCommandLine(g_shell.commandLine);
        g_shell.mode = g_shell.commandReturn;
        clearStatus();
        return;
    }

    if (ev == CommandLineEvent::Submit)
    {
        const std::string line = g_shell.commandLine.buffer;
        bool empty = true;
        for (const char c : line)
        {
            if (!std::isspace(static_cast<unsigned char>(c)))
            {
                empty = false;
                break;
            }
        }

        if (!empty)
            pushCommandHistory(g_shell.commandLine, line);

        const app::Mode returnMode = g_shell.commandReturn;
        resetCommandLine(g_shell.commandLine);   // 提交后清空输入与补全，保留历史
        clearStatus();

        if (empty)
        {
            g_shell.mode = returnMode;
            return;
        }

        // 成功则 mode 被改到 nextMode；失败留在 Command 并写入红色 "E: ..." 消息
        executeCommandLine(line, returnMode);
    }
}

}   // namespace

void drawShell(const orbital::CloudStats& cloudStats)
{
    const ImGuiIO& io = ImGui::GetIO();
    const float W = io.DisplaySize.x;
    const float H = io.DisplaySize.y;
    if (W < 2.0f || H < 2.0f)
        return;

    // 唯一 Begin 的全屏无边框壳窗口：不吃输入（NoInputs），3D 视口仍占满整窗；
    // 底部两行与启动页画在前景 DrawList 上，永远压住面板窗口。
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(W, H), ImGuiCond_Always);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);

    ImGui::Begin("##atomotheca-shell", nullptr,
                 ImGuiWindowFlags_NoDecoration |
                 ImGuiWindowFlags_NoBackground |
                 ImGuiWindowFlags_NoMove |
                 ImGuiWindowFlags_NoSavedSettings |
                 ImGuiWindowFlags_NoFocusOnAppearing |
                 ImGuiWindowFlags_NoBringToFrontOnFocus |
                 ImGuiWindowFlags_NoInputs);

    ImDrawList* dl = ImGui::GetForegroundDrawList();
    if (dl != nullptr)
    {
        const float textH = ImGui::GetTextLineHeight();

        // ---------- 模式输入路由 ----------
        if (g_shell.mode == app::Mode::Startup)
        {
            const StartupAction action = drawStartup(dl, W, H, g_shell.startupIndex);
            if (action != StartupAction::None)
                applyStartupAction(action);
        }
        else if (g_shell.mode == app::Mode::Command)
        {
            handleCommandMode();
        }
        else
        {
            handleNormalKeys();   // Normal（Edit 尚未开放，沿用同一路由）
        }

        // ---------- 底部两行（始终前景）----------
        drawStatusBar(dl, W, H, textH, g_shell.mode);
        drawCommandRow(dl, W, H, textH, g_shell.mode, g_shell.commandLine);
    }

    ImGui::End();
    ImGui::PopStyleVar(3);

    // ---------- 旧面板窗口（D47 统一套壳；Startup 期间不画）----------
    if (g_shell.mode != app::Mode::Startup)
    {
        if (g_ui.showPanel)
            drawControlPanel(cloudStats);

        if (g_periodic.visible)
            drawPeriodicTable(g_elements, g_configEngine, g_atom, g_periodic);

        if (g_energy.visible && !g_elements.empty())
        {
            if (const chemistry::ElementMeta* current = g_elements.findByZ(g_atom.z))
                drawEnergyDiagram(g_elements, g_configEngine, current->Z,
                                  g_atom.charge, g_energy);
        }

        if (g_atom.view == app::ViewMode::Atom2D)
            drawAtomView2D(g_elements, g_atom);

        drawMoleculesPanel(g_molecules);

        // 用户点了旧窗口的 × 后把顺序表清干净（:close / Esc 下次用）
        shell_actions::syncPanelOrder();
    }
}

}   // namespace ui

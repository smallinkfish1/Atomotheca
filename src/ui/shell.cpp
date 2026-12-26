// src/ui/shell.cpp
// 阶段 E（D43）：Shell 骨架；D44：启动页与 Startup 模式接入。
//
// 画面固定三件套：
//   启动页（Startup）：~ 列 + ATOMOTHECA 标题 + 5 项菜单 + 底部键位提示；
//   3D 视口（Normal / Command / Edit）：占满窗口；
//   底部两行：32 px 状态栏（模式块 | 上下文 | 3D/2D · 缩放% · 1,1）+
//            30 px 命令行（Normal 提示 / Command `:` 提示 / 结果消息）。
//
// 为什么底部两行从 D44 起改用前景 DrawList：
//   旧面板与 Molecules 现在是独立 ImGui 窗口（会脱离 Shell 自己浮动），
//   状态栏 / 命令行必须永远压在所有窗口之上，不能被拖下来的面板盖住。
//   前景 DrawList 天然最后渲染，又不用给每个面板改 Begin/End。
//
// D44 的临时接线：
//   - 启动页菜单可直接打开周期表（旧窗口，D47 统一套壳）与新的 Molecules 面板；
//   - Ionic crystals 切 NaCl 视图；Settings / Help 先给状态提示（D48 完成）；
//   - Command 只做到「进得去、Esc 回得来」；输入框 / 解析 / 补全 / 历史属 D45–D46。

#include "ui/shell.h"

#include "app/app_state.h"
#include "app/scene.h"
#include "ui/molecules_panel.h"
#include "ui/periodic_table.h"
#include "ui/startup.h"
#include "ui/theme.h"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace ui
{
namespace
{

const char* modeLabel(ShellMode mode)
{
    switch (mode)
    {
    case ShellMode::Startup: return "STARTUP";
    case ShellMode::Command: return "COMMAND";
    case ShellMode::Edit:    return "EDIT";
    case ShellMode::Normal:
    default:                 return "NORMAL";
    }
}

ImU32 modeBlockColor(ShellMode mode)
{
    switch (mode)
    {
    case ShellMode::Startup: return theme::kModeStartup;
    case ShellMode::Command: return theme::kModeCommand;
    case ShellMode::Edit:    return theme::kModeEdit;
    case ShellMode::Normal:
    default:                 return theme::kModeNormal;
    }
}

// 上下文：文件名 | 原子数 | 键数。
// 只读 g_app / g_atom，不复制这些字段（D11 / D23 约定的唯一来源）。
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

// 右侧：3D/2D | 缩放百分比 | 1,1 占位。
// 缩放 = 当前相机距离相对「刚加载分子时的贴合距离」的百分比；
// 刚打开文件时正好 100%，滚轮拉近 >100%、拉远 <100%。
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
    // 窄窗口（< 560 px）右侧只留视图名，避免把上下文挤没
    if (width < 560.0f)
        std::snprintf(buf, sizeof(buf), "%s", view);
    else
        std::snprintf(buf, sizeof(buf), "%s  %d%%  1,1", view,
                      static_cast<int>(std::lround(zoomPct)));
    return std::string(buf);
}

// 把一段 ASCII 文本裁到 maxWidth 内，末尾用 "..." 表示还有内容。
// 只按字符截：UI 文案约定全 ASCII（D26），不需要处理 UTF-8 多字节边界。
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

void drawStatusBar(ImDrawList* dl, float width, float height, float textH, ShellMode mode)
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
    const bool startupLike = (mode == ShellMode::Startup) ||
                             (mode == ShellMode::Command &&
                              g_shell.commandReturn == ShellMode::Startup);
    const std::string right = startupLike ? std::string("0,0 All") : rightText(width);
    const std::string context = startupLike ? std::string("Atomotheca") : contextText();

    // 右侧信息先量宽度，上下文只能在剩余空间里截断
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

void drawCommandLine(ImDrawList* dl, float width, float height, float textH, ShellMode mode)
{
    const float y0 = height - theme::kCommandLineH;

    dl->AddRectFilled(ImVec2(0.0f, y0), ImVec2(width, height), theme::kCommandBg);
    dl->AddLine(ImVec2(0.0f, y0), ImVec2(width, y0), theme::kDivider, 1.0f);

    const float ty = y0 + (theme::kCommandLineH - textH) * 0.5f;

    // 短结果消息优先于提示（D44：场景加载 / 占位菜单的反馈；D46 再做定时恢复）
    if (statusActive())
    {
        const std::string msg = fitText(g_app.statusMsg, width - 2.0f * theme::kPadX);
        dl->AddText(ImVec2(theme::kPadX, ty),
                    g_app.statusIsError ? theme::kErrorRed : theme::kSuccessGreen,
                    msg.c_str());
        return;
    }

    if (mode == ShellMode::Startup)
    {
        dl->AddText(ImVec2(theme::kPadX, ty), theme::kWeakText,
                    ": Type a command and press Enter");
        return;
    }

    if (mode == ShellMode::Command)
    {
        dl->AddText(ImVec2(theme::kPadX, ty), theme::kAccentAmber, ":");
        return;
    }

    // Normal 提示行：窄窗口（640 档）只留最短提示
    const char* hint = (width < 700.0f)
        ? ": commands  |  Esc panels"
        : ": for commands  |  Esc for panels  |  h j k l rotate  |  Space model";
    dl->AddText(ImVec2(theme::kPadX, ty), theme::kWeakText, hint);
}

// 启动页菜单动作的落点。D45 起命令表也会复用同类动作。
void applyStartupAction(StartupAction action)
{
    switch (action)
    {
    case StartupAction::PeriodicTable:
        g_periodic.visible = true;
        g_shell.mode = ShellMode::Normal;
        break;
    case StartupAction::Molecules:
        g_molecules.visible = true;
        g_shell.mode = ShellMode::Normal;
        break;
    case StartupAction::IonicCrystal:
        if (g_crystals.empty())
        {
            scene::setStatus("Crystal database is not loaded", true);
        }
        else
        {
            setIonicVisible(true);
            scene::setStatus("Ionic crystal view enabled", false);
            g_shell.mode = ShellMode::Normal;
        }
        break;
    case StartupAction::Settings:
        scene::setStatus("Settings panel is not available yet", false);
        break;
    case StartupAction::Help:
        scene::setStatus("Help panel is not available yet", false);
        break;
    case StartupAction::Command:
        g_shell.commandReturn = ShellMode::Startup;
        g_shell.mode = ShellMode::Command;
        break;
    case StartupAction::None:
    default:
        break;
    }
}

}   // namespace

void drawShell()
{
    const ImGuiIO& io = ImGui::GetIO();
    const float W = io.DisplaySize.x;
    const float H = io.DisplaySize.y;
    if (W < 2.0f || H < 2.0f)
        return;

    // 唯一 Begin 的全屏无边框壳窗口：不吃输入（NoInputs），
    // 3D 视口仍占满整窗；底部两行与启动页画在前景 DrawList 上，永远压住面板。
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

        // D44 最小 Command 态：Esc 回原模式；Normal 下 `:` / Startup 下 `:` 都进 Command
        if (g_shell.mode == ShellMode::Command)
        {
            ImGui::GetIO().WantCaptureKeyboard = true;
            if (ImGui::IsKeyPressed(ImGuiKey_Escape, false))
                g_shell.mode = g_shell.commandReturn;
        }
        else if (g_shell.mode == ShellMode::Normal &&
                 ImGui::IsKeyPressed(ImGuiKey_Semicolon, false))
        {
            g_shell.commandReturn = ShellMode::Normal;
            g_shell.mode = ShellMode::Command;
            ImGui::GetIO().WantCaptureKeyboard = true;
        }

        if (g_shell.mode == ShellMode::Startup)
        {
            const StartupAction action = drawStartup(dl, W, H, g_shell.startupIndex);
            if (action != StartupAction::None)
                applyStartupAction(action);
        }

        drawStatusBar(dl, W, H, textH, g_shell.mode);
        drawCommandLine(dl, W, H, textH, g_shell.mode);

        if (g_shell.mode != ShellMode::Startup)
        {
            // D44 过渡接线：启动页菜单 / 旧 P 键可呼出周期表与新 Molecules 面板；
            // 其余旧面板（Control Panel / 能级图 / 轨道 / 电子云 / 2D）D47 统一注册表后接回。
            ui::drawPeriodicTable(g_elements, g_configEngine, g_atom, g_periodic);
            ui::drawMoleculesPanel(g_molecules);
        }
    }

    ImGui::End();
    ImGui::PopStyleVar(3);
}

}   // namespace ui

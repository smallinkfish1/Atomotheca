// src/ui/shell.cpp
// 阶段 E（D43）：Shell 骨架实现。
//
// D43 只做「看得见的两行」：
//   状态栏 32 px：模式块 | 文件名 · 原子数 · 键数 | 右侧 3D/2D · 缩放 · 1,1 占位
//   命令行 30 px：Normal 下的灰色按键提示（还不是输入框；D45 起才接受 `:` 输入）
//
// 为什么用 ImDrawList 自己画而不是 ImGui 按钮：
//   状态栏 / 命令行是固定几何、不受 ImGui 布局流影响的「状态条」——
//   自己算矩形，窄窗口时才好把次要信息截断，而不是挤成两行。
//
// 关键约束：D43 还没有「面板路由」，所以这个覆盖层必须【不吃输入】：
//   窗口带 ImGuiWindowFlags_NoInputs，鼠标拖拽旋转 / 滚轮缩放 / 点击拾取照旧。
//   等 D45 接入命令行输入时，只把输入框区域变成可交互，其余仍不拦截。

#include "ui/shell.h"

#include "app/app_state.h"
#include "ui/theme.h"

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace ui
{
namespace
{

// 与 app_state.h 的 ShellState::mode 对应（D45 换成 app::Mode）。
constexpr int kModeStartup = 0;
constexpr int kModeNormal  = 1;
constexpr int kModeCommand = 2;
constexpr int kModeEdit    = 3;

const char* modeLabel(int mode)
{
    switch (mode)
    {
    case kModeStartup: return "STARTUP";
    case kModeCommand: return "COMMAND";
    case kModeEdit:    return "EDIT";
    case kModeNormal:
    default:           return "NORMAL";
    }
}

ImU32 modeBlockColor(int mode)
{
    switch (mode)
    {
    case kModeStartup: return theme::kModeStartup;
    case kModeCommand: return theme::kModeCommand;
    case kModeEdit:    return theme::kModeEdit;
    case kModeNormal:
    default:           return theme::kModeNormal;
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

void drawStatusBar(ImDrawList* dl, float width, float height, float textH)
{
    const float y0 = height - theme::kStatusBarH - theme::kCommandLineH;
    const float y1 = height - theme::kCommandLineH;

    dl->AddRectFilled(ImVec2(0.0f, y0), ImVec2(width, y1), theme::kStatusBg);
    dl->AddLine(ImVec2(0.0f, y0), ImVec2(width, y0), theme::kBorder, 1.0f);

    // 模式块：左端固定一块，宽度按窗口略缩（窄屏不挤占上下文）
    const float blockW = std::clamp(width * 0.18f, 96.0f, 124.0f);
    char label[32];
    std::snprintf(label, sizeof(label), "-- %s --", modeLabel(g_shell.mode));
    theme::drawModeBlock(dl, ImVec2(0.0f, y0), ImVec2(blockW, y1),
                         modeBlockColor(g_shell.mode), label);

    // 右侧信息先量宽度，上下文只能在剩余空间里截断
    const std::string right = rightText(width);
    const float rightW = ImGui::CalcTextSize(right.c_str()).x;
    const float rightPad = 14.0f;
    const float rightX = std::max(blockW + 8.0f, width - rightPad - rightW);

    const float ctxX = blockW + 14.0f;
    const float ctxMaxW = rightX - ctxX - 12.0f;
    const std::string ctx = fitText(contextText(), ctxMaxW);

    const float ty = y0 + (theme::kStatusBarH - textH) * 0.5f;
    if (!ctx.empty())
        dl->AddText(ImVec2(ctxX, ty), theme::kSubText, ctx.c_str());
    dl->AddText(ImVec2(rightX, ty), theme::kWeakText, right.c_str());
}

void drawCommandLine(ImDrawList* dl, float width, float height, float textH)
{
    const float y0 = height - theme::kCommandLineH;

    dl->AddRectFilled(ImVec2(0.0f, y0), ImVec2(width, height), theme::kCommandBg);
    dl->AddLine(ImVec2(0.0f, y0), ImVec2(width, y0), theme::kDivider, 1.0f);

    // Normal 提示行：窄窗口（640 档）只留最短提示
    const char* hint = (width < 700.0f)
        ? ": commands  |  Esc panels"
        : ": for commands  |  Esc for panels  |  h j k l rotate  |  Space model";

    const float ty = y0 + (theme::kCommandLineH - textH) * 0.5f;
    dl->AddText(ImVec2(theme::kPadX, ty), theme::kWeakText, hint);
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
    // 3D 视口仍占满整窗，Shell 只在上层画底部两行。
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

    ImDrawList* dl = ImGui::GetWindowDrawList();
    if (dl != nullptr)
    {
        const float textH = ImGui::GetTextLineHeight();
        drawStatusBar(dl, W, H, textH);
        drawCommandLine(dl, W, H, textH);
    }

    ImGui::End();
    ImGui::PopStyleVar(3);
}

}   // namespace ui

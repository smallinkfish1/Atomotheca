// src/ui/startup.cpp
// 阶段 E（D44）：启动页实现。
//
// 位置全部由窗口尺寸推导（不写死坐标）：
//   ~ 列：x = 44，从 y = 58 起每 36 px 一个，颜色 #334154，行数随高度减少；
//   标题块：ATOMOTHECA 居中，字号 clamp(H*0.115, 48, 104)（矮窗口缩到 44），
//           字距 0.13em；下方细分隔线、副标题、版本 / 许可证行；
//   菜单：宽 min(660, W-80) 居中，行高 46（矮窗口 38），五列（箭头 / 名称 / 命令 / 描述），
//         W < 900 隐藏描述列；选中行 = 3 px 青色竖条 + #17343A 底；
//   底部键位提示居中放在状态栏上方。
//
// 文案全 ASCII（D10/D26：ImGui 内置字体没有中文字形）；视觉稿里的 `·` 用 `|` 代替。
//
// 关键：Startup 期间必须挡住旧键盘快捷键 / 相机拖拽（io.WantCapture* = true），
// 否则按 P / V / Esc 会改掉面板 / 视图状态，甚至把窗口关掉（旧 input.cpp 的行为）。

#include "ui/startup.h"

#include "ui/theme.h"

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

#ifndef APP_VERSION
#  define APP_VERSION "dev"
#endif

namespace ui
{
namespace
{

constexpr int kItemCount = 5;

struct StartupItem
{
    const char* name;
    const char* command;
    const char* desc;
};

const StartupItem kItems[kItemCount] = {
    { "Periodic table",  ":table",   "18 groups | 118 elements | ions" },
    { "Molecules",       ":mol",     "open .mol / .pdb | browse examples" },
    { "Ionic crystals",  ":crystal", "NaCl | unit cells | lattice" },
    { "Settings",        ":set",     "theme | display | lighting" },
    { "Help",            ":help",    "keys | commands | about" },
};

StartupAction actionForIndex(int i)
{
    switch (i)
    {
    case 0: return StartupAction::PeriodicTable;
    case 1: return StartupAction::Molecules;
    case 2: return StartupAction::IonicCrystal;
    case 3: return StartupAction::Settings;
    case 4: return StartupAction::Help;
    default: return StartupAction::None;
    }
}

struct Layout
{
    float titleSize = 0.0f;
    float titleY = 0.0f;
    float lineY = 0.0f;
    float subSize = 0.0f;
    float subY = 0.0f;
    float verSize = 0.0f;
    float verY = 0.0f;
    float menuX = 0.0f;
    float menuY = 0.0f;
    float menuW = 0.0f;
    float rowH = 0.0f;
    float nameW = 0.0f;
    float cmdW = 0.0f;
    bool  showDesc = false;
    float hintY = 0.0f;
};

// 带字距的单行文字宽度：逐字符累加，最后不额外加尾字距。
float trackedWidth(ImFont* font, float size, const char* text, float tracking)
{
    float width = 0.0f;
    bool first = true;
    for (const char* p = text; *p != '\0'; ++p)
    {
        if (!first)
            width += tracking;
        first = false;
        width += font->CalcTextSizeA(size, FLT_MAX, 0.0f, p, p + 1).x;
    }
    return width;
}

void drawTrackedCentered(ImDrawList* dl, ImFont* font, float size, float centerX,
                         float y, ImU32 col, const char* text, float tracking)
{
    const float total = trackedWidth(font, size, text, tracking);
    float x = centerX - total * 0.5f;
    bool first = true;
    for (const char* p = text; *p != '\0'; ++p)
    {
        if (!first)
            x += tracking;
        first = false;
        dl->AddText(font, size, ImVec2(x, y), col, p, p + 1);
        x += font->CalcTextSizeA(size, FLT_MAX, 0.0f, p, p + 1).x;
    }
}

Layout computeLayout(float width, float height, ImFont* font)
{
    Layout L;
    const bool compact = (height < 560.0f) || (width < 760.0f);

    L.rowH = compact ? 38.0f : 46.0f;
    L.menuW = std::min(660.0f, std::max(200.0f, width - 80.0f));
    L.menuX = (width - L.menuW) * 0.5f;
    L.showDesc = (width >= 900.0f);
    L.cmdW = 112.0f;
    L.nameW = 232.0f;
    if (L.menuW < 28.0f + L.nameW + L.cmdW + 16.0f)
        L.nameW = std::max(96.0f, L.menuW - 28.0f - L.cmdW - 8.0f);

    float titleSize = std::clamp(height * 0.115f, 48.0f, 104.0f);
    if (compact)
        titleSize = std::min(titleSize, 44.0f);

    // 标题超出可用宽度时按比例缩小（窄屏不顶出窗口）
    const float titleTrack = 0.13f;
    const float rawTitleW = trackedWidth(font, titleSize, "ATOMOTHECA", titleSize * titleTrack);
    const float maxTitleW = std::max(220.0f, width - 80.0f);
    if (rawTitleW > maxTitleW)
        titleSize = std::max(30.0f, titleSize * maxTitleW / rawTitleW);
    L.titleSize = titleSize;

    L.titleY = height * (compact ? 0.085f : 0.14f);
    const float gapAfterTitle = compact ? 14.0f : 20.0f;
    L.lineY = L.titleY + titleSize + gapAfterTitle;
    L.subSize = std::clamp(height * 0.021f, 10.0f, 14.0f);
    L.subY = L.lineY + (compact ? 10.0f : 14.0f);
    L.verSize = std::clamp(height * 0.016f, 9.0f, 12.0f);
    L.verY = L.subY + L.subSize + (compact ? 8.0f : 10.0f);
    L.menuY = L.verY + L.verSize + (compact ? 20.0f : 34.0f);
    L.hintY = height - theme::kStatusBarH - theme::kCommandLineH - 22.0f;

    const float menuBottom = L.menuY + L.rowH * static_cast<float>(kItemCount);
    if (menuBottom > L.hintY - 8.0f)
        L.menuY = std::max(L.verY + L.verSize + 8.0f,
                           L.hintY - 8.0f - L.rowH * static_cast<float>(kItemCount));
    return L;
}

void drawStartupPage(ImDrawList* dl, const Layout& L, float width, float height, int cursor)
{
    ImFont* font = ImGui::GetFont();

    // 左侧 ~ 列：高度越低行数越少，最多 20 行
    const int tildeCount = std::clamp(static_cast<int>((height - 140.0f) / 36.0f), 0, 20);
    for (int i = 0; i < tildeCount; ++i)
        dl->AddText(font, 14.0f, ImVec2(44.0f, 58.0f + static_cast<float>(i) * 36.0f),
                    theme::kWave, "~");

    // 标题 / 细分隔线 / 副标题 / 版本与许可证
    drawTrackedCentered(dl, font, L.titleSize, width * 0.5f, L.titleY,
                        theme::kText, "ATOMOTHECA", L.titleSize * 0.13f);

    const float lineHalf = std::clamp(width * 0.16f, 110.0f, 260.0f);
    dl->AddLine(ImVec2(width * 0.5f - lineHalf, L.lineY),
                ImVec2(width * 0.5f + lineHalf, L.lineY), theme::kBorder, 1.0f);

    drawTrackedCentered(dl, font, L.subSize, width * 0.5f, L.subY,
                        theme::kSubText, "ATOMIC STRUCTURE & MOLECULE VIEWER", L.subSize * 0.26f);

    char versionLine[192];
    std::snprintf(versionLine, sizeof(versionLine),
                  "v%s  |  MIT License  |  C++17 / OpenGL 3.3 / Dear ImGui", APP_VERSION);
    drawTrackedCentered(dl, font, L.verSize, width * 0.5f, L.verY,
                        theme::kWeakText, versionLine, 0.0f);

    // 5 项菜单
    const float textH = ImGui::GetTextLineHeight();
    const float arrowW = 28.0f;
    const float nameX = L.menuX + 12.0f + arrowW;
    const float cmdX = nameX + L.nameW;
    const float descX = cmdX + L.cmdW;

    for (int i = 0; i < kItemCount; ++i)
    {
        const float y = L.menuY + static_cast<float>(i) * L.rowH;
        const bool selected = (i == cursor);

        if (selected)
        {
            dl->AddRectFilled(ImVec2(L.menuX, y), ImVec2(L.menuX + L.menuW, y + L.rowH),
                              theme::kSelectedBg);
            dl->AddRectFilled(ImVec2(L.menuX, y), ImVec2(L.menuX + 3.0f, y + L.rowH),
                              theme::kAccentCyan);
            dl->AddText(ImVec2(L.menuX + 14.0f, y + (L.rowH - textH) * 0.5f),
                        theme::kAccentCyan, ">");
        }

        const float ty = y + (L.rowH - textH) * 0.5f;
        dl->AddText(ImVec2(nameX, ty),
                    selected ? theme::kText : theme::kSubText, kItems[i].name);
        dl->AddText(ImVec2(cmdX, ty), theme::kAccentCyan, kItems[i].command);
        if (L.showDesc)
            dl->AddText(ImVec2(descX, ty), theme::kWeakText, kItems[i].desc);
    }

    // 底部键位提示（居中，状态栏上方）
    const char* hint = "j / k  move   |   Enter  open   |   :  command   |   :q quit";
    const float hintW = ImGui::CalcTextSize(hint).x;
    dl->AddText(ImVec2((width - hintW) * 0.5f, L.hintY), theme::kHintText, hint);
}

}   // namespace

StartupAction drawStartup(ImDrawList* dl, float width, float height, int& cursor)
{
    if (dl == nullptr || width < 2.0f || height < 2.0f)
        return StartupAction::None;

    ImGuiIO& io = ImGui::GetIO();

    // 启动页覆盖整个视口：挡住旧快捷键（P / V / Esc 等）与相机拖拽
    io.WantCaptureKeyboard = true;
    io.WantCaptureMouse = true;

    const Layout L = computeLayout(width, height, ImGui::GetFont());
    cursor = std::clamp(cursor, 0, kItemCount - 1);

    int hovered = -1;
    const ImVec2 mouse = io.MousePos;
    if (mouse.x >= L.menuX && mouse.x <= L.menuX + L.menuW &&
        mouse.y >= L.menuY && mouse.y < L.menuY + L.rowH * static_cast<float>(kItemCount))
    {
        hovered = static_cast<int>((mouse.y - L.menuY) / L.rowH);
    }

    // 鼠标悬停只在鼠标真的移动时改光标，否则键盘 j/k 会被停着不动的鼠标拉回去
    if (hovered >= 0 && (io.MouseDelta.x != 0.0f || io.MouseDelta.y != 0.0f))
        cursor = hovered;

    StartupAction result = StartupAction::None;
    bool activate = false;

    if (ImGui::IsKeyPressed(ImGuiKey_J, false))
        cursor = (cursor + 1) % kItemCount;
    else if (ImGui::IsKeyPressed(ImGuiKey_K, false))
        cursor = (cursor + kItemCount - 1) % kItemCount;

    if (ImGui::IsKeyPressed(ImGuiKey_Enter, false) ||
        ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false))
    {
        activate = true;
    }

    for (int i = 0; i < kItemCount; ++i)
    {
        if (ImGui::IsKeyPressed(static_cast<ImGuiKey>(ImGuiKey_1 + i), false))
        {
            cursor = i;
            activate = true;
        }
    }

    if (hovered >= 0 && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
    {
        cursor = hovered;
        activate = true;
    }

    if (ImGui::IsKeyPressed(ImGuiKey_Semicolon, false))
        result = StartupAction::Command;
    else if (activate)
        result = actionForIndex(cursor);

    drawStartupPage(dl, L, width, height, cursor);
    return result;
}

}   // namespace ui

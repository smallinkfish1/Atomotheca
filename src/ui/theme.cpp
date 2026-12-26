// src/ui/theme.cpp
// 阶段 E（D43）：主题的 ImGui 样式落地。
//
// 只改 ImGuiStyle：圆角一律 0、窗口 / 控件边框 1 px、色板来自 theme.h。
// 不改任何面板逻辑，也不碰 OpenGL。

#include "ui/theme.h"

namespace ui::theme
{

ImVec4 toVec4(ImU32 col)
{
    return ImVec4(
        static_cast<float>(col & 0xFFu) / 255.0f,
        static_cast<float>((col >> 8) & 0xFFu) / 255.0f,
        static_cast<float>((col >> 16) & 0xFFu) / 255.0f,
        static_cast<float>((col >> 24) & 0xFFu) / 255.0f);
}

void applyTheme()
{
    ImGuiStyle& s = ImGui::GetStyle();

    // 方角、细边框：Vim 式界面不做圆润卡片
    s.WindowRounding    = 0.0f;
    s.ChildRounding     = 0.0f;
    s.FrameRounding     = 0.0f;
    s.PopupRounding     = 0.0f;
    s.ScrollbarRounding = 0.0f;
    s.GrabRounding      = 0.0f;
    s.TabRounding       = 0.0f;

    s.WindowBorderSize = 1.0f;
    s.FrameBorderSize  = 1.0f;
    s.WindowPadding    = ImVec2(kPadX, kPadX * 0.75f);
    s.FramePadding     = ImVec2(8.0f, 4.0f);
    s.ItemSpacing      = ImVec2(8.0f, 6.0f);
    s.ItemInnerSpacing = ImVec2(6.0f, 4.0f);
    s.ScrollbarSize    = 10.0f;
    s.GrabMinSize      = 8.0f;

    ImVec4* c = s.Colors;
    c[ImGuiCol_Text]                  = toVec4(kText);
    c[ImGuiCol_TextDisabled]          = toVec4(kWeakText);
    c[ImGuiCol_WindowBg]              = toVec4(kPanelBg);
    c[ImGuiCol_ChildBg]               = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
    c[ImGuiCol_PopupBg]               = toVec4(kPanelBg);
    c[ImGuiCol_Border]                = toVec4(kBorder);
    c[ImGuiCol_BorderShadow]          = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
    c[ImGuiCol_FrameBg]               = toVec4(kTitleBg);
    c[ImGuiCol_FrameBgHovered]        = toVec4(rgba(36, 50, 68));
    c[ImGuiCol_FrameBgActive]         = toVec4(rgba(45, 95, 143, 200));
    c[ImGuiCol_TitleBg]               = toVec4(kTitleBg);
    c[ImGuiCol_TitleBgActive]         = toVec4(kTitleBg);
    c[ImGuiCol_TitleBgCollapsed]      = toVec4(kTitleBg);
    c[ImGuiCol_MenuBarBg]             = toVec4(kTitleBg);
    c[ImGuiCol_ScrollbarBg]           = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
    c[ImGuiCol_ScrollbarGrab]         = toVec4(kDivider);
    c[ImGuiCol_ScrollbarGrabHovered]  = toVec4(kBorder);
    c[ImGuiCol_ScrollbarGrabActive]   = toVec4(kAccentCyan);
    c[ImGuiCol_CheckMark]             = toVec4(kAccentCyan);
    c[ImGuiCol_SliderGrab]            = toVec4(kAccentCyan);
    c[ImGuiCol_SliderGrabActive]      = toVec4(kAccentAmber);
    c[ImGuiCol_Button]                = toVec4(rgba(26, 35, 48));
    c[ImGuiCol_ButtonHovered]         = toVec4(rgba(34, 48, 64));
    c[ImGuiCol_ButtonActive]          = toVec4(kActiveFill);
    c[ImGuiCol_Header]                = toVec4(kSelectedBg);
    c[ImGuiCol_HeaderHovered]         = toVec4(rgba(30, 62, 70));
    c[ImGuiCol_HeaderActive]          = toVec4(kActiveFill);
    c[ImGuiCol_Separator]             = toVec4(kDivider);
    c[ImGuiCol_SeparatorHovered]      = toVec4(kAccentCyan);
    c[ImGuiCol_SeparatorActive]       = toVec4(kAccentAmber);
    c[ImGuiCol_ResizeGrip]            = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
    c[ImGuiCol_ResizeGripHovered]     = toVec4(kAccentCyan);
    c[ImGuiCol_ResizeGripActive]      = toVec4(kAccentAmber);
    c[ImGuiCol_PlotLines]             = toVec4(kSubText);
    c[ImGuiCol_PlotLinesHovered]      = toVec4(kAccentAmber);
    c[ImGuiCol_PlotHistogram]         = toVec4(kAccentCyan);
    c[ImGuiCol_PlotHistogramHovered]  = toVec4(kAccentAmber);
    c[ImGuiCol_TableHeaderBg]         = toVec4(kTitleBg);
    c[ImGuiCol_TableBorderStrong]     = toVec4(kBorder);
    c[ImGuiCol_TableBorderLight]      = toVec4(kDivider);
    c[ImGuiCol_TableRowBg]            = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
    c[ImGuiCol_TableRowBgAlt]         = ImVec4(1.0f, 1.0f, 1.0f, 0.025f);
    c[ImGuiCol_TextSelectedBg]        = toVec4(kSelectedBg);
    c[ImGuiCol_NavHighlight]          = toVec4(kAccentCyan);
}

void drawModeBlock(ImDrawList* dl, ImVec2 min, ImVec2 max, ImU32 bg, const char* label)
{
    if (dl == nullptr || label == nullptr)
        return;

    dl->AddRectFilled(min, max, bg);

    const ImVec2 textSize = ImGui::CalcTextSize(label);
    const ImVec2 pos(min.x + (max.x - min.x - textSize.x) * 0.5f,
                     min.y + (max.y - min.y - textSize.y) * 0.5f);
    dl->AddText(pos, IM_COL32(255, 255, 255, 255), label);
}

}   // namespace ui::theme

// src/ui/splash.cpp
// W1-10：启动 Splash 浮层实现（纯 ImGui；不碰 GL）。
#include "ui/splash.h"

#include "app/scene.h"

#ifndef __EMSCRIPTEN__
#  include "file_dialog.h"
#endif

#include <imgui.h>

#include <string>

#ifndef APP_VERSION
#  define APP_VERSION "0.6.0"
#endif

namespace ui
{

namespace
{

struct SplashSample
{
    const char* label;
    const char* path;
};

// 3–4 个示例文件（assets/ 下现有 .mol）。
constexpr SplashSample kSplashSamples[] = {
    {"Methane  (CH4)",    "assets/methane.mol"},
    {"Water    (H2O)",    "assets/water.mol"},
    {"Benzene  (C6H6)",   "assets/benzene.mol"},
    {"Ethanol  (C2H5OH)", "assets/ethanol.mol"},
};
constexpr int kSplashSampleCount = static_cast<int>(sizeof(kSplashSamples) / sizeof(kSplashSamples[0]));

bool g_aboutOpen = false;

bool pointInRect(const ImVec2& p, const ImVec2& pos, const ImVec2& size)
{
    return p.x >= pos.x && p.x < pos.x + size.x && p.y >= pos.y && p.y < pos.y + size.y;
}

} // namespace

bool drawSplashOverlay(const app::Rect& windowRect)
{
    bool close = false;

    // 整窗压暗（BackgroundDrawList 在所有窗口之下，不会盖住 Splash 自身）。
    ImGui::GetBackgroundDrawList()->AddRectFilled(
        ImVec2(windowRect.x, windowRect.y),
        ImVec2(windowRect.x + windowRect.w, windowRect.y + windowRect.h),
        IM_COL32(0, 0, 0, 110));

    const float cardW = 380.0f;
    const ImVec2 center(windowRect.x + windowRect.w * 0.5f,
                        windowRect.y + windowRect.h * 0.5f);
    ImGui::SetNextWindowPos(ImVec2(center.x - cardW * 0.5f, center.y - 140.0f), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(cardW, 0.0f), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.97f);
    const ImGuiWindowFlags kFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                                    ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings |
                                    ImGuiWindowFlags_NoNav;
    ImGui::Begin("##splash_card", nullptr, kFlags);
    const ImVec2 cardPos = ImGui::GetWindowPos();
    const ImVec2 cardSize = ImGui::GetWindowSize();

    ImGui::TextColored(ImVec4(0.55f, 0.80f, 1.0f, 1.0f), "Atomotheca");
    ImGui::TextDisabled("v%s   Blender-style workbench", APP_VERSION);
    ImGui::Separator();
    ImGui::TextDisabled("Start with a sample molecule:");
    for (int i = 0; i < kSplashSampleCount; ++i)
    {
        if (ImGui::Selectable(kSplashSamples[i].label))
        {
            if (scene::loadMoleculeFile(kSplashSamples[i].path))
                close = true;
        }
    }
    ImGui::Separator();

#ifndef __EMSCRIPTEN__
    if (ImGui::Button("Open...", ImVec2(110.0f, 0.0f)))
    {
        const std::string picked = filedialog::openMoleculeDialog("Open molecule file");
        if (!picked.empty())
        {
            if (scene::loadMoleculeFile(picked)) close = true;
        }
        else if (!filedialog::lastError().empty())
        {
            scene::setStatus(filedialog::lastError(), true);
        }
    }
    ImGui::SameLine();
#endif
    if (ImGui::Button("About", ImVec2(90.0f, 0.0f))) g_aboutOpen = !g_aboutOpen;
    ImGui::SameLine();
    if (ImGui::Button("Close", ImVec2(90.0f, 0.0f))) close = true;

    if (g_aboutOpen)
    {
        ImGui::Separator();
        ImGui::TextDisabled("Atomotheca - molecular and atomic structure viewer");
        ImGui::TextDisabled("Workspaces: Atom / Periodic / Energy");
        ImGui::TextDisabled("Ctrl+O opens a file; Esc closes this splash.");
        ImGui::TextDisabled("Default molecule: methane (assets/methane.mol)");
    }

    if (ImGui::IsKeyPressed(ImGuiKey_Escape)) close = true;
    ImGui::End();

    // 点击浮层外关闭（同一帧点击浮层内按钮不算）。
    if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
    {
        if (!pointInRect(ImGui::GetIO().MousePos, cardPos, cardSize))
            close = true;
    }
    return !close;
}

} // namespace ui

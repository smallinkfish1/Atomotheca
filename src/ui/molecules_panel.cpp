// src/ui/molecules_panel.cpp
// 阶段 E（D44）：Molecules 浮层实现。
//
// 列表来源：assets/ 下的 *.mol / *.pdb（桌面扫目录，Web 用预加载清单）。
// 点文件名直接走 scene::loadMoleculeFile —— 和 Ctrl+O / 拖拽是同一个入口，
// 所以状态提示、相机适配、选中清理都只有一份实现。
// New molecule 属于阶段 G 的编辑器，先给明确提示，不做死按钮。

#include "ui/molecules_panel.h"

#include "app/app_state.h"
#include "app/scene.h"
#include "path_utils.h"
#include "ui/theme.h"

#ifndef __EMSCRIPTEN__
#  include "file_dialog.h"
#else
// Web 没有系统文件对话框；预加载进 MEMFS 的示例固定这一份。
#  include <algorithm>
#endif

#include <imgui.h>

#include <algorithm>
#include <cctype>

namespace ui
{
namespace
{

bool hasSampleExtension(const std::string& ext)
{
    std::string lower;
    lower.reserve(ext.size());
    for (char c : ext)
        lower.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
    return lower == ".mol" || lower == ".pdb";
}

void scanSamples(MoleculesPanelState& state)
{
    state.samples.clear();

#ifdef __EMSCRIPTEN__
    static const char* const kWebSamples[] = {
        "assets/benzene.mol", "assets/benzene.pdb",
        "assets/ethanol.mol", "assets/ethanol.pdb",
        "assets/methane.mol", "assets/methane.pdb",
        "assets/methanol.mol", "assets/methanol.pdb",
        "assets/water.mol", "assets/water.pdb",
    };
    for (const char* path : kWebSamples)
        state.samples.emplace_back(path);
#else
    const std::string dirPath = pathutil::resolveResource("assets");
    if (!dirPath.empty())
    {
        std::error_code ec;
        for (const auto& entry : std::filesystem::directory_iterator(dirPath, ec))
        {
            if (!entry.is_regular_file(ec))
                continue;
            const std::string path = entry.path().string();
            if (hasSampleExtension(entry.path().extension().string()))
                state.samples.push_back(path);
        }
        std::sort(state.samples.begin(), state.samples.end(),
                  [](const std::string& a, const std::string& b)
                  {
                      return scene::baseName(a) < scene::baseName(b);
                  });
    }
#endif

    state.scanned = true;
}

}   // namespace

void drawMoleculesPanel(MoleculesPanelState& state)
{
    if (!state.visible)
        return;
    if (!state.scanned)
        scanSamples(state);

    const ImGuiIO& io = ImGui::GetIO();
    const float winW = std::clamp(io.DisplaySize.x - 24.0f, 240.0f, 360.0f);

    ImGui::SetNextWindowPos(ImVec2(30.0f, 54.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(winW, 0.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowBgAlpha(0.955f);

    const bool open = ImGui::Begin("Molecules", &state.visible);
    if (open)
    {
        ImGui::TextDisabled("SAMPLE MOLECULES");
        ImGui::Separator();

        if (state.samples.empty())
            ImGui::TextDisabled("No .mol / .pdb files found");

        const std::string currentName = scene::baseName(g_app.filePath);
        for (const std::string& path : state.samples)
        {
            const std::string name = scene::baseName(path);
            const bool current = !currentName.empty() && name == currentName;
            if (ImGui::Selectable(name.c_str(), current))
                scene::loadMoleculeFile(path);
        }

        ImGui::Separator();
#ifndef __EMSCRIPTEN__
        if (ImGui::Button("Open .mol / .pdb ..."))
        {
            const std::string picked = filedialog::openMoleculeDialog("Open molecule file");
            if (!picked.empty())
                scene::loadMoleculeFile(picked);
            else if (!filedialog::lastError().empty())
                scene::setStatus(filedialog::lastError(), true);
        }
#endif
        if (ImGui::Button("New molecule"))
            scene::setStatus("New molecule is planned for stage G", false);
    }
    ImGui::End();
}

}   // namespace ui

// src/ui/library_editor.cpp
// W1-07：Library 编辑器实现（示例分子 / 当前文件信息；最小可用版，W2-05 再补最近路径等）。
#include "ui/library_editor.h"

#include "app/app_state.h"
#include "app/scene.h"

#include <imgui.h>

#include <cstddef>

namespace ui
{
namespace
{

struct SampleFile
{
    const char* label;
    const char* path;
};

// 与 assets/ 下现有示例一致（README/下拉框同源）；全部 ASCII。
constexpr SampleFile kSamples[] = {
    {"Methane  (CH4)",   "assets/methane.mol"},
    {"Methanol (CH3OH)", "assets/methanol.mol"},
    {"Ethanol  (C2H5OH)", "assets/ethanol.mol"},
    {"Benzene  (C6H6)",  "assets/benzene.mol"},
    {"Water    (H2O)",   "assets/water.mol"},
};
constexpr int kSampleCount = static_cast<int>(sizeof(kSamples) / sizeof(kSamples[0]));

} // namespace

void drawLibraryEditor(const app::Rect& rect, EditorInstanceState& instance, const EditorDrawEnv& env)
{
    (void)instance;   // 当前文件为会话级共享（g_app.fileName），无实例私有状态
    (void)env;
    if (rect.w <= 0.0f || rect.h <= 0.0f) return;

    ImGui::SetCursorScreenPos(ImVec2(rect.x, rect.y));
    ImGui::PushClipRect(ImVec2(rect.x, rect.y), ImVec2(rect.x + rect.w, rect.y + rect.h), true);

    ImGui::TextDisabled("Sample molecules (assets/)");
    ImGui::Separator();
    for (int i = 0; i < kSampleCount; ++i)
    {
        const bool isCurrent = (g_app.fileName == kSamples[i].path);
        if (ImGui::Selectable(kSamples[i].label, isCurrent))
            scene::loadMoleculeFile(kSamples[i].path);
    }

    ImGui::Separator();
    ImGui::Text("Current  %s", g_app.fileName.c_str());
    ImGui::TextDisabled("Atoms %d   Bonds %d",
                        static_cast<int>(g_app.molecule.atoms.size()),
                        static_cast<int>(g_app.molecule.bonds.size()));

    ImGui::PopClipRect();
}

} // namespace ui

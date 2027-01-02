// src/ui/control_panel.cpp
// 第 21 天：从 main.cpp 原样搬出来的主控制面板与 3D 标签。

#include "ui/control_panel.h"

#include "app/app_state.h"
#include "app/scene.h"
#include "picking.h"
#include "ui/cloud_panel.h"
#include "ui/orbital_panel.h"

#ifndef __EMSCRIPTEN__
#  include "file_dialog.h"     // 系统文件对话框（拖拽之外的第二入口）
#endif

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <imgui.h>

#include <algorithm>
#include <array>
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

// ==================== Web 版：内置示例分子 ====================
// 浏览器里没有命令行参数，所以用下拉框切换
#ifdef __EMSCRIPTEN__
namespace {

const char* const WEB_MOLECULES[] = {
    "assets/methane.mol",
    "assets/methanol.mol",
    "assets/ethanol.mol",
    "assets/benzene.mol",
    "assets/water.mol",
};
const char* const WEB_LABELS[] = {
    "Methane  (CH4)",
    "Methanol (CH3OH)",
    "Ethanol  (C2H5OH)",
    "Benzene  (C6H6)",
    "Water    (H2O)",
};
constexpr int WEB_MOLECULE_COUNT = 5;

int g_webMolIndex = 0;

}   // namespace
#endif

namespace ui {

namespace {

// ==================== 选择信息 ====================
void drawSelectionInfo(const Molecule& mol)
{
    if (g_selected.empty())
    {
        ImGui::TextDisabled("Click an atom to inspect");
        ImGui::TextDisabled("Shift+Click to add a 2nd atom");
        return;
    }

    if (g_selected.size() == 1)
    {
        const int    idx  = g_selected[0];
        const Atom&  atom = mol.atoms[idx];

        ImGui::TextColored(ImVec4(1.0f, 0.85f, 0.35f, 1.0f),
                           "%s%d   (index %d)",
                           atom.element.c_str(), idx + 1, idx);
        ImGui::Text("Pos  %.3f  %.3f  %.3f",
                    atom.position.x, atom.position.y, atom.position.z);

        const std::vector<int> nbrs = scene::neighborsOf(mol, idx);
        ImGui::Text("Neighbors  %d", static_cast<int>(nbrs.size()));

        if (!nbrs.empty() && ImGui::TreeNode("Bond lengths"))
        {
            for (int n : nbrs)
            {
                const float d = glm::length(mol.atoms[n].position - atom.position);
                ImGui::Text("%s%d-%s%d : %.3f A",
                            atom.element.c_str(), idx + 1,
                            mol.atoms[n].element.c_str(), n + 1, d);
            }
            ImGui::TreePop();
        }

        if (nbrs.size() >= 2 && ImGui::TreeNode("Bond angles"))
        {
            for (std::size_t i = 0; i < nbrs.size(); ++i)
            {
                for (std::size_t j = i + 1; j < nbrs.size(); ++j)
                {
                    const float deg = scene::bondAngle(mol, nbrs[i], idx, nbrs[j]);
                    ImGui::Text("%s%d-%s%d-%s%d : %.1f deg",
                                mol.atoms[nbrs[i]].element.c_str(), nbrs[i] + 1,
                                atom.element.c_str(), idx + 1,
                                mol.atoms[nbrs[j]].element.c_str(), nbrs[j] + 1,
                                deg);
                }
            }
            ImGui::TreePop();
        }
    }
    else
    {
        const int   ia = g_selected[0];
        const int   ib = g_selected[1];
        const Atom& a  = mol.atoms[ia];
        const Atom& b  = mol.atoms[ib];

        ImGui::TextColored(ImVec4(1.0f, 0.85f, 0.35f, 1.0f),
                           "%s%d  --  %s%d",
                           a.element.c_str(), ia + 1,
                           b.element.c_str(), ib + 1);
        ImGui::Text("Distance  %.3f A", glm::length(b.position - a.position));

        const std::vector<int> na = scene::neighborsOf(mol, ia);
        const std::vector<int> nb = scene::neighborsOf(mol, ib);

        for (int c : na)
        {
            if (std::find(nb.begin(), nb.end(), c) != nb.end())
            {
                const float deg = scene::bondAngle(mol, ia, c, ib);
                ImGui::Text("Angle %s%d-%s%d-%s%d : %.1f deg",
                            a.element.c_str(), ia + 1,
                            mol.atoms[c].element.c_str(), c + 1,
                            b.element.c_str(), ib + 1,
                            deg);
            }
        }

        if (std::find(na.begin(), na.end(), ib) != na.end())
            ImGui::TextDisabled("(directly bonded)");
    }

    if (ImGui::Button("Clear selection"))
        g_selected.clear();
}

}   // namespace

// ==================== 编辑器区块（W1-07：legacy 控制面板与 Properties 编辑器共用） ====================
namespace
{

void drawMoleculeBlock()
{
    ImGui::TextColored(ImVec4(0.55f, 0.80f, 1.0f, 1.0f), "MOLECULE");
    ImGui::Separator();

#ifdef __EMSCRIPTEN__
    // Web 版：下拉框切换示例分子
    if (ImGui::Combo("Example", &g_webMolIndex, WEB_LABELS, WEB_MOLECULE_COUNT))
    {
        if (!scene::loadMoleculeFile(WEB_MOLECULES[g_webMolIndex]))
            std::cerr << "[error] load failed: " << WEB_MOLECULES[g_webMolIndex] << std::endl;
    }
#else
    ImGui::Text("File   %s", g_app.fileName.c_str());

    // 入口二：系统文件对话框（入口一是把文件拖进窗口）
    if (ImGui::Button("Open .mol / .pdb ..."))
    {
        const std::string picked = filedialog::openMoleculeDialog("Open molecule file");
        if (!picked.empty())
            scene::loadMoleculeFile(picked);
        else if (!filedialog::lastError().empty())
            scene::setStatus(filedialog::lastError(), true);
    }
    ImGui::SameLine();
    ImGui::TextDisabled("Ctrl+O");

    // 结果提示：成功 5 秒、失败 12 秒；过期后换成拖拽提示
    if (!g_app.statusMsg.empty() && glfwGetTime() < g_app.statusTime)
    {
        const ImVec4 col = g_app.statusIsError
                               ? ImVec4(1.00f, 0.45f, 0.40f, 1.0f)
                               : ImVec4(0.55f, 0.90f, 0.60f, 1.0f);
        ImGui::PushStyleColor(ImGuiCol_Text, col);
        ImGui::TextWrapped("%s", g_app.statusMsg.c_str());
        ImGui::PopStyleColor();
    }
    else
    {
        ImGui::TextDisabled("Or drop a .mol / .pdb onto the window");
    }
#endif
    ImGui::Text("Atoms  %d", static_cast<int>(g_app.molecule.atoms.size()));
    ImGui::Text("Bonds  %d", static_cast<int>(g_app.molecule.bonds.size()));
    ImGui::Text("Radius %.2f A", g_app.molR);
    ImGui::Spacing();
}

void drawSelectionBlock()
{
    ImGui::TextColored(ImVec4(0.55f, 0.80f, 1.0f, 1.0f), "SELECTION");
    ImGui::Separator();
    drawSelectionInfo(g_app.molecule);
    ImGui::Spacing();
}

void drawDisplayBlock()
{
    ImGui::TextColored(ImVec4(0.55f, 0.80f, 1.0f, 1.0f), "DISPLAY");
    ImGui::Separator();
    ImGui::RadioButton("Ball-and-Stick", &g_ui.renderMode, 0);
    ImGui::SameLine();
    ImGui::RadioButton("Space-Filling",  &g_ui.renderMode, 1);

    if (g_ui.renderMode == 0)
        ImGui::SliderFloat("Atom radius", &g_ui.ballScale, 0.30f, 2.00f, "%.2f x");
    else
        ImGui::SliderFloat("Fill factor", &g_ui.vdwScale,  0.80f, 1.10f, "%.2f");

    ImGui::Checkbox("Labels (selected)",  &g_ui.showSelectedLabels);
    ImGui::Checkbox("Labels (all atoms)", &g_ui.showAllLabels);

    // 第 16–17 天：周期表与能级图开关。
    // 数据库没加载成功时禁用，而不是让用户点开一个空窗口。
    if (g_elements.empty())
    {
        ImGui::BeginDisabled();
        ImGui::Checkbox("Periodic table  (P)", &g_periodic.visible);
        ImGui::Checkbox("Energy levels   (L)", &g_energy.visible);
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::TextDisabled("no data");
    }
    else
    {
        ImGui::Checkbox("Periodic table  (P)", &g_periodic.visible);
        ImGui::Checkbox("Energy levels   (L)", &g_energy.visible);
    }
    ImGui::Spacing();
}

void drawAtomModelBlock()
{
    // 第 24 天：3D 玻尔模型。默认关闭 —— 启动时该看到的是分子，
    // 而不是一个把分子顶掉的原子核。要看模型摁 A。
    ImGui::TextColored(ImVec4(0.55f, 0.80f, 1.0f, 1.0f), "ATOM MODEL (3D)");
    ImGui::Separator();

    if (g_elements.empty())
    {
        ImGui::BeginDisabled();
        ImGui::Checkbox("Show 3D atom model  (A)", &g_atom.showAtom3D);
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::TextDisabled("no data");
    }
    else
    {
        // 走统一入口：第 25 天起「打开原子模型」要把离子晶体让位。
        bool showAtom = g_atom.showAtom3D;
        if (ImGui::Checkbox("Show 3D atom model  (A)", &showAtom))
            setAtomModelVisible(showAtom);

        if (g_atom.showAtom3D)
        {
            // 核与壳层分开开关：数电子时核很碍事，看核时壳层反光。
            if (ImGui::Checkbox("Nucleus      (N)", &g_atom.showNucleus))
            {
                // 两个都关掉就什么都不剩了，至少留一个
                if (!g_atom.showNucleus && !g_atom.showShells)
                    g_atom.showShells = true;
            }
            ImGui::SameLine();
            if (ImGui::Checkbox("Shells  (E)", &g_atom.showShells))
            {
                if (!g_atom.showNucleus && !g_atom.showShells)
                    g_atom.showNucleus = true;
            }

            // 一行摘要：和 --dump-atom3d 打的是同一份数
            if (const chemistry::ElementMeta* el = g_elements.findByZ(g_atom.z))
            {
                // D37：中性取共享引擎缓存指针；离子现算（临时结果）
                chemistry::ElectronConfigResult ionValue;
                const chemistry::ElectronConfigResult* ionPtr = nullptr;
                if (g_atom.charge == 0)
                    ionPtr = g_configEngine.getCachedByZ(el->Z);
                else
                {
                    ionValue = g_configEngine.computeByZ(el->Z, g_atom.charge);
                    ionPtr   = &ionValue;
                }
                if (ionPtr != nullptr)
                    ImGui::TextDisabled("%s   %d p + %d n   shells %s",
                                        chemistry::ionLabel(el->symbol, g_atom.charge).c_str(),
                                        el->Z, el->neutronCount,
                                        chemistry::formatShells(ionPtr->shellElectrons).c_str());
            }

            if (g_atom.view != app::ViewMode::Atom3D)
                ImGui::TextDisabled("press V to switch to the 3D view");
        }
    }
    ImGui::Spacing();
}

void drawIonicBlock()
{
    // 第 25 天：离子晶体。和原子模型互斥（同一个入口 setIonicVisible 里处理），
    // 因为两者都摆在原点、尺寸同一量级，同时画只会互相穿插。
    ImGui::TextColored(ImVec4(0.55f, 0.80f, 1.0f, 1.0f), "IONIC CRYSTAL");
    ImGui::Separator();

    if (g_crystals.empty())
    {
        bool never = false;
        ImGui::BeginDisabled();
        ImGui::Checkbox("Show ionic crystal  (I)", &never);
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::TextDisabled("no data");
    }
    else
    {
        bool showCrystal = g_ionic.visible;
        if (ImGui::Checkbox("Show ionic crystal  (I)", &showCrystal))
            setIonicVisible(showCrystal);

        if (g_ionic.visible)
        {
            const std::vector<data::Crystal>& list = g_crystals.crystals();
            g_ionic.crystalIndex =
                std::clamp(g_ionic.crystalIndex, 0,
                           static_cast<int>(list.size()) - 1);

            // 下拉框的标签每帧现拼：名字 + 结构类型。
            // 不用 nameZh —— ImGui 默认字体没有中文字形，会渲染成「???」。
            std::vector<std::string> labels;
            labels.reserve(list.size());
            for (const data::Crystal& c : list)
                labels.push_back(c.name +
                                 (c.structure.empty() ? "" : "  " + c.structure));

            std::vector<const char*> items;
            items.reserve(labels.size());
            for (const std::string& s : labels) items.push_back(s.c_str());

            ImGui::Combo("Crystal", &g_ionic.crystalIndex,
                         items.data(), static_cast<int>(items.size()));

            // 复制次数：1 = 一个胞（8 个离子），2 = 2×2×2（64 个）。
            // 格式串只吃一个 int，所以把「n×n×n」写进标签，不写进 format。
            ImGui::SliderInt("Repeat (n x n x n)", &g_ionic.repeat, 1, 3);

            // 1.0 = 真实 Shannon 半径比（Na⁺ 102 : Cl⁻ 181）。调小才能看进晶格内部。
            ImGui::SliderFloat("Ion radius", &g_ionic.radiusScale,
                               0.35f, 1.10f, "%.2f x");

            // 摘要：和 --dump-crystal 打的是同一份数（同一个 neighborShells）
            const data::Crystal& crystal = list[static_cast<std::size_t>(
                g_ionic.crystalIndex)];
            const int cells = g_ionic.repeat * g_ionic.repeat * g_ionic.repeat;
            const int ions  = static_cast<int>(crystal.sites.size()) * cells;
            ImGui::TextDisabled("%d ions (%d cell%s)  ->  1 draw call",
                                ions, cells, cells == 1 ? "" : "s");

            const std::vector<data::NeighborShell> shells =
                data::neighborShells(crystal, 0, 1);
            if (!shells.empty() && !crystal.sites.empty())
            {
                const data::CrystalSite& center = crystal.sites[0];
                std::string others;
                for (const data::NeighborKind& kind : shells[0].kinds)
                {
                    if (!others.empty()) others += " / ";
                    others += chemistry::ionLabel(kind.element, kind.charge);
                }
                ImGui::TextDisabled("nearest %s - %s  %.0f pm  x%d",
                                    chemistry::ionLabel(center.element,
                                                      center.charge).c_str(),
                                    others.c_str(),
                                    shells[0].distancePm, shells[0].count);
            }
        }
    }
    ImGui::Spacing();
}

void drawOrbitalBlock()
{
    // 第 18 天：轨道形状。放在控制面板里而不是新开窗口——
    // 屏幕上已经有面板 + 周期表 + 能级图，再加窗口只会互相遮挡。
    // 第 41 天：亚层列表来自当前原子的引擎结果（和能级图同一份数据）。
    drawOrbitalControls(g_orbital, g_configEngine, g_atom.z, g_atom.charge);
    ImGui::Spacing();
}

void drawCloudBlock(const orbital::CloudStats& stats)
{
    // 第 20 天：电子云。同样是一段折叠区，和轨道形状各管各的。
    drawCloudControls(g_cloud, stats);
    ImGui::Spacing();
}

void drawAnimationBlock()
{
    ImGui::TextColored(ImVec4(0.55f, 0.80f, 1.0f, 1.0f), "ANIMATION");
    ImGui::Separator();
    ImGui::Checkbox("Auto rotate", &g_ui.autoRotate);
    if (g_ui.autoRotate)
        ImGui::SliderFloat("Speed", &g_ui.rotateSpeed, 0.0f, 3.0f, "%.2f rad/s");
    ImGui::Spacing();
}

void drawLightingBlock()
{
    if (ImGui::CollapsingHeader("LIGHTING", ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGui::SliderFloat("Ambient",    &g_ui.ambientStrength,  0.00f, 1.00f,  "%.2f");
        ImGui::SliderFloat("Specular",   &g_ui.specularStrength, 0.00f, 2.00f,  "%.2f");
        ImGui::SliderFloat("Shininess",  &g_ui.shininess,        1.00f, 256.0f, "%.0f");
        ImGui::SliderFloat("Fill light", &g_ui.fillStrength,     0.00f, 2.00f,  "%.2f");

        if (ImGui::Button("Reset lighting"))
        {
            g_ui.ambientStrength  = 0.35f;
            g_ui.specularStrength = 0.55f;
            g_ui.shininess        = 64.0f;
            g_ui.fillStrength     = 1.0f;
        }
    }
}

void drawBackgroundBlock()
{
    if (ImGui::CollapsingHeader("BACKGROUND"))
    {
        ImGui::ColorEdit3("Color", g_ui.bgColor);
        if (ImGui::Button("Reset background"))
        {
            g_ui.bgColor[0] = 0.08f;
            g_ui.bgColor[1] = 0.08f;
            g_ui.bgColor[2] = 0.13f;
        }
    }
}

void drawLegendBlock()
{
    if (ImGui::CollapsingHeader("ELEMENT LEGEND", ImGuiTreeNodeFlags_DefaultOpen))
    {
        for (const auto& el : g_app.elements)
        {
            const ElementStyle st = getElementStyle(el);
            const ImVec4 col(st.color.r, st.color.g, st.color.b, 1.0f);

            ImGui::ColorButton(("##swatch_" + el).c_str(),
                               col,
                               ImGuiColorEditFlags_NoTooltip |
                               ImGuiColorEditFlags_NoDragDrop,
                               ImVec2(20.0f, 20.0f));
            ImGui::SameLine();
            ImGui::Text("%-3s  ball %.2f   vdW %.2f",
                        el.c_str(), st.ballRadius, st.vdwRadius);
        }
    }
}

void drawKeyboardBlock()
{
    if (ImGui::CollapsingHeader("KEYBOARD & MOUSE", ImGuiTreeNodeFlags_DefaultOpen))
    {
        const auto row = [](const char* keys, const char* what)
        {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextDisabled("%s", keys);
            ImGui::TableNextColumn();
            ImGui::TextDisabled("%s", what);
        };

        if (ImGui::BeginTable("##keys", 2, ImGuiTableFlags_SizingFixedFit))
        {
            ImGui::TableSetupColumn("key",    ImGuiTableColumnFlags_WidthFixed, 78.0f);
            ImGui::TableSetupColumn("action", ImGuiTableColumnFlags_WidthStretch);

            row("Drag LMB",   "rotate view");
            row("Click",      "select atom");
            row("Shift+Click", "add a 2nd atom");
            row("Scroll",     "zoom");
            row("Esc",        "clear selection / quit");
            row("Space",      "ball-and-stick / space-filling");
            row("Tab",        "show / hide this panel");
            row("P",          "periodic table");
            row("L",          "energy levels");
            row("O",          "orbital shape (s / p / d)");
            row("C",          "electron cloud");
            row("V",          "2D / 3D atom view");
            row("A",          "3D atom model (nucleus + shells)");
            row("N",          "nucleus only");
            row("E",          "electron shells only");
            row("I",          "ionic crystal (NaCl ...)");
            row("+ / -",      "ion charge +1 / -1");
#ifndef __EMSCRIPTEN__
            row("Ctrl+O",     "open file");
            row("Drop file",  "open molecule");
#endif

            ImGui::EndTable();
        }
    }
}

// 控制面板内容：legacy 窗口 wrapper 与 Properties 编辑器共用同一批区块。
void drawControlPanelContent(const orbital::CloudStats& stats)
{
    drawMoleculeBlock();
    drawSelectionBlock();
    drawDisplayBlock();
    drawAtomModelBlock();
    drawIonicBlock();
    drawOrbitalBlock();
    drawCloudBlock(stats);
    drawAnimationBlock();
    drawLightingBlock();
    drawBackgroundBlock();
    drawLegendBlock();
    ImGui::Spacing();
    ImGui::Separator();
    drawKeyboardBlock();
}

}   // namespace

// ==================== 控制面板（legacy 窗口 wrapper） ====================
void drawControlPanel(const orbital::CloudStats& stats)
{
    ImGui::SetNextWindowPos(ImVec2(10.0f, 10.0f),  ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(340.0f, 0.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowBgAlpha(0.90f);

    if (ImGui::Begin("Control Panel", &g_ui.showPanel))
        drawControlPanelContent(stats);
    ImGui::End();
}

// ==================== Properties 编辑器（W1-07：rect 内绘制） ====================
void drawPropertiesEditor(const app::Rect& rect, EditorInstanceState& instance, const EditorDrawEnv& env)
{
    (void)instance;   // 控件状态都在共享 app_state / g_ui / 面板全局里
    if (rect.w <= 0.0f || rect.h <= 0.0f) return;

    ImGui::SetCursorScreenPos(ImVec2(rect.x, rect.y));
    ImGui::PushClipRect(ImVec2(rect.x, rect.y), ImVec2(rect.x + rect.w, rect.y + rect.h), true);

    static const orbital::CloudStats kZeroStats{};
    drawControlPanelContent(env.cloudStats ? *env.cloudStats : kZeroStats);

    ImGui::PopClipRect();
}


// ==================== 3D 标签 ====================
namespace
{
// W1-08：标签绘制共用实现。rect 是 View3D 内容矩形（逻辑像素）；
// 局部像素坐标由 picking::worldToScreen 用 rect 宽高算出，再平移到屏幕坐标，
// 并裁剪到 rect 内（不溢出到相邻编辑器）。
void drawAtomLabelsImpl(const app::Rect& rect, const glm::mat4& view, const glm::mat4& projection)
{
    if (!g_ui.showSelectedLabels && !g_ui.showAllLabels)
        return;

    ImDrawList* fg = ImGui::GetForegroundDrawList();
    if (fg == nullptr) return;
    if (rect.w <= 0.0f || rect.h <= 0.0f) return;

    fg->PushClipRect(ImVec2(rect.x, rect.y), ImVec2(rect.x + rect.w, rect.y + rect.h), true);

    for (int i = 0; i < static_cast<int>(g_app.molecule.atoms.size()); ++i)
    {
        const bool sel = scene::isSelected(i);
        if (!sel && !g_ui.showAllLabels) continue;

        const glm::vec3 wp = scene::atomWorldPos(g_app.molecule.atoms[i]);

        float sx = 0.0f, sy = 0.0f;
        if (!picking::worldToScreen(wp, view, projection,
                                    rect.w, rect.h, sx, sy))
            continue;

        // 视口外（留 60 像素余量）不画：ImGui 不做裁剪，画了也白算
        if (sx < -60.0f || sy < -60.0f ||
            sx > rect.w + 60.0f ||
            sy > rect.h + 60.0f)
            continue;

        char buf[64];
        std::snprintf(buf, sizeof(buf), "%s%d",
                      g_app.molecule.atoms[i].element.c_str(), i + 1);

        const ImVec2 textSize = ImGui::CalcTextSize(buf);
        const float px = rect.x + sx;
        const float py = rect.y + sy;
        const ImVec2 pos(px - textSize.x * 0.5f, py - 30.0f);

        const ImU32 bgCol   = sel ? IM_COL32(60, 45, 10, 230)
                                  : IM_COL32(20, 20, 30, 200);
        const ImU32 textCol = sel ? IM_COL32(255, 220, 120, 255)
                                  : IM_COL32(200, 200, 210, 220);

        fg->AddRectFilled(ImVec2(pos.x - 4.0f, pos.y - 2.0f),
                          ImVec2(pos.x + textSize.x + 4.0f, pos.y + textSize.y + 2.0f),
                          bgCol, 3.0f);

        if (sel)
            fg->AddRect(ImVec2(pos.x - 4.0f, pos.y - 2.0f),
                        ImVec2(pos.x + textSize.x + 4.0f, pos.y + textSize.y + 2.0f),
                        IM_COL32(255, 200, 80, 255), 3.0f);

        fg->AddText(pos, textCol, buf);
    }

    fg->PopClipRect();
}
}   // namespace

void drawAtomLabels(const glm::mat4& view, const glm::mat4& projection)
{
    // legacy 路径：整窗视口（0,0,g_winW,g_winH），与 W0 之前行为一致。
    drawAtomLabelsImpl(app::Rect{0.0f, 0.0f, static_cast<float>(g_winW), static_cast<float>(g_winH)},
                       view, projection);
}

void drawAtomLabelsInRect(const app::Rect& rect, const glm::mat4& view, const glm::mat4& projection)
{
    drawAtomLabelsImpl(rect, view, projection);
}

}   // namespace ui

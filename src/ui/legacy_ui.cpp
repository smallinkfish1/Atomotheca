// src/ui/legacy_ui.cpp
// W1-11：旧 v0.6.0 独立面板路径实现（仅 --legacy-ui 临时回退使用；W2-07 删除）。
#include "ui/legacy_ui.h"

#include "app/app_state.h"
#include "orbital/cloud.h"
#include "ui/atom_view_2d.h"
#include "ui/control_panel.h"
#include "ui/energy_diagram.h"
#include "ui/periodic_table.h"

namespace ui
{

void drawLegacyPanels(const orbital::CloudStats& cloudStats)
{
    if (g_ui.showPanel)
        drawControlPanel(cloudStats);

    // 第 16 天：周期表是独立窗口，跟控制面板的显隐互不影响
    drawPeriodicTable(g_elements, g_configEngine, g_atom, g_periodic);

    // 第 17 天：能级图跟着周期表的选择走（同一个元素、同一个离子）
    if (g_energy.visible && !g_elements.empty())
    {
        if (const chemistry::ElementMeta* current = g_elements.findByZ(g_atom.z))
            drawEnergyDiagram(g_elements, g_configEngine, current->Z, g_atom.charge, g_energy);
    }

    // 第 23 天：2D 玻尔视图
    if (g_atom.view == app::ViewMode::Atom2D)
        drawAtomView2D(g_elements, g_atom);
}

} // namespace ui

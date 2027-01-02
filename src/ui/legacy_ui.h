// src/ui/legacy_ui.h
// W1-11：旧 v0.6.0 独立面板路径（临时隐藏标志 --legacy-ui 使用；W2-07 删除）。
#pragma once

namespace orbital
{
struct CloudStats;
}

namespace ui
{

// 画旧版独立面板（控制面板 / 周期表 / 能级图 / 2D 窗口），逻辑与原 main 中的调用一致。
void drawLegacyPanels(const orbital::CloudStats& cloudStats);

} // namespace ui

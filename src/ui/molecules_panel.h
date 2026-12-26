// src/ui/molecules_panel.h
// 阶段 E（D44）：Molecules 浮层（示例分子列表 + Open + New molecule 占位）。
//
// D44 先做成独立 ImGui 窗口（跟旧面板同样的过渡形态）；
// D47 面板注册表上线后统一套主题壳，内容与入口不变。

#pragma once

#include <string>
#include <vector>

namespace ui
{

struct MoleculesPanelState
{
    bool visible = false;
    bool scanned = false;                 // 目录只扫一次；readdir 不必每帧跑
    std::vector<std::string> samples;     // 已解析的 .mol / .pdb 路径
};

void drawMoleculesPanel(MoleculesPanelState& state);

}   // namespace ui

// src/ui/control_panel.h
// 第 21 天：主控制面板（分子信息 / 选择详情 / 显示开关 / 光照 / 背景 / 图例）
// 以及 3D 原子标签。
//
// 为什么标签也在这儿：它画的是 ImGui 的前景 DrawList，不是 OpenGL ——
// 名字虽然叫「3D 标签」，实际是屏幕空间的文字，属于 UI 层。

#pragma once

#include "app/layout.h"
#include "orbital/cloud.h"
#include "ui/editor_registry.h"

#include <glm/glm.hpp>

namespace ui {

// stats 只用于显示「mean r / r98」两行文字。
// 由调用方从渲染层取来传进来，UI 不需要知道 GPU 资源存在。
void drawControlPanel(const orbital::CloudStats& stats);

// W1-07：Properties 编辑器入口 —— 在给定 rect 内绘制控制面板全部分区（与旧窗口共用同一批区块函数）。
void drawPropertiesEditor(const app::Rect& rect, EditorInstanceState& instance, const EditorDrawEnv& env);

void drawAtomLabels(const glm::mat4& view, const glm::mat4& projection);

// W1-08：在给定 View3D 内容矩形内画 3D 标签（投影换算用矩形宽高，绘制裁剪到 rect 内，
// 不溢出到相邻编辑器；与 render::drawView 的视口矩形/投影一致）。
void drawAtomLabelsInRect(const app::Rect& rect, const glm::mat4& view, const glm::mat4& projection);

}   // namespace ui

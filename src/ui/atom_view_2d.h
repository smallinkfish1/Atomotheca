// src/ui/atom_view_2d.h
// 第 23 天：2D 玻尔视图（Atomotheca 模块第 8 天）。
//
// 画的是「核 + 同心壳层 + 层上均匀分布的电子」，用 ImDrawList 直接画圆，
// 一个三角面都不提交 —— 所以它和 3D 场景完全不共享 GPU 资源。
// 这一点是设计出来的：切 2D / 3D 不该触发任何网格重建。
//
// 它**不**是真实电子云（那是第 20 天的点云），也**不**是 3D 的核与壳层（第 24 天）。
// 三者的关系要写清楚，否则用户会拿玻尔图去质疑点云为什么是模糊的：
//   2D 玻尔图   —— 化学课本的示意图：第几层、每层几个电子
//   3D 壳层     —— 同一份数据的立体版（第 24 天）
//   电子云点云  —— 真正按 |ψ|² 采样的概率分布（第 20 天）
//
// 分层：只依赖 ImGui 与 app/atom_state.h，【不】include <glad/glad.h>。

#pragma once

#include "app/atom_state.h"
#include "app/layout.h"
#include "chemistry/electron_config.h"
#include "chemistry/element_database.h"
#include "ui/editor_registry.h"

namespace ui
{

// 画「Atom (2D)」窗口。
//
// atom 传的是引用：用户在这个窗口里按 + / − 或点 2D/3D 单选按钮时，
// 改的就是唯一那份 AtomState，其它面板下一帧自然跟上。
// 不额外保存任何状态 —— 窗口位置/大小由 ImGui 自己记。
void drawAtomView2D(const chemistry::ElementDatabase& db, app::AtomState& atom);

// W1-07：Schematic2D 编辑器入口 —— 在给定 rect 内绘制 2D 玻尔视图（数据取 env.elements / env.atom）。
void drawSchematic2DEditor(const app::Rect& rect, EditorInstanceState& instance, const EditorDrawEnv& env);

} // namespace ui

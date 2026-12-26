// src/ui/shell.h
// 阶段 E（D43–D45）：Vim 式 Shell —— UI 层的唯一常驻入口。
//
// 没有顶栏、没有侧栏：3D 视口占满整个窗口，底部固定两行
// （32 px 状态栏 + 30 px 命令行）。D44 加启动页；D45 接入 Command 模式输入、
// 命令表执行、Esc 优先级与旧快捷键路由（旧面板仍按原样画出，D47 统一套壳）。
//
// 分层：只依赖 ImGui、主题、app 状态与 action 执行器；不碰 GL / glad。

#pragma once

namespace orbital
{
struct CloudStats;
}

namespace ui
{

// 画 Shell：启动页 / 底部两行 / 面板窗口。
// cloudStats 由 main 从 render::cloudStats() 传入（UI 层不反向依赖 render 层）。
void drawShell(const orbital::CloudStats& cloudStats);

}   // namespace ui

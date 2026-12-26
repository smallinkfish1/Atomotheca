// src/ui/shell.h
// 阶段 E（D43）：Vim 式 Shell —— UI 层的唯一常驻画面。
//
// 没有顶栏、没有侧栏、没有常驻面板：3D 视口占满整个窗口，
// 底部只有两行（32 px 状态栏 + 30 px 命令行）。
//
// 面板浮层、启动页、命令输入在后续 D44–D48 接入；D43 先把骨架画出来：
// 模式固定 Normal，状态栏显示模式块 + 上下文 + 右侧视图信息，
// 命令行行显示 Normal 下的按键提示。
//
// 分层：只依赖 ImGui、主题与全局状态（只读），不碰 GL / glad。

#pragma once

namespace ui
{

// 画底部状态栏与命令行（全屏无边框覆盖层，不拦截鼠标 / 键盘）。
// 位置与宽度每帧由 io.DisplaySize 推导，不写死窗口坐标。
void drawShell();

}   // namespace ui

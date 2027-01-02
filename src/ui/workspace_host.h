// src/ui/workspace_host.h
// W1-04：完整工作台宿主（顶栏工作区标签 + 区域树 + 区域头菜单 + 分隔条 + 区域输入路由）。
// 状态自持于 workspace_host.cpp（不往 app_state.h 加全局）；不 include glad / GLFW / GL。
// W1-04 期间仍由隐藏标志 --w0-prototype 进入；W1-11 再切为默认。
#pragma once

#include "app/layout.h"

namespace ui
{

// 画一帧工作台宿主（顶栏 28 px + 当前工作区区域 + 分隔条）。
// outViewport 非空时写入本帧 View3D 的内容矩形（逻辑像素，屏幕坐标）；没有 View3D 时不动它。
// 返回本帧是否存在 View3D 区域。
bool drawWorkspaceHost(app::Rect* outViewport);

} // namespace ui

// src/ui/workspace_host.h
// W0 原型（--w0-prototype）：最小 Blender 式工作台宿主。
// 仅原型模式使用，不进入默认（无标志）路径；原型状态自持于 workspace_host.cpp，
// 不往 app_state.h 新增全局。不 include glad / GLFW / GL（仅 ImGui + app/layout.h）。
#pragma once

#include "app/layout.h"

namespace ui
{

// 画原型宿主（全屏无装饰窗口 + 顶部 28 px 顶栏 + layout 区域 + 分隔条 + 区域菜单）。
// outViewport 非空时写入本帧 View3D 的内容矩形（逻辑像素，屏幕坐标）；没有 View3D 时不动它。
// 返回本帧是否存在 View3D 区域。
bool drawWorkspacePrototype(app::Rect* outViewport);

} // namespace ui

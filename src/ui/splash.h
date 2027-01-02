// src/ui/splash.h
// W1-10：启动 Splash 浮层（可关闭；无显式分子参数时由 host 在启动时显示）。
#pragma once

#include "app/layout.h"

namespace ui
{

// 画 Splash 浮层（覆盖整窗，居中卡片）：标题/版本、示例分子、Open...、About、Close。
// 点击示例/Open 成功、Close、Esc 或点击浮层外 → 关闭；返回 true 表示仍保持打开。
// 由 host 在帧尾调用（宿主 End 之后）；不占布局区域。
bool drawSplashOverlay(const app::Rect& windowRect);

} // namespace ui

// src/ui/viewport_rect.h
// W0 T2-03：视口坐标换算纯函数（逻辑像素 ↔ 帧缓冲像素 / 视口局部坐标）。
// 不依赖 ImGui / GLFW / glad / GL；可无窗口单测（tests/test_viewport.cpp）。
#pragma once

#include "app/layout.h"

#include <algorithm>
#include <cmath>

namespace ui
{

// 帧缓冲像素矩形（GL 约定：原点左下）。
struct RectPx
{
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;
};

// 逻辑 UI 矩形（左上原点）→ 帧缓冲像素矩形（左下原点，含 Y 翻转与 HiDPI scale）。
// 出界部分被 clamp 到 [0, fbW] × [0, fbH]；非法输入返回全 0。
inline RectPx logicalRectToFramebuffer(const app::Rect& logical, int fbW, int fbH,
                                       float scaleX, float scaleY)
{
    RectPx out;
    if (fbW <= 0 || fbH <= 0 || scaleX <= 0.0f || scaleY <= 0.0f) return out;

    auto toPx = [](float v) { return static_cast<int>(std::lround(v)); };
    const int x0 = std::clamp(toPx(logical.x * scaleX), 0, fbW);
    const int x1 = std::clamp(toPx((logical.x + logical.w) * scaleX), 0, fbW);
    const int y0 = std::clamp(toPx(logical.y * scaleY), 0, fbH);
    const int y1 = std::clamp(toPx((logical.y + logical.h) * scaleY), 0, fbH);

    out.x = x0;
    out.y = fbH - y1;   // 左上逻辑 y0..y1 → GL 左下 (fbH - y1)..(fbH - y0)
    out.w = x1 - x0;
    out.h = y1 - y0;
    return out;
}

// 全局鼠标坐标 → 视口局部坐标（逻辑像素，用于拾取/局部输入判定）。
// 视口边界：左/上含、右/下不含；在视口外返回 false（不写 out）。
inline bool viewportLocalPoint(const app::Rect& viewport, float mouseX, float mouseY,
                               float* outLocalX, float* outLocalY)
{
    if (viewport.w <= 0.0f || viewport.h <= 0.0f) return false;
    if (mouseX < viewport.x || mouseX >= viewport.x + viewport.w ||
        mouseY < viewport.y || mouseY >= viewport.y + viewport.h)
        return false;
    if (outLocalX) *outLocalX = mouseX - viewport.x;
    if (outLocalY) *outLocalY = mouseY - viewport.y;
    return true;
}

} // namespace ui

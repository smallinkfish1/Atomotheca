// src/ui/theme_min.h
// W1-03：最小 6 色主题常量（W3-01 替换为完整 ui/theme.*）。
// 纯常量，不依赖 ImGui / GL；颜色为 [0,1] 线性 RGB 三分量。
#pragma once

namespace ui
{

struct ThemeColor
{
    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;
};

struct ThemeMin
{
    ThemeColor background;   // 应用底色（3D 视口清屏 / 空区域）
    ThemeColor panel;        // 面板 / 区域底色
    ThemeColor text;         // 主文字
    ThemeColor textMuted;    // 弱文字 / 占位
    ThemeColor selected;     // 选中 / 活动区域高亮
    ThemeColor error;        // 错误 / 无效操作
};

inline constexpr ThemeMin kThemeMin = {
    {0.098f, 0.098f, 0.118f},   // background
    {0.153f, 0.153f, 0.180f},   // panel
    {0.918f, 0.918f, 0.941f},   // text
    {0.560f, 0.560f, 0.600f},   // textMuted
    {0.247f, 0.443f, 0.718f},   // selected
    {0.859f, 0.314f, 0.294f},   // error
};

} // namespace ui

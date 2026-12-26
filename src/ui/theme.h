// src/ui/theme.h
// 阶段 E（D43）：Vim 式 Shell 的统一视觉主题。
//
// 色板、尺寸与样式只在这里定义一次 —— 以前每个面板各自写 IM_COL32，
// 换成 Vim Shell 后会出现同一块蓝有好几种。主题只负责「长什么样」，
// 不持有状态，也不碰 GL（ImGui 自己的顶点数据在 render 层提交）。
//
// 分层：只依赖 ImGui，不 include glad / GLFW。

#pragma once

#include <imgui.h>

namespace ui::theme
{

// ==================== 尺寸（Vim UI 计划 §3.3 / §5）====================
constexpr float kStatusBarH  = 32.0f;
constexpr float kCommandLineH = 30.0f;
constexpr float kPanelTitleH = 30.0f;
constexpr float kPadX        = 12.0f;

// ==================== 色板（Vim UI 计划 §3.1）====================
// ImGui 颜色是 0xAABBGGRR（小端 RGBA）；这个函数只在这里拆一次位。
constexpr ImU32 rgba(int r, int g, int b, int a = 255)
{
    return (static_cast<ImU32>(a) << 24) | (static_cast<ImU32>(b) << 16) |
           (static_cast<ImU32>(g) << 8) | static_cast<ImU32>(r);
}

inline constexpr ImU32 kBgCenter    = rgba(13, 17, 24);       // #0D1118
inline constexpr ImU32 kBgEdge      = rgba(9, 12, 17);        // #090C11
inline constexpr ImU32 kPanelBg     = rgba(16, 21, 29, 244);  // rgba(16,21,29,.955)
inline constexpr ImU32 kTitleBg     = rgba(27, 37, 51);       // #1B2533
inline constexpr ImU32 kBorder      = rgba(45, 58, 75);       // #2D3A4B
inline constexpr ImU32 kDivider     = rgba(38, 49, 63);       // #26313F

inline constexpr ImU32 kText        = rgba(219, 229, 240);    // #DBE5F0
inline constexpr ImU32 kSubText     = rgba(159, 176, 197);    // #9FB0C5
inline constexpr ImU32 kWeakText    = rgba(107, 124, 145);    // #6B7C91
inline constexpr ImU32 kHintText    = rgba(78, 95, 116);      // #4E5F74
inline constexpr ImU32 kWave        = rgba(51, 65, 84);       // #334154 启动页 ~ 列

inline constexpr ImU32 kAccentCyan  = rgba(95, 211, 192);     // #5FD3C0
inline constexpr ImU32 kAccentAmber = rgba(242, 166, 90);     // #F2A65A
inline constexpr ImU32 kErrorRed    = rgba(224, 108, 117);    // #E06C75
inline constexpr ImU32 kSuccessGreen = rgba(152, 195, 121);   // #98C379
inline constexpr ImU32 kInfoBlue    = rgba(98, 169, 255);     // #62A9FF

// 模式块底色：Startup / Normal / Command / Edit
inline constexpr ImU32 kModeStartup = rgba(60, 77, 99);       // #3C4D63
inline constexpr ImU32 kModeNormal  = rgba(45, 95, 143);      // #2D5F8F
inline constexpr ImU32 kModeCommand = rgba(138, 100, 32);     // #8A6420
inline constexpr ImU32 kModeEdit    = rgba(44, 107, 69);      // #2C6B45

// Shell 底部两行：状态栏略亮于命令行，靠 1 px 分隔线区分。
inline constexpr ImU32 kStatusBg    = rgba(14, 19, 27, 247);
inline constexpr ImU32 kCommandBg   = rgba(10, 14, 20, 250);
inline constexpr ImU32 kSelectedBg  = rgba(23, 52, 58);       // #17343A 选中条
inline constexpr ImU32 kActiveFill  = rgba(35, 90, 85);       // #235A55 激活按钮

// ==================== 通用绘制 ====================
ImVec4 toVec4(ImU32 col);

// 把色板与方角 / 细边框写进 ImGui 全局样式（只在启动时调用一次）。
// 字体：计划 Q2 待确认（默认 JetBrains Mono，备选内置 ProggyClean）；
// 当前仓库未带字体文件，先用内置 ASCII 字体，加载字体时只需在这里补一行。
void applyTheme();

// 模式块：填底色 + 居中显示 `-- NORMAL --`（文字一律白色）。
void drawModeBlock(ImDrawList* dl, ImVec2 min, ImVec2 max,
                   ImU32 bg, const char* label);

}   // namespace ui::theme

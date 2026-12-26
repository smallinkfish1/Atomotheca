// src/app/mode.h
// 阶段 E（D45）：模式状态机与 Esc 优先级（纯逻辑，不碰 ImGui / GLFW / GL）。
//
// 模式只有四个：Startup / Normal / Command / Edit（Edit 是阶段 G 的编辑器，
// 阶段 E 只保留枚举值，不进 Edit）。浮层（Output / 面板 / 选择器）不是模式，
// 是 Normal / Startup 之上的叠层。
//
// Esc 判定顺序（Vim UI 计划 §4.5，命中即停）：
//   1. Command 输入中         → 先关补全列表；没有补全则取消输入，回上一个模式
//   2. 选择器 / Output 打开   → 关闭最上层浮层
//   3. 有面板打开             → 关闭最上层面板
//   4. 有原子选中             → 取消选中（保留旧行为）
//   5. Edit 模式              → 回 Normal
//   6. Normal                 → 打开 Panels & Views 选择器
//   7. Startup                → 无操作
//
// 为什么做成纯函数：D45 没有窗口也能在 tests/test_mode.cpp 里逐条断言优先级；
// shell 只负责按返回的 EscAction 改状态，不再在按键回调里写 if/else 迷宫。

#pragma once

namespace app
{

enum class Mode : int
{
    Startup = 0,
    Normal  = 1,
    Command = 2,
    Edit    = 3
};

// Esc 按下去之后「该做什么」。名字既是决定，也是 shell 层的执行清单。
enum class EscAction : int
{
    None = 0,         // 无动作（Startup）
    CloseCompletion,  // Command：只关补全列表，留在 Command
    CancelCommand,    // Command：取消输入，回 commandReturn
    CloseOverlay,     // 关闭最上层浮层（Output / 选择器；D46–D47 接线）
    ClosePanel,       // 关闭最上层普通面板
    ClearSelection,   // 取消原子选中
    ExitEdit,         // Edit -> Normal（阶段 G 接线）
    OpenSwitcher      // Normal -> 打开 Panels & Views 选择器
};

// 当前画面状态的快照。字段都是调用方从全局状态读出来的 bool，不复制任何容器。
struct EscContext
{
    Mode mode           = Mode::Normal;
    bool completionOpen = false;   // Command 的补全候选列表正在显示
    bool overlayOpen    = false;   // Output / 选择器（D46–D47）
    bool panelOpen      = false;   // 任意普通面板可见（D45 先接旧面板）
    bool hasSelection   = false;   // g_selected 非空
};

EscAction decideEsc(const EscContext& ctx);

const char* modeName(Mode mode);   // "Startup" / "Normal" / "Command" / "Edit"

}   // namespace app

// src/ui/startup.h
// 阶段 E（D44）：启动页（无文件参数启动 / 从 Normal 返回时的欢迎屏）。
//
// 启动页只负责「画 + 交互得到动作」：它不直接改模式 / 面板 / 场景，
// 由 shell 把返回的 StartupAction 落到 ShellState 与场景上。
// 为什么动作要返回而不是在这里直接改状态：以后 D45 的命令表也会产生同类
// 动作（打开周期表 / 打开 Molecules / 返回启动页），入口必须能复用。

#pragma once

struct ImDrawList;

namespace ui
{

enum class StartupAction
{
    None,
    PeriodicTable,
    Molecules,
    IonicCrystal,
    Settings,
    Help,
    Command,
};

// 在 dl 上画整张启动页（~ 列 / 大标题 / 5 项菜单 / 键位提示），
// 并处理 j/k、Enter、1–5、: 与鼠标悬停/点击。
// cursor 由 ShellState::startupIndex 传入传回，是唯一跨帧的启动页状态。
StartupAction drawStartup(ImDrawList* dl, float width, float height, int& cursor);

}   // namespace ui

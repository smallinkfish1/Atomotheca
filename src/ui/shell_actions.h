// src/ui/shell_actions.h
// 阶段 E（D45）：把 app::CommandAction 落到全局状态上的副作用执行器。
//
// 为什么从 shell.cpp 拆出来：
//   1. shell.cpp 只管画底部两行与模式切换，行数预算 ≤ 420；
//   2. 命令动作的副作用（开文件 / 开面板 / 改电荷 / 切视图）集中在这里，
//      和 app/command 的纯逻辑一一对应，便于核对「命令表里的每个动作都有人接」。
//
// D45 的过渡接线：面板仍是旧独立窗口（control / periodic / levels / molecules），
// panelOrder 只是「最近打开顺序」，供 :close 与 Esc 关最上层；D47 面板注册表上线后
// 这一组函数整体由 panel_registry 取代。

#pragma once

#include "app/command.h"
#include "app/mode.h"

#include <string>

namespace ui::shell_actions
{

// 打开 / 切换可见面板（旧窗口），并维护 panelOrder。
void openPanel(const std::string& id);
void togglePanel(const std::string& id);   // 旧快捷键 Tab / P / L 用
void notifyPanelOpened(const std::string& id);
void notifyPanelClosed(const std::string& id);
void syncPanelOrder();

bool anyPanelOpen();
void closeTopPanel();
void closeOtherPanels();

// 执行一条命令动作：成功返回 true，并写 message（可为空）；
// 失败返回 false，message 是 "E: ..." 错误。nextMode 可能被改成 Normal / Startup。
bool applyCommandAction(const app::CommandAction& action, app::Mode& nextMode,
                        std::string& message);

}   // namespace ui::shell_actions

// src/ui/command_line.h
// 阶段 E（D45）：Command 模式的命令行输入状态、按键处理与补全弹窗。
//
// 为什么单独一个文件：shell.cpp 只负责「什么时候进入 / 离开 Command、执行结果怎么落地」；
// 输入缓冲、光标、Tab 补全循环、历史（最近 100 条，进程内不落盘）都在这里。
// 状态很小，直接作为 ShellState::commandLine 的一员（不另建全局）。

#pragma once

#include <cstddef>
#include <string>
#include <vector>

struct ImDrawList;

namespace ui
{

struct CommandLineState
{
    std::string              buffer;          // `:` 之后的文本
    std::vector<std::string> history;         // 已执行的命令行（旧 → 新），最多 100 条
    int                      historyPos = -1; // -1 = 正在编辑新行；否则 history 下标
    std::string              draft;           // 浏览历史前暂存的当前输入
    std::vector<std::string> candidates;      // 补全候选（>1 时显示弹窗）
    int                      candidateIndex = -1;
    std::size_t              candidateStart = 0;  // 补全替换的起始下标
};

enum class CommandLineEvent
{
    None,
    Submit,   // Enter：把 buffer 交给 shell 执行
    Cancel    // Esc 且没有补全弹窗：退出 Command，回上一个模式
};

// 进入 Command / 每次提交后清空输入与补全，但保留历史。
void resetCommandLine(CommandLineState& st);

// 执行成功的一行压入历史（相邻重复不重复记；上限 100）。
void pushCommandHistory(CommandLineState& st, const std::string& line);

// 处理 Command 模式这一帧的键盘输入（字符从 ImGui 的 InputQueueCharacters 取）。
// edited 若非空：本帧输入缓冲 / 历史位置发生过变化（shell 用它清掉旧错误消息）。
CommandLineEvent handleCommandLineInput(CommandLineState& st, bool* edited = nullptr);

// 在底部命令行行里画 `:` + 输入文本 + 光标，以及上方的补全弹窗（最多 8 行）。
void drawCommandInput(ImDrawList* dl, float width, float height, float textH,
                      const CommandLineState& st);

}   // namespace ui

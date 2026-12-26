// src/app/cli.h
// 第 21 天：命令行解析从 main() 里抽出来。
//
// 抽出去的理由很实在：main() 原本 600 行，其中 300 行是「--dump 系列」——
// 解析参数、加载数据库、打印 ASCII、return。这些和窗口、GL、ImGui 一点关系都没有，
// 却挤在同一个函数里，导致「main 到底干了什么」完全看不出来。
//
// 现在 main() 只剩：窗口 → ImGui → 主循环 → 清理。

#pragma once

#include <string>

namespace cli {

struct Options
{
    // 空 = 命令行没给文件：桌面版进入启动页（D44 起），不再默认加载甲烷。
    std::string moleculePath;

    // --help / --version / --dump* 这类「打印完就退出」的分支已经执行完毕。
    // main 看到 true 直接 return exitCode，不要再去开窗口。
    bool exitNow  = false;
    int  exitCode = 0;
};

// 解析 argv。副作用：会加载元素数据库（--dump* 需要它），并按原有格式打印摘要行。
// 桌面版才需要调用；Web 没有命令行参数，用默认构造的 Options 即可。
Options parse(int argc, char** argv);

}   // namespace cli

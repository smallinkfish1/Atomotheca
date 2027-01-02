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
    std::string moleculePath = "assets/methane.mol";

    // --help / --version / --dump* 这类「打印完就退出」的分支已经执行完毕。
    // main 看到 true 直接 return exitCode，不要再去开窗口。
    bool exitNow  = false;
    int  exitCode = 0;

    // W0 原型：隐藏标志 --w0-prototype（不写进 --help；W1-11 起新工作台已是默认，保留作兼容隐藏参数）。
    bool prototype = false;

    // W1-11：临时隐藏回退开关 --legacy-ui（旧 v0.6.0 独立面板界面；W2-07 删除；不写进 --help）。
    bool legacyUi = false;

    // W1-10：命令行是否显式给了分子文件路径（新工作台据此决定启动时是否显示 Splash）。
    bool explicitFile = false;
};

// 解析 argv。副作用：会加载元素数据库（--dump* 需要它），并按原有格式打印摘要行。
// 桌面版才需要调用；Web 没有命令行参数，用默认构造的 Options 即可。
Options parse(int argc, char** argv);

}   // namespace cli

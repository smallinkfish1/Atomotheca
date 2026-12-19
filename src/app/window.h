// src/app/window.h
// 第 27 天：窗口与 ImGui 的生命周期（从 main.cpp 搬出，行为逐字不变）。
//
// 为什么单独一个文件：
//   main.cpp 在 D26 之后涨到 412 行，其中近 100 行是「GLFW 初始化失败怎么解释」
//   「ImGui 怎么开关上下文」这类只写一次、与每帧调度无关的样板。
//   搬到 app/window 之后 main 回到 ≤300 行（§10.1 的阶梯），
//   也不需要在 main 里同时理解 GLFW 和 ImGui 两套后端。
//
// 分层：本文件不调用任何 gl*（GLFW_INCLUDE_NONE 阻止 glfw3.h 拉进 GL 头），
//       glad 仍只出现在 main.cpp / shader.h / render/renderer.cpp 三处。

#pragma once

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <string>

namespace app
{

// 初始化 GLFW、创建 OpenGL 3.3 Core 窗口、设为 current 并打开垂直同步。
// 失败返回 nullptr，并把多行英文诊断（不含 "[error] " 前缀）写进 *error。
GLFWwindow* createMainWindow(std::string* error);

// 初始化 ImGui 上下文和 GLFW / OpenGL3 两个后端（含 Web 的 canvas 尺寸分支）。
void initImGui(GLFWwindow* window);

// 退出清理：ImGui 两个后端 + 上下文 + 销毁窗口 + 终止 GLFW。
// 初始化失败与正常退出共用 —— 少写一行的泄漏只在 valgrind 里看得出来。
void destroyWindow(GLFWwindow* window);

// 窗口模式预加载三个数据库（元素 / 晶体 / 跃迁）。
// 桌面走 cli.cpp（带「element database: N elements」那行汇总），
// Web 没有命令行参数，由这里加载；失败只打 [error]，不退出。
void preloadDatabases();

} // namespace app

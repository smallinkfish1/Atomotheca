// src/app/input.h
// 第 21 天：输入相关的 GLFW 回调集中在这里。
//
// 为什么单独一层：回调是「事件 → 改状态」，它不该知道怎么画。
// 以前它和渲染、面板混在 2200 行里，想知道「按 O 到底改了什么」
// 得先跳过 800 行描边代码。现在这里只做一件事：改状态。

#pragma once

struct GLFWwindow;

namespace input {

// 注册全部输入回调（鼠标 / 滚轮 / 键盘 / 文件拖拽）。
// 帧缓冲尺寸回调留在 main.cpp —— 它要直接调 glViewport，是渲染的事。
void attach(GLFWwindow* window);

}   // namespace input

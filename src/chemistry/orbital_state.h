// src/chemistry/orbital_state.h
// 第 28 天：一个空间轨道（磁量子数 + 两个自旋方向）的占据状态。
//
// 纯 POD，无任何依赖：不 include glad / GLFW / ImGui / glm。
// 分层：chemistry/ 是纯化学规则层，换渲染后端或跑无窗口测试时都能直接编译。

#pragma once

namespace chemistry
{

struct OrbitalState
{
    int  ml       = 0;      // 磁量子数：-l .. +l
    bool spinUp   = false;  // 上箭头
    bool spinDown = false;  // 下箭头
};

} // namespace chemistry

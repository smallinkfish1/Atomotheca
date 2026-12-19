// src/scene/sphere_instance.h
// 第 25 天：从 atom_scene 里提出来的「一个球实例」。
//
// 提出来的原因：今天的晶体场景（ionic_scene）也要吐球，而球心 + 半径 + 颜色的
// 表示只有一种 —— 渲染层按 sizeof(SphereInstance) 和 offsetof 绑顶点属性，
// 如果两个场景各定义一份「看起来一样」的结构，总有一天会只改一边的字段顺序。
//
// 注意：这不是计划里说的 `scene/draw_item.h`（MeshId / DrawItem / DrawLayer）。
// 那个抽象现在仍然不该做 —— 全项目只有「球」一种 mesh，晶体线框要等 D28，
// 只写一种情况的抽象必然要重写。这里只把「已经在用的那一个结构」放到共用位置。
//
// 依赖：glm。不碰 GL、不碰 ImGui。

#pragma once

#include <glm/glm.hpp>

namespace scene
{

// 一个球实例。核子、电子、离子共用同一种表示，所以它们能进同一个 draw call。
//
// ★ 字段布局是渲染层的约定（renderer.cpp 里按偏移取属性），改这里必须同步改那边：
//   offsetof(centerRadius) → 顶点属性 2（vec4：xyz 球心，w 半径）
//   offsetof(color)        → 顶点属性 3（vec3）
//   两个属性的 divisor 都是 1（每个实例前进一格）。
struct SphereInstance
{
    glm::vec4 centerRadius { 0.0f, 0.0f, 0.0f, 1.0f };
    glm::vec3 color        { 1.0f };
};

} // namespace scene

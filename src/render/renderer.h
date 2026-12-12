// src/render/renderer.h
// 第 21 天：渲染层的唯一出口。
//
// 以前所有 OpenGL 调用散布在 main.cpp 的 800 行里：初始化、上传网格、
// 三个阶段绘制、释放。现在收进一个 .cpp，对外只暴露「初始化 / 同步 / 画」。
//
// 这样分的好处不是好看，而是可测：
//   - 想知道「到底用了几个 VBO」，只看 renderer.cpp 的 Resources 结构；
//   - 想在别处复用（比如以后做离屏截图），调 init + drawScene 就行；
//   - main.cpp 不再需要知道 GL 的存在（除了清屏与 make current）。

#pragma once

#include "orbital/cloud.h"

#include <glm/glm.hpp>

#include <string>

namespace render {

// 建着色器与网格。需要已有 current 的 OpenGL 上下文。
// 失败时把原因写进 error，调用方负责提示并退出。
bool init(std::string* error);

// 释放全部 GPU 资源（着色器、VAO/VBO/EBO）。
// 必须在销毁 GL 上下文之前调用。
void shutdown();

// 面板参数变了才重新采样点云并上传。
// 逐帧调用是安全的：内部比对四个标量（n / 角向 / 点数 / 种子），
// 没变就立刻返回 —— 采 6 万个点要几十毫秒，绝不能每帧做。
void syncCloud();

// 点云的统计量（<r>、r98 等）。面板要显示真实半径，渲染要按 r98 归一缩放。
const orbital::CloudStats& cloudStats();

// ============================================================
//  三个阶段。调用顺序不能变：不透明 → 点云 → 半透明外壳。
//  renderer 自己不做这个排序，由 main 里的调度器决定（见 renderFrame）。
// ============================================================

// 不透明阶段：原子球 + 键圆柱
void drawMoleculeOpaque(const glm::mat4& view, const glm::mat4& projection,
                        const glm::vec3& lightPos, const glm::vec3& fillLightPos,
                        const glm::vec3& fillColor);

// 点云阶段：几十万个半透明点（不排序，只关深度写入）
void drawCloud(const glm::mat4& view, const glm::mat4& projection);

// 透明阶段：轨道形状外壳（按瓣心从远到近，每瓣分背面/正面两次画）
void drawOrbitals(const glm::mat4& view, const glm::mat4& projection,
                  const glm::vec3& lightPos);

}   // namespace render

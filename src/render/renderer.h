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

// ============================================================
//  第 24 天：3D 玻尔模型（核 + 电子壳层）
//
//  和点云同样的思路：参数没变就不重建 —— 但这里的「参数」是
//  (z, charge, 核开关, 壳层开关, 分子尺度) 五个，重建的是一份实例缓冲。
//
//  绘制分两趟，顺序和轨道/云一致：
//      drawAtomSceneSolid  → 不透明（核子 + 电子球），1 次 draw call
//      drawAtomSceneShells → 半透明（壳层球面），从外到内，每层背面/正面各一趟
// ============================================================

// 元素/电荷/开关/尺度任一变化才重建几何。
void syncAtomScene();

// 不透明批次：核子 + 电子。实例化绘制，核与电子合成一次 draw call。
void drawAtomSceneSolid(const glm::mat4& view, const glm::mat4& projection,
                        const glm::vec3& lightPos, const glm::vec3& fillLightPos,
                        const glm::vec3& fillColor);

// 透明批次：电子壳层。必须不写深度，否则前面的壳会挡掉后面的壳。
void drawAtomSceneShells(const glm::mat4& view, const glm::mat4& projection,
                         const glm::vec3& lightPos);

// ============================================================
//  第 25 天：离子晶体（NaCl 一类的球堆积）
//
//  和原子模型同构：一份实例缓冲 + 共用球网格，1 次 draw call 画完。
//  离子是不透明的，所以只有一批，画在不透明阶段。
//  参数（哪个晶体 / 复制几次 / 球多大 / 分子尺度）没变就不重建。
// ============================================================
void syncIonicScene();

// 不透明批次：全部离子球。实例数由 syncIonicScene() 决定。
void drawIonicSolid(const glm::mat4& view, const glm::mat4& projection,
                    const glm::vec3& lightPos, const glm::vec3& fillLightPos,
                    const glm::vec3& fillColor);

// 透明阶段：轨道形状外壳（按瓣心从远到近，每瓣分背面/正面两次画）
void drawOrbitals(const glm::mat4& view, const glm::mat4& projection,
                  const glm::vec3& lightPos);

// ============================================================
//  第 27 天：从 main.cpp 搬来的上下文与整帧绘制编排
// ============================================================

// 打印程序版本与 GL / GLES 版本（glad 装载成功之后调用）。
void printContextInfo();

// 清屏 + 按「不透明 → 点云 → 半透明」三阶段提交本帧全部绘制。
// 调用方（main）负责相机、ImGui::Render() 与 swap；这里只碰 GL。
// 光照参数由 g_cameraPos / g_ui / g_app.molR 现算，三阶段顺序和 D20–D26 一致。
void drawScene(const glm::mat4& view, const glm::mat4& projection);

// W0 T2-03：把场景画进帧缓冲矩形（像素坐标，GL 左下原点；HiDPI 换算由调用方做）。
// 内部保存/恢复 viewport、scissor、depth mask、blend、cull、depth test，矩形外不绘制；
// 结束后恢复整窗 viewport/scissor，保证随后 ImGui 的 RenderDrawData 不错位。
// 默认路径仍用 drawScene()，此函数只给 --w0-prototype 的非全屏 3D 视口用。
void drawView(int x, int y, int w, int h, int fbW, int fbH,
              const glm::mat4& view, const glm::mat4& projection);

// W0 T2-03：原型没有 3D 视口时用 UI 底色清整帧（同样保存/恢复 viewport/scissor）。
void clearFrame(int fbW, int fbH, float r, float g, float b);

}   // namespace render

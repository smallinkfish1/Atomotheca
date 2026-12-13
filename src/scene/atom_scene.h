// src/scene/atom_scene.h
// 第 24 天：氪原子模型（核 + 电子壳层）的场景构建。
//
// 这一层的职责被刻意压得很窄：**吃数据、吐实例，不碰 OpenGL**。
// 它算的是「有几个球、每个球多大、放在哪、什么颜色」，
// 至于这些球怎么上传显存、怎么排序、怎么开混合，全是 render 的事。
//
// 为什么值得单独一层（而不是塞进 renderer.cpp）：
//   1. 同一份几何要能被 `--dump-atom3d` 打印出来核对。沙箱里 3D 画不出来时，
//      「Fe 的核是 56 个球、壳层是 2 8 14 2」只能靠终端验证；
//   2. 第 26 天的电子跃迁要「让某一层的电子跳一下」，
//      改的是这份数据，不是 GL 调用。
//
// 依赖：orbital（元素数据）+ glm（矩阵/向量）+ data（核布局）。
// 【不】include glad，【不】include ImGui。

#pragma once

#include "orbital/element.h"

#include <glm/glm.hpp>

#include <array>
#include <string>
#include <vector>

namespace scene
{

// 一个球实例。核子和电子共用同一种表示，所以它们能进同一个 draw call。
//
// ★ 字段布局是渲染层的约定（renderer.cpp 里按偏移取属性），改这里必须同步改那边：
//   offsetof(centerRadius) → 顶点属性 2（vec4：xyz 球心，w 半径）
//   offsetof(color)        → 顶点属性 3（vec3）
struct SphereInstance
{
    glm::vec4 centerRadius { 0.0f, 0.0f, 0.0f, 1.0f };
    glm::vec3 color        { 1.0f };
};

// 一层电子壳（半透明球面）。半径按「核外一点 → 最外层」等距分布，
// 和 2D 玻尔视图用的是同一个公式，所以两边的层间距看起来一致。
struct ShellInstance
{
    float     radius    = 0.0f;
    glm::vec3 color     { 1.0f };
    int       electrons = 0;
};

struct AtomScene
{
    std::vector<SphereInstance> solids;   // 不透明批次：核子 + 电子
    std::vector<ShellInstance>  shells;   // 半透明批次：从外到内排好

    int   protons       = 0;
    int   neutrons      = 0;
    int   electrons     = 0;
    float nucleusRadius = 0.0f;           // 世界单位
    float nucleonRadius = 0.0f;
    int   shellCount    = 0;
    std::array<int, 8> shellElectrons {}; // 索引 0 对应 n=1
};

struct AtomSceneParams
{
    float outerRadius    = 1.0f;   // 最外层壳的世界半径（由 app 层按分子尺度给）
    bool  includeNucleus = true;
    bool  includeShells  = true;   // 关掉时壳层球面与层上的电子一起不画
};

// 构建场景。电荷决定电子数与壳层分布，走的是和 2D 视图、
// 周期表详情、--dump-shells 完全相同的 electronsByShell()。
AtomScene buildAtomScene(const orbital::Element& el, int charge,
                         const AtomSceneParams& params);

// 供 `--dump-atom3d` 使用的文本报告。
// 存在的理由和 --dump-shells 一样：把「屏幕上应该看到什么」变成可逐字核对的数字。
//   - 核子数必须等于 （Z, neutronCount），Fe → 26 p + 30 n
//   - 每层电子数必须和 --dump-shells 一模一样
//   - 不透明实例数 = 核子数 + 电子数，对应 1 次 draw call
std::string describeAtomScene(const orbital::Element& el, int charge,
                              const AtomSceneParams& params);

} // namespace scene

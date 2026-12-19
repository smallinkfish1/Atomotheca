// src/scene/ion_species.h
// 第 25 天：一个离子「长什么样」——元素符号 + 电荷 + 真实离子半径 + 颜色。
//
// 为什么单独一个文件：
//   晶体场景（今天）、后面的晶体库（D28–D33）、以及将来的「同一元素不同价态
//   并排比较」，都需要「把 (元素, 电荷) 变成可画的半径和颜色」这一件事。
//   写在 ionic_scene.cpp 里会让 D29 的 crystal_scene 又抄一遍。
//
// 为什么放在 scene/ 而不是 data/（计划里原本写的是 data/ion_species.h）：
//   半径来自 chemistry::ElementMeta::commonIons，颜色来自 cpkColor —— 都要读元素数据库。
//   第 24 天给 data/ 定的规矩是「data → 无」，所以这一层只能放 scene/。
//   已回写 plan2 §0.2。
//
// 依赖：chemistry（元素数据）+ glm（颜色）。不碰 GL、不碰 ImGui。

#pragma once

#include "chemistry/electron_config.h"
#include "chemistry/element_database.h"

#include <glm/glm.hpp>

#include <string>

namespace scene
{

struct IonSpecies
{
    std::string symbol;                 // "Na"
    int         charge = 0;             // +1 / -1
    float       radiusPm = 0.0f;        // Shannon 六配位半径；0 = 数据表里没有
    glm::vec3   color { 1.0f };         // CPK 提亮/压暗后的颜色
    bool        radiusFromTable = false;// false 时调用方要知道这是个估算值

    // "Na+" / "Cl-"（电荷绝对值 1 时不写数字，和 --dump-shells 的写法一致）
    std::string label() const { return chemistry::ionLabel(symbol, charge); }
};

// 从元素记录里取该价态的半径与颜色。
// 电荷不在 commonIons 里时 radiusPm = 0、radiusFromTable = false ——
// 不猜一个「差不多」的数：半径比是这个功能唯一的定量结论，
// 猜出来的数会让「Cl⁻ 明显比 Na⁺ 大」这类判断失去依据。
IonSpecies makeIonSpecies(const chemistry::ElementMeta& element, int charge);

} // namespace scene

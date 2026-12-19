// src/scene/ionic_scene.h
// 第 25 天：离子晶体 → 球实例。
//
// 和 atom_scene 同一个套路：吃数据（Crystal + 元素库）、吐实例（SphereInstance），
// 不碰 GL、不碰 ImGui。所以窗口里画的和 `--dump-crystal` 打印的是同一份数。
//
// 这一层只回答四个问题：
//   1. 每个离子摆在世界的哪个位置（分数坐标 → 笛卡尔 → 按晶胞尺寸缩放）
//   2. 每个离子多大（Shannon 半径，保持 102 : 181 的真实比例）
//   3. 一共几个球（1 个 draw call 能画完）
//   4. 最近邻是谁、多远、几个 —— 这是「这张图对不对」唯一能被机器核对的证据
//
// 显式不做的事（留给阶段 B）：
//   晶格线框、周期边界去重（2×2×2 会在边界上重复画同一颗离子）、多晶体混排。

#pragma once

#include "data/crystal.h"
#include "chemistry/element_database.h"
#include "scene/ion_species.h"
#include "scene/sphere_instance.h"

#include <glm/glm.hpp>

#include <string>
#include <vector>

namespace scene
{

struct IonicSceneParams
{
    float targetRadius = 1.0f;   // 整个晶体占多大（世界单位）：由 app 按分子尺度给
    float radiusScale  = 1.0f;   // 离子半径缩放（面板滑杆）；1 = 真实比例
    int   repeat       = 1;      // 复制几次：1 → 1×1×1，2 → 2×2×2
};

// 一种离子在场景里出现了几次（面板与 dump 共用）。
struct IonicSpeciesCount
{
    IonSpecies species;
    int        count = 0;
};

struct IonicScene
{
    std::vector<SphereInstance> ions;      // 不透明批次：所有离子球

    std::vector<IonicSpeciesCount> species; // 按首次出现顺序聚合

    int   cells         = 1;               // repeat³
    int   siteCount     = 0;               // 实际球数（= 胞内位点数 × cells）
    float worldPerPm    = 0.0f;            // 世界单位 / pm
    float boundingRadius = 0.0f;           // 含离子半径的最大半径（世界单位）

    // 最近邻（周期边界下的第一个壳层）。空晶体时为 0。
    double      nearestPm     = 0.0;
    int         nearestCount  = 0;
    std::string nearestCenter;             // "Na+"
    std::string nearestOthers;             // "Cl-"
};

// 元素符号是否存在、半径是否来自数据表。
// 单独一个函数是因为它必须能**不建场景**就报错：
// 数据文件里写了个不存在的元素，应该在加载阶段就说清楚是 sites[k] 写错了。
bool validateCrystalSpecies(const data::Crystal& crystal,
                            const chemistry::ElementDatabase& elements,
                            std::string* error);

IonicScene buildIonicScene(const data::Crystal& crystal,
                           const chemistry::ElementDatabase& elements,
                           const IonicSceneParams& params);

// `--dump-crystal` 的文本报告。
std::string describeIonicScene(const data::Crystal& crystal,
                               const chemistry::ElementDatabase& elements,
                               const IonicSceneParams& params);

} // namespace scene

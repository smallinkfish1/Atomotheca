// src/scene/ionic_scene.cpp
// 第 25 天：离子晶体几何的构建与报告。
//
// 三步：
//   1. 展开晶胞（replicate）→ 每个位点的笛卡尔坐标（pm）
//   2. 找一个统一的比例，把整块晶体塞进 targetRadius（世界单位）
//   3. 每个位点 → 一个 SphereInstance（球心 + 半径 + 颜色）
//
// 比例只由「位点中心的包围半径」决定，**不含离子半径**。
// 这样面板上调「Ion radius」只会让球变大变小，晶体本身不会跟着缩放 ——
// 否则用户每拖一格滑杆，整个画面都在动，就没法比较大小了。

#include "scene/ionic_scene.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace scene
{
namespace
{

// 数据表里查不到该价态的半径时用的占位值。
// 只是让画面不至于出现「半径为 0 的球」，报告里会标 (estimated)。
constexpr float kFallbackRadiusPm = 120.0f;

IonicSpeciesCount* findCount(std::vector<IonicSpeciesCount>& list,
                             const IonSpecies& species)
{
    for (IonicSpeciesCount& entry : list)
    {
        // 元素符号 + 电荷已经唯一确定了「哪一种离子」
        if (entry.species.symbol == species.symbol &&
            entry.species.charge == species.charge)
            return &entry;
    }
    return nullptr;
}

// 一个壳层的可读写法：只有一种离子时写 "Cl-"，混着两种时写 "Cs+ x3 + Cl- x3"。
std::string shellLabel(const data::NeighborShell& shell)
{
    if (shell.kinds.empty()) return "?";

    if (shell.kinds.size() == 1)
        return orbital::ionLabel(shell.kinds[0].element, shell.kinds[0].charge);

    std::string text;
    for (const data::NeighborKind& kind : shell.kinds)
    {
        if (!text.empty()) text += " + ";
        text += orbital::ionLabel(kind.element, kind.charge) + " x" +
                std::to_string(kind.count);
    }
    return text;
}

// 壳层里所有离子的名字（去重），用于 "nearest: Na+ - Cl-" 那一行
std::string shellSpecies(const data::NeighborShell& shell)
{
    std::string text;
    for (const data::NeighborKind& kind : shell.kinds)
    {
        if (!text.empty()) text += " / ";
        text += orbital::ionLabel(kind.element, kind.charge);
    }
    return text;
}

} // namespace

bool validateCrystalSpecies(const data::Crystal& crystal,
                            const orbital::ElementDatabase& elements,
                            std::string* error)
{
    std::string dummy;
    std::string* err = error ? error : &dummy;
    err->clear();

    for (std::size_t i = 0; i < crystal.sites.size(); ++i)
    {
        const data::CrystalSite& site = crystal.sites[i];
        if (elements.find(site.element) == nullptr)
        {
            *err = "sites[" + std::to_string(i) + "] 的元素 \"" + site.element +
                   "\" 不在元素数据库里";
            return false;
        }
    }
    return true;
}

IonicScene buildIonicScene(const data::Crystal& crystal,
                           const orbital::ElementDatabase& elements,
                           const IonicSceneParams& params)
{
    IonicScene scene;

    const int   repeat      = std::max(params.repeat, 1);
    const float radiusScale = std::max(params.radiusScale, 0.05f);
    const float target      = std::max(params.targetRadius, 1e-3f);

    const std::vector<data::CrystalSite> sites = data::replicate(crystal, repeat);
    scene.cells     = repeat * repeat * repeat;
    scene.siteCount = static_cast<int>(sites.size());
    if (sites.empty()) return scene;

    // ---------- 包围半径（只看位点中心）----------
    // 位点全在原点上的退化情况（只有 1 个位点、frac = 0,0,0）会让除数为 0，
    // 用「最短晶格轴的一半」兜底：那时晶体就是一个球，多大都无所谓，但不能是 inf。
    const double shortestAxis = std::min({ data::length(crystal.a),
                                           data::length(crystal.b),
                                           data::length(crystal.c) });
    double maxExtentPm = 0.0;
    std::vector<glm::vec3> positionsPm;
    positionsPm.reserve(sites.size());

    for (const data::CrystalSite& site : sites)
    {
        const data::Vec3d p = data::cartesian(crystal, site.frac);
        maxExtentPm = std::max(maxExtentPm, data::length(p));
        positionsPm.emplace_back(static_cast<float>(p.x),
                                 static_cast<float>(p.y),
                                 static_cast<float>(p.z));
    }
    if (maxExtentPm <= 1e-6) maxExtentPm = shortestAxis * 0.5;

    scene.worldPerPm = static_cast<float>(target / maxExtentPm);

    // ---------- 每个位点一个球 ----------
    scene.ions.reserve(sites.size());

    float maxWorldRadius = 0.0f;
    float maxCenterDist  = 0.0f;

    for (std::size_t i = 0; i < sites.size(); ++i)
    {
        const orbital::Element* element = elements.find(sites[i].element);
        if (element == nullptr)
        {
            // 正常路径下 validateCrystalSpecies 已经拦住了；这里只是不让它
            // 静默生成一个「没有颜色」的球。
            continue;
        }

        IonSpecies species = makeIonSpecies(*element, sites[i].charge);

        float radiusPm = species.radiusPm;
        if (radiusPm <= 0.0f)
        {
            radiusPm = kFallbackRadiusPm;
            species.radiusPm = radiusPm;
            species.radiusFromTable = false;
        }

        const float worldRadius = radiusPm * radiusScale * scene.worldPerPm;

        SphereInstance inst;
        inst.centerRadius = glm::vec4(positionsPm[i] * scene.worldPerPm, worldRadius);
        inst.color        = species.color;
        scene.ions.push_back(inst);

        maxWorldRadius = std::max(maxWorldRadius, worldRadius);
        maxCenterDist  = std::max(maxCenterDist,
                                  glm::length(positionsPm[i]) * scene.worldPerPm);

        if (IonicSpeciesCount* existing = findCount(scene.species, species))
            ++existing->count;
        else
            scene.species.push_back({ species, 1 });
    }

    scene.boundingRadius = maxCenterDist + maxWorldRadius;

    // ---------- 最近邻 ----------
    // 只看第一个位点：立方晶格里同类位点等价，而 1×1×1 与 2×2×2
    // 的化学环境是同一个（周期边界把缺的邻居补回来了）。
    const std::vector<data::NeighborShell> shells = data::neighborShells(crystal, 0, 1);
    if (!shells.empty())
    {
        const data::CrystalSite& center = crystal.sites[0];
        scene.nearestPm     = shells[0].distancePm;
        scene.nearestCount  = shells[0].count;
        scene.nearestCenter = orbital::ionLabel(center.element, center.charge);
        scene.nearestOthers = shellSpecies(shells[0]);
    }

    return scene;
}

std::string describeIonicScene(const data::Crystal& crystal,
                               const orbital::ElementDatabase& elements,
                               const IonicSceneParams& params)
{
    const IonicScene scene = buildIonicScene(crystal, elements, params);

    std::ostringstream out;
    out << std::fixed << std::setprecision(3);

    // 第一行：名字 + 结构类型 + 这次展开的规模
    out << crystal.name;
    if (!crystal.nameZh.empty()) out << "  (" << crystal.nameZh << ")";
    if (!crystal.structure.empty()) out << "  " << crystal.structure;
    out << "   repeat " << params.repeat << " -> " << scene.cells
        << " cell(s), " << scene.siteCount << " ions\n";

    out << "  lattice     : a " << data::length(crystal.a)
        << "  b " << data::length(crystal.b)
        << "  c " << data::length(crystal.c) << " pm   (orthogonal)\n";

    out << "  sites       : " << crystal.sites.size()
        << " per cell -> " << scene.siteCount << " spheres -> 1 draw call\n";

    out << "  species     :";
    for (const IonicSpeciesCount& entry : scene.species)
    {
        out << "   " << entry.species.label() << " r " << entry.species.radiusPm;
        if (!entry.species.radiusFromTable) out << " (estimated)";
        out << " pm x" << entry.count;
    }
    out << "\n";

    if (scene.nearestCount > 0)
    {
        out << "  nearest     : " << scene.nearestCenter << " - "
            << scene.nearestOthers << "  " << scene.nearestPm
            << " pm x" << scene.nearestCount << "   (periodic boundary)\n";
    }

    out << "  shells      :";
    for (const data::NeighborShell& shell : data::neighborShells(crystal, 0, 3))
        out << "   " << shell.distancePm << " x" << shell.count << " "
            << shellLabel(shell);
    out << "\n";

    out << "  world       : scale " << std::setprecision(6) << scene.worldPerPm
        << " world/pm   (1 world = " << std::setprecision(3)
        << 1.0f / std::max(scene.worldPerPm, 1e-9f) << " pm)\n";
    out << "  bounding    : " << scene.boundingRadius
        << " world   (target " << params.targetRadius << ", radius scale "
        << params.radiusScale << ")\n";

    return out.str();
}

} // namespace scene

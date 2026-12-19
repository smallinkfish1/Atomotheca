// src/data/crystal.cpp
// 第 25 天：晶体几何的纯数学实现。
//
// 三个函数撑起整天的验收：
//   cartesian()      —— 分数坐标 (0.5,0.5,0.5) 到底是离原点多远
//   replicate()      —— 2×2×2 到底该画几个球
//   neighborShells() —— Na⁺ 周围到底有几个 Cl⁻（答案 6，不是胞内可见的 3）

#include "data/crystal.h"

#include <algorithm>
#include <cmath>

namespace data
{

Vec3d operator+(const Vec3d& a, const Vec3d& b)
{
    return Vec3d{ a.x + b.x, a.y + b.y, a.z + b.z };
}

Vec3d operator-(const Vec3d& a, const Vec3d& b)
{
    return Vec3d{ a.x - b.x, a.y - b.y, a.z - b.z };
}

Vec3d operator*(const Vec3d& v, double k)
{
    return Vec3d{ v.x * k, v.y * k, v.z * k };
}

double dot(const Vec3d& a, const Vec3d& b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

double length(const Vec3d& v)
{
    return std::sqrt(dot(v, v));
}

Vec3d cartesian(const Crystal& crystal, const Vec3d& frac)
{
    return crystal.a * frac.x + crystal.b * frac.y + crystal.c * frac.z;
}

Vec3d cartesianShifted(const Crystal& crystal, const Vec3d& frac,
                       int ia, int ib, int ic)
{
    return cartesian(crystal, Vec3d{ frac.x + static_cast<double>(ia),
                                     frac.y + static_cast<double>(ib),
                                     frac.z + static_cast<double>(ic) });
}

std::vector<CrystalSite> replicate(const Crystal& crystal, int repeat)
{
    const int n = std::max(repeat, 1);

    std::vector<CrystalSite> out;
    out.reserve(crystal.sites.size() * static_cast<std::size_t>(n) *
                static_cast<std::size_t>(n) * static_cast<std::size_t>(n));

    // 外层是「胞」，内层是「胞内位点」：这样输出的前 8 个就是原胞本身，
    // 打印出来和 nacl.json 的顺序一致，肉眼看得出没抄错。
    for (int ia = 0; ia < n; ++ia)
    {
        for (int ib = 0; ib < n; ++ib)
        {
            for (int ic = 0; ic < n; ++ic)
            {
                for (const CrystalSite& site : crystal.sites)
                {
                    CrystalSite moved = site;
                    moved.frac.x += static_cast<double>(ia);
                    moved.frac.y += static_cast<double>(ib);
                    moved.frac.z += static_cast<double>(ic);
                    out.push_back(moved);
                }
            }
        }
    }
    return out;
}

std::vector<NeighborShell> neighborShells(const Crystal& crystal,
                                          std::size_t siteIndex,
                                          int maxShells,
                                          double tolerancePm)
{
    std::vector<NeighborShell> shells;
    if (siteIndex >= crystal.sites.size() || maxShells <= 0)
        return shells;

    const CrystalSite& center = crystal.sites[siteIndex];

    // 一条「距离 + 对面是什么离子」的记录。
    struct Entry
    {
        double      distance;
        std::string element;
        int         charge;
    };
    std::vector<Entry> entries;
    entries.reserve(crystal.sites.size() * 27);

    for (std::size_t j = 0; j < crystal.sites.size(); ++j)
    {
        for (int ia = -1; ia <= 1; ++ia)
        {
            for (int ib = -1; ib <= 1; ++ib)
            {
                for (int ic = -1; ic <= 1; ++ic)
                {
                    // 自己和自己（t = 0）不算邻居；自己的周期镜像要算 ——
                    // 「隔了一个晶胞的同一个离子」在晶体里是一个真实的邻居。
                    if (j == siteIndex && ia == 0 && ib == 0 && ic == 0)
                        continue;

                    const Vec3d d = cartesianShifted(crystal, crystal.sites[j].frac,
                                                     ia, ib, ic) -
                                    cartesian(crystal, center.frac);
                    const double dist = length(d);
                    if (dist <= tolerancePm) continue;   // 重合位点（数据写重了）

                    entries.push_back({ dist, crystal.sites[j].element,
                                        crystal.sites[j].charge });
                }
            }
        }
    }

    std::sort(entries.begin(), entries.end(),
              [](const Entry& x, const Entry& y) { return x.distance < y.distance; });

    for (const Entry& e : entries)
    {
        const bool sameShell = !shells.empty() &&
                               std::abs(e.distance - shells.back().distancePm) <= tolerancePm;
        if (!sameShell)
        {
            // 距离跳了一档：开一个新壳层，距离取这一档的第一个值。
            // 同一壳层内的浮点抖动在合并时已经被 tolerancePm 吸收。
            //
            // ★ 「够数了就停」必须放在这里，不能放在循环开头：
            //   放在开头的话，第 maxShells 个壳层刚建出来就退出，
            //   它的 count 永远停在 1（第一版就是这么错的 —— 6 配位打印成 x1）。
            if (static_cast<int>(shells.size()) >= maxShells) break;
            shells.push_back({ e.distance, 0, {} });
        }

        NeighborShell& shell = shells.back();
        ++shell.count;

        auto kind = std::find_if(shell.kinds.begin(), shell.kinds.end(),
                                 [&](const NeighborKind& k)
                                 {
                                     return k.element == e.element && k.charge == e.charge;
                                 });
        if (kind != shell.kinds.end())
            ++kind->count;
        else
            shell.kinds.push_back({ e.element, e.charge, 1 });
    }

    return shells;
}

bool isOrthogonal(const Crystal& crystal, double relTolerance)
{
    const double la = length(crystal.a);
    const double lb = length(crystal.b);
    const double lc = length(crystal.c);

    if (la <= 0.0 || lb <= 0.0 || lc <= 0.0) return false;

    // 用相对量而不是绝对量：晶胞 564 pm 与 1000 pm 下「1 pm 的点积」意义不同，
    // 而「夹角偏离 90° 多少」是同一个标准。
    return std::abs(dot(crystal.a, crystal.b)) <= relTolerance * la * lb &&
           std::abs(dot(crystal.a, crystal.c)) <= relTolerance * la * lc &&
           std::abs(dot(crystal.b, crystal.c)) <= relTolerance * lb * lc;
}

} // namespace data

// src/data/nucleus_layout.cpp
// 第 24 天：核布局的实现。全部是整数与 float 运算，没有随机数、没有时间。

#include "data/nucleus_layout.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numeric>

namespace data
{
namespace
{

// 32 位整数混合。用途只有一处：把「第几个格点」打散成优先级，
// 好让质子和中子在核里交错分布，而不是前 26 个红、后 30 个灰。
//
// 为什么不用 std::hash：标准没规定 std::hash<int> 的实现，
// 换编译器/标准库就可能换顺序 —— 那样「同一个元素每次画出来一样」
// 只在当前这台机器上成立。这几行是自包含的，跨平台逐位一致。
unsigned int mixBits(unsigned int x)
{
    x ^= x >> 16;
    x *= 0x7feb352dU;
    x ^= x >> 15;
    x *= 0x846ca68bU;
    x ^= x >> 16;
    return x;
}

// 六方层堆的格点。
//
// 为什么不摆成简单立方：立方格点的距离有大量重复值（各轴排列组合），
// 排序后相邻位置的关系看起来像「一排排货架」，核会显得很假。
// 六方层堆是等径球最密堆积的一种，投影到屏幕上就是教科书里的核图。
struct GridSite
{
    float        dist = 0.0f;
    float        x    = 0.0f;
    float        y    = 0.0f;
    float        z    = 0.0f;
};

} // namespace

NucleusLayout buildNucleus(int protons, int neutrons)
{
    NucleusLayout out;
    out.protons  = std::max(0, protons);
    out.neutrons = std::max(0, neutrons);

    const int total = out.protons + out.neutrons;
    if (total <= 0) return out;

    // ---------- 1. 铺格点 ----------
    // 每边 9 格 × 9 层 = 729 个，当前数据最大是 Kr（A = 84），
    // 5–7 周期扩库（A 到 200 上下）也还在容量内。
    constexpr int   kSide = 4;                       // ±4 → 9 格
    constexpr int   kGridN = (2 * kSide + 1) * (2 * kSide + 1) * (2 * kSide + 1);
    constexpr float kH     = 0.8660254f;             // sqrt(3)/2，六方格的纵向间距

    std::vector<GridSite> grid;
    grid.reserve(kGridN);

    for (int k = -kSide; k <= kSide; ++k)
    {
        // 奇数层整体错开半格：这样层与层之间的空档被下一层填住。
        const float ox = (k % 2 == 0) ? 0.0f : 0.5f;
        const float oy = (k % 2 == 0) ? 0.0f : 0.5f * kH;

        for (int j = -kSide; j <= kSide; ++j)
        {
            for (int i = -kSide; i <= kSide; ++i)
            {
                // 同一层里隔行再错半格，才是六方格（不是矩形格）
                const float x = ox + static_cast<float>(i) + 0.5f * static_cast<float>(j);
                const float y = oy + static_cast<float>(j) * kH;
                const float z = static_cast<float>(k) * 0.88f;   // 层距略小于球径：更紧凑

                grid.push_back({ std::sqrt(x * x + y * y + z * z), x, y, z });
            }
        }
    }

    // ---------- 2. 按距离排序 ----------
    // 二级/三级键是必需的：纯按距离排时，等距点之间的先后由实现决定，
    // 换标准库就可能换顺序，核的朝向跟着变，截图对比就说不清了。
    std::sort(grid.begin(), grid.end(),
              [](const GridSite& a, const GridSite& b)
              {
                  if (a.dist != b.dist) return a.dist < b.dist;
                  if (a.z    != b.z)    return a.z    < b.z;
                  if (a.y    != b.y)    return a.y    < b.y;
                  return a.x < b.x;
              });

    const int take = std::min(total, kGridN);

    // 最外那个格点归一化到 NUCLEUS_OUTER：0.92 给球本身留出半径，
    // 否则最外层核子会有半个身子伸出「核半径」之外。
    const float outer = grid[static_cast<std::size_t>(take - 1)].dist;
    const float scale = (outer > 1e-6f) ? (NUCLEUS_OUTER / outer) : 0.0f;

    // ---------- 3. 谁当质子：按哈希排序，取前 protons 个 ----------
    // 数出来必定恰好是 protons 个（这是硬约束：Fe 必须 26 红 30 灰），
    // 位置又是打散的（视觉上红灰交错），两件事同时满足。
    std::vector<int> order(static_cast<std::size_t>(take));
    std::iota(order.begin(), order.end(), 0);

    const unsigned int seed = static_cast<unsigned int>(out.protons);
    std::sort(order.begin(), order.end(),
              [seed](int a, int b)
              {
                  const unsigned int ha = mixBits(static_cast<unsigned int>(a) * 0x9E3779B1U + seed);
                  const unsigned int hb = mixBits(static_cast<unsigned int>(b) * 0x9E3779B1U + seed);
                  if (ha != hb) return ha < hb;
                  return a < b;
              });

    std::vector<bool> isProton(static_cast<std::size_t>(take), false);
    for (int i = 0; i < std::min(out.protons, take); ++i)
        isProton[static_cast<std::size_t>(order[static_cast<std::size_t>(i)])] = true;

    // ---------- 4. 输出 ----------
    out.sites.reserve(static_cast<std::size_t>(take));
    for (int i = 0; i < take; ++i)
    {
        const GridSite& g = grid[static_cast<std::size_t>(i)];
        out.sites.push_back({ g.x * scale, g.y * scale, g.z * scale,
                              isProton[static_cast<std::size_t>(i)] });
    }

    return out;
}

} // namespace data

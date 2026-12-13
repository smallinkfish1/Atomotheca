// src/data/nucleus_layout.h
// 第 24 天：原子核里「质子 / 中子」各摆在哪。
//
// 分层：data/ 只做纯数据与纯数学 —— 不 include glad、不 include glm、
// 不 include ImGui。所以这里用三个 float 而不是 glm::vec3：
// 这个头将来可以被 headless 测试、命令行 dump、甚至离屏渲染直接调用。
//
// 为什么不用随机数：
//   核的形状必须**每次都一样**。一旦用 rand()，同一元素每帧都会抖动，
//   截图对比（这个项目唯一的目视验证手段）立刻失效；而且要回答
//   「刚才看到的那张图对不对」就不可能了。
//   这里用「固定格点 + 按距离排序 + 按哈希分配质子/中子」，
//   输入相同 → 输出逐位相同，跨编译器也一致（排序键带三级兜底）。
//
// 为什么不是真实核结构：
//   真实核子是量子对象，没有「球心坐标」这回事。这张图是**示意**：
//   让人一眼看到「这个元素有 26 个质子、30 个中子」，
//   而不是表达核力、壳模型或形变。

#pragma once

#include <vector>

namespace data
{

// 一个核子。坐标已归一化到单位球内（最外层约 0.92，留出球半径的余量）。
struct NucleonSite
{
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    bool  proton = true;
};

struct NucleusLayout
{
    std::vector<NucleonSite> sites;    // 按到中心的距离从小到大
    int protons  = 0;
    int neutrons = 0;
};

// 生成 protons 个质子 + neutrons 个中子的核布局。
//
// 做法：
//   1. 铺一张六方层堆的格点（层与层之间错开半个格距），
//      按到中心的距离排序 —— 于是核「从中心往外一层层长」，和 2D 视图同一个思路。
//   2. 取前 (p + n) 个格点，把最外那个归一化到 0.92。
//   3. 质子/中子按「以 protons 为种子的哈希」决定谁是哪一种：
//      数目精确（不会多一个少一个），位置又是混开的（不会一半红一半灰）。
inline constexpr float NUCLEUS_OUTER = 0.92f;

NucleusLayout buildNucleus(int protons, int neutrons);

} // namespace data

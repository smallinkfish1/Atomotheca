// src/app/atom_state.h
// 第 23 天：把「现在在看哪个原子」收拢成唯一来源。
//
// 收拢之前这三件事散在三处：
//   PeriodicTableState::selectedZ / ionIndex   —— 看哪个元素、哪个离子
//   OrbitalState::kind / CloudState::n         —— 看哪个轨道（隐含着一个 n）
//   再加上各处自己把 ionIndex 换算成 charge 的代码
// 于是「周期表选了 Fe，能级图显示 3d6，点云却还是 3d 的氢」这类不一致，
// 只能靠人盯着两个面板发现。第 23 天起只有一个 AtomState。
//
// 设计原则：**只存用户选了什么，派生值一律现算**。
//   电子数  = z - charge
//   排布    = 引擎按 (Z, charge) 现算（D33 起走 chemistry::ElectronConfigEngine）
//   壳层    = ElectronConfigResult::shellElectrons
// 这些都不缓存。缓存就要回答「什么时候失效」，而失效条件写漏是 bug 的温床；
// 现算的成本是几十次整数加法，在一帧里可以忽略。
//
// 分层：本文件依赖 chemistry 数据层，不碰 ImGui、不碰 GL。
// 所以它能被 ui/、app/、甚至将来的 headless 测试直接使用。

#pragma once

#include "app/view_mode.h"
#include "chemistry/electron_config.h"
#include "chemistry/element_database.h"

#include <algorithm>

namespace app
{

// 电荷下限。数据集里最简单的阴离子到 −3（N³⁻ / P³⁻ / As³⁻），
// 留一格余量到 −4。再往下 makeIon 会往 f 层以外的空亚层塞电子，
// 「H 得到 6 个电子」既没有化学意义，画出来的壳层也解释不通。
inline constexpr int MIN_CHARGE = -4;

struct AtomState
{
    int      z      = 8;                  // 原子序数（默认氧，和各 --dump 示例一致）
    int      charge = 0;                  // 离子电荷：+2 = 失 2 个电子，−1 = 得 1 个
    ViewMode view   = ViewMode::Atom3D;   // 默认 3D，保持第 22 天之前的观感

    // ---------- 第 24 天：3D 玻尔模型 ----------
    // 默认全部【关】。这个程序首先是个分子查看器：启动时该看到的是分子，
    // 而不是一个突然冒出来、把分子顶掉的氧原子核。要看模型摁 A。
    bool showAtom3D  = false;   // 总开关（A 键）
    bool showNucleus = true;    // 核子（N 键）—— 关掉只剩壳层，方便数电子
    bool showShells  = true;    // 壳层球面 + 层上的电子（E 键）

    // 此刻 3D 侧是否应该画原子模型。
    // 2D 模式下不画 3D 模型：那张图已经有自己的玻尔视图了，
    // 两个「玻尔图」叠在一起只会互相遮挡。
    bool atomModelActive() const
    {
        return showAtom3D && view == ViewMode::Atom3D;
    }

    // 电子数。注意这【不是】缓存字段，是从 z 和 charge 现算的 ——
    // 所以它不可能和 z/charge 不同步。
    int electronCount() const { return z - charge; }

    // 换元素：电荷回到中性，视图模式保持不变。
    // 「点另一个元素」和「换视图」是两件事，不该互相影响。
    void select(int atomicNumber)
    {
        z      = atomicNumber;
        charge = 0;
    }

    // 电荷加减（键盘 + / − 用）。
    // 上限是 z：再高就是「比裸核还少电子」，电子数会变成负数。
    void addCharge(int delta)
    {
        charge = std::clamp(charge + delta, MIN_CHARGE, z);
    }

    // 该元素已登记的常见离子里，电荷正好等于当前值的那个记录；没有则 nullptr。
    // 周期表用它决定哪个离子按钮高亮 —— 按 + 得到 Fe⁺（+1）时一个都不亮，
    // 这比「强行高亮最近的 Fe²⁺」诚实：此刻看的确实不是登记过的离子。
    const chemistry::IonInfo* registeredIon(const chemistry::ElementMeta& e) const
    {
        for (const chemistry::IonInfo& info : e.commonIons)
        {
            if (info.charge == charge) return &info;
        }
        return nullptr;
    }

    // 当前排布（书写顺序）。2D 视图、3D 壳层、能级图、周期表详情都走这里。
    chemistry::ElectronConfigResult subshellsOf(const chemistry::ElementMeta& e) const
    {
        return chemistry::computeElectronConfig(e.symbol, charge);
    }
};

} // namespace app

// src/app/ionic_state.h
// 第 25 天：离子晶体视图的状态。
//
// 只存「用户选了什么」：看不看、看哪个晶体、复制几次、离子球画多大。
// 晶胞里的几何、距离、颜色一律现算（scene::buildIonicScene），不在这里缓存 ——
// 和 AtomState 同一个理由：缓存就要写「什么时候失效」。
//
// 分层：不 include ImGui、不 include GL、不 include render。
// 所以它既能被 ui/ 改，也能被 render/ 读，两边都不用认识对方。

#pragma once

namespace app
{

struct IonicState
{
    bool visible = false;    // 总开关（I 键）。默认关：启动时该看到分子

    // 显示哪个晶体（g_crystals 里的下标）。
    // 用下标而不是名字：面板下拉框本来就在下标上工作，
    // 而名字用来查数据库（`--dump-crystal nacl`）。
    int crystalIndex = 0;

    // 复制几次：1 → 1×1×1（8 个离子），2 → 2×2×2（64 个）。
    // 上限 3 是 data 层 loader 也认可的同一个范围（3×3×3 = 216 个球）。
    int repeat = 1;

    // 离子半径缩放。1.0 = 真实 Shannon 半径比例（Na⁺:Cl⁻ = 102:181）。
    // 调到 0.5 左右就能看进晶格内部，看「谁挨着谁」。
    float radiusScale = 1.0f;
};

} // namespace app

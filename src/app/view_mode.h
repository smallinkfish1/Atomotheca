// src/app/view_mode.h
// 第 23 天：「当前看的这个原子」用哪种方式呈现。
//
// 为什么要单独一个枚举，而不是两个 bool：
//   2D 和 3D 是互斥的两种画法，用两个 bool 就能表示出「同时开」「同时关」
//   两个非法状态，而每个读取点都得自己判一遍。枚举让非法状态根本写不出来。
//
// 注意：这个枚举只管【原子视图】，不影响分子场景。
// 球棍/填充模型、轨道外壳、电子云点云都是 3D 的，任何时候都在。
// 也就是说切到 2D 不会关掉分子 —— 那会让「切 100 次相机不动」
// 这条验收变得毫无意义（相机都不用了）。

#pragma once

namespace app
{

enum class ViewMode
{
    Atom2D = 0,   // 玻尔式同心壳层图（ImDrawList 画的 2D 窗口）
    Atom3D = 1,   // 3D 核 + 电子壳层（第 24 天；第 23 天时就是「不画 2D 窗口」）
};

// 界面上显示的名字。用 "2D" / "3D" 而不是 "Bohr" / "Nucleus"：
// 面板里已经有一大堆英文名词，短标签更好扫。
inline const char* viewModeLabel(ViewMode v)
{
    return (v == ViewMode::Atom2D) ? "2D" : "3D";
}

} // namespace app

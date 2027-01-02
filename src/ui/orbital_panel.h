// src/ui/orbital_panel.h
// 第 18 天：轨道形状的控制项（Atomotheca 模块第 4 天）。
// 第 41 天：增加「亚层」选择列表，选项来自引擎 ElectronConfigResult::subshells
//           （与能级图同一份数据）；默认只列价层，可切到全部有电子的亚层。
//
// 和 periodic_table.h / energy_diagram.h 的区别：这里**不**新开窗口。
// 默认窗口 1100×700，左侧控制面板 + 周期表(652) + 能级图已经把屏幕占满，
// 再加一个窗口只会互相遮挡。所以这一段是控制面板里的一个折叠区。
//
// 分层：只依赖 ImGui、chemistry 引擎结果类型与 orbital/shape.h（纯数学），
// 不 include <glad/glad.h>。真正的绘制在 renderer.cpp —— 建 VAO、开混合、排序
// 都属于渲染层；渲染层只读 state.kind / shapeSupported()，不读 JSON。

#pragma once

#include "app/layout.h"
#include "chemistry/electron_config.h"
#include "orbital/shape.h"
#include "ui/editor_registry.h"

namespace ui
{

// 轨道形状的跨帧状态。
struct OrbitalState
{
    // 默认关闭：不改任何东西时，行为和 Day 17 完全一致
    bool visible = false;

    // 画哪个形状。颜色和对称轴由 orbital::shapeColor / shapeAxisName 决定，
    // 不在这里另存一份，避免改了 3D 里的颜色忘了改面板色块。
    orbital::ShapeKind kind = orbital::ShapeKind::S;

    // 基础不透明度。最终 alpha 还叠了 Fresnel 项（见 orbital.frag），
    // 所以这个值偏小时轮廓依然清楚。
    float alpha = 0.28f;

    // 画轨道时是否隐藏分子。
    // 半透明轨道套在原子上，两者互相遮挡基本看不清形状，所以默认隐藏；
    // 但保留开关，因为"轨道包住原子"本身也是有意义的观察角度。
    bool hideMolecule = true;

    // ---- 第 41 天：亚层选择（不放进 app::AtomState，D11）----
    // 当前选中的亚层 (n, l)，来自引擎 ElectronConfigResult::subshells。
    // 0/0 表示还没选过；每帧用当前亚层列表校验，不存在就回退到价层第一个
    // （优先能画的 s/p/d）。换元素或改电荷后这条校验会自动生效。
    int selectedN = 0;
    int selectedL = 0;

    // false = 只列价层（最大 n 壳层 + 部分填充 / 外层 d/f）；
    // true  = 列出全部有电子的亚层。
    bool allSubshells = false;

    // 选中的亚层有没有对应的形状网格：s / p / d（l = 0 / 1 / 2）有；
    // f（l = 3）还没有，面板只提示 "f shape not implemented yet"（D41 已知限制）。
    // 渲染层用它决定还要不要画（scene.cpp / renderer.cpp）。
    bool shapeSupported() const { return selectedL >= 0 && selectedL <= 2; }
};

// 在调用方已打开的窗口里画一组控件（不自带 Begin / End）。
// 元素 + 电荷由调用方传入，展开后才向引擎取当前排布结果（中性走 D37 缓存指针，
// 离子现算到局部变量）；无数据 / invalid / 零电子时退回旧的九种形状选择。
void drawOrbitalControls(OrbitalState& state,
                         const chemistry::ElectronConfigEngine& engine,
                         int z, int charge);

// W1-07：Orbital 编辑器入口 —— 在给定 rect 内绘制轨道控件（数据取 env.engine / env.atom）。
void drawOrbitalEditor(const app::Rect& rect, EditorInstanceState& instance, const EditorDrawEnv& env);

} // namespace ui

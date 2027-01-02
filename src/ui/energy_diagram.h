// src/ui/energy_diagram.h
// 第 17 天：2D 能级图（Atomotheca 模块第 3 天）。
// 第 26 天：能级方框可点击 —— 点最高占据层之上的空方框，电子被激发（吸收），
//           500 ms 后回落（发射）。箭头方向区分吸收/发射，波长与颜色同一条记录。
// 第 39 天：删除 UI 自己的电子配对 / 洪特分配（原 splitElectrons 与 paired / single），
//           每行直接携带引擎的 SubshellResult，方框箭头逐轨道读 OrbitalState。
// 第 40 天：全部 118 元素可画（f 区 7 个框）、行严格按 rank 升序，能级画布放进
//           可滚动子窗口；切换元素 / 电荷后自动滚到 HOMO 附近。
//
// 分层与 periodic_table.h 一致：
//   只依赖 Dear ImGui 与元素数据层，【不】include <glad/glad.h>。

#pragma once

#include "app/layout.h"
#include "chemistry/electron_config.h"
#include "chemistry/element_database.h"
#include "ui/editor_registry.h"

#include <string>
#include <vector>

namespace ui
{

// 能级图上的一行（一个亚层）。
//
// 第 39 天起：电子数、轨道数（2l+1）与每个轨道的自旋状态全部来自引擎的 SubshellResult
// （key = n / l / rank，electrons，orbitals = ml 从 -l 到 +l 的 OrbitalState）。
// 这里不再存 paired / single，也不再自己按洪特规则推箭头 —— 能级图只负责「怎么画」。
struct LevelRow
{
    chemistry::SubshellResult subshell;  // 引擎结果（占位 / 虚拟目标行填 0 电子的空轨道）
    bool placeholder   = false;          // 数据里没有，只为显示「下一个填这里」而补的空层
    bool virtualTarget = false;          // 第 26 天：HOMO 之上补的空层，点它能激发电子
};

// 能级图的跨帧状态。
struct EnergyDiagramState
{
    // 默认关闭：默认窗口 1100×700，左侧控制面板 340 + 周期表 652 已经占满，
    // 三个面板同时开必然叠在一起。想看的按 L。
    bool visible = false;

    // ---- 缓存 ----
    // 能级行依赖「哪个元素 + 哪个电荷」，和帧号无关。
    // 每帧重算会白白复制 vector（技术债里记着这条），所以只在输入变化时重建。
    int  cachedZ      = -1;
    int  cachedCharge = 0;
    std::vector<LevelRow> rows;      // 从低能量到高能量（严格按 key.rank 升序）

    // 第 40 天：重建 rows 后，接下来两帧把滚动位置落到 HOMO 附近（0 = 不处理）。
    // 两帧是为了让 ImGui 先按新内容的 ScrollMax 夹紧上一帧设的目标值。
    int  scrollToHomoFrames = 0;

    // ---- 上一次点击的反馈（查不到参考波长时说明原因）----
    std::string lastHint;
    double      lastHintTime = -1.0;

    // 输入没变就直接返回；变了才重建 rows。
    // engine 传引用：charge == 0 直接取共享引擎缓存指针（D37），离子现算。
    void refresh(const chemistry::ElectronConfigEngine& engine,
                 const chemistry::ElementMeta& element, int charge);
};

// W1-06：新工作台编辑器入口 —— 在给定 rect 内绘制能级图（选中元素/电荷取 env.atom；不建窗口）。
// 行缓存为会话级（元素/电荷变化时重建）；旧 drawEnergyDiagram 窗口 wrapper 共用同一内容实现。
void drawEnergyEditor(const app::Rect& rect,
                      EditorInstanceState& instance,
                      const EditorDrawEnv& env);

// 画能级图窗口。
// 元素和电荷由调用方给（跟着周期表的选择走），面板自己不做选择 ——
// 同一份「当前看什么」存在两处，迟早会不一致。
void drawEnergyDiagram(const chemistry::ElementDatabase& db,
                       const chemistry::ElectronConfigEngine& engine,
                       int atomicNumber, int charge,
                       EnergyDiagramState& state);

// 把同一份能级按文本打到标准输出（--dump-levels 用）。
// 窗口在这一层验证不了，但「谁在谁上方」是纯数据，可以用终端核对：
// 输出从上到下能量递减，所以 4s 那一行必须出现在 3d 行【之后】。
void printEnergyDiagramAscii(const chemistry::ElementDatabase& db,
                             int atomicNumber, int charge);

} // namespace ui

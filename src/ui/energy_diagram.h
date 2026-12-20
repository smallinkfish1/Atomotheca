// src/ui/energy_diagram.h
// 第 17 天：2D 能级图（Atomotheca 模块第 3 天）。
// 第 26 天：能级方框可点击 —— 点最高占据层之上的空方框，电子被激发（吸收），
//           500 ms 后回落（发射）。箭头方向区分吸收/发射，波长与颜色同一条记录。
//
// 分层与 periodic_table.h 一致：
//   只依赖 Dear ImGui 与元素数据层，【不】include <glad/glad.h>。

#pragma once

#include "chemistry/electron_config.h"
#include "chemistry/element_database.h"

#include <string>
#include <vector>

namespace ui
{

// 能级图上的一行（一个亚层）。
//
// 电子分布只存两个数字，不存每轨道的占用表 —— 洪特规则下分布是唯一确定的：
//   n 个电子铺进 k 个轨道 → 先每个轨道一个，剩下的才两两配对。
// 所以 paired 和 single 就能完全还原画面，也省掉每帧一个 vector。
struct LevelRow
{
    chemistry::Subshell sub;         // n / l / rank（化学层不存电子数）
    int  electrons   = 0;            // 该亚层此刻的电子数
    int  orbitals    = 1;            // 轨道数 = 2l + 1
    int  capacity    = 2;            // 最多装 2(2l+1) 个电子
    int  paired      = 0;            // 双占轨道数（画 ↑↓）
    int  single      = 0;            // 单占轨道数（画 ↑）
    bool placeholder = false;        // 数据里没有，只为显示「下一个填这里」而补的空层
    bool virtualTarget = false;      // 第 26 天：HOMO 之上补的空层，点它能激发电子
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
    std::vector<LevelRow> rows;      // 从低能量到高能量

    // ---- 上一次点击的反馈（查不到参考波长时说明原因）----
    std::string lastHint;
    double      lastHintTime = -1.0;

    // 输入没变就直接返回；变了才重建 rows。
    // engine 传引用：charge == 0 直接取共享引擎缓存指针（D37），离子现算。
    void refresh(const chemistry::ElectronConfigEngine& engine,
                 const chemistry::ElementMeta& element, int charge);
};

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

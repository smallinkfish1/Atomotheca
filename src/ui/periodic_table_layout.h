// src/ui/periodic_table_layout.h
// 第 34 天：118 格周期表的纯布局计算（不依赖 ImGui / GL）。
//
// 布局规则由 period / group / block / Z 推导，不写死 118 个坐标：
//   - 主表：18 列 × 7 周期；
//   - f 区（block == 'f'）：Z 57-71 放底部第 1 行（行号 8），Z 89-103 放第 2 行（行号 9），
//     都从第 3 列起连续 15 格（第 3-17 列，第 18 列空）；
//   - 主表第 6、7 周期第 3 列留给「57-71」「89-103」占位格，不摆元素。
//
// 数据里 f 区的 group = 3 只是占位（不能按 (period, group) 查），
// 所以 tableSlotOf() 统一给出「真实画在哪一行哪一列」。
//
// 分层：本文件只依赖 chemistry/element_database.h，不 include ImGui / glad，
// 单元测试（test_chemistry）可以直接包含并核对 118 个格子。

#pragma once

#include "chemistry/element_database.h"

#include <algorithm>

namespace ui
{

inline constexpr int kTableGroups = 18;
inline constexpr int kMainPeriods = 7;
inline constexpr int kFBlockRows  = 2;
inline constexpr int kTableRows   = kMainPeriods + kFBlockRows;   // 9 行：1-7 主表，8-9 f 区

inline constexpr int kFBlockFirstCol    = 3;     // 1 起算：f 区两行都从第 3 列开始
inline constexpr int kLanthanideFirstZ  = 57;
inline constexpr int kLanthanideLastZ   = 71;
inline constexpr int kActinideFirstZ    = 89;
inline constexpr int kActinideLastZ     = 103;

// 一个元素在周期表里的位置。
//   row 1..7 = 主表周期；row 8 = 镧系；row 9 = 锕系。
//   col 1..18 = 族列。
struct TableSlot
{
    int row = 0;
    int col = 0;
};

inline bool isMainRow(int row)   { return row >= 1 && row <= kMainPeriods; }
inline bool isFBlockRow(int row) { return row == kMainPeriods + 1 || row == kTableRows; }

// Z 落在 f 区两行之一时返回行号（8 镧系 / 9 锕系），否则返回 0。
inline int fBlockRowForZ(int z)
{
    if (z >= kLanthanideFirstZ && z <= kLanthanideLastZ) return kMainPeriods + 1;
    if (z >= kActinideFirstZ && z <= kActinideLastZ) return kTableRows;
    return 0;
}

inline int fBlockFirstZForRow(int row)
{
    if (row == kMainPeriods + 1) return kLanthanideFirstZ;
    if (row == kTableRows) return kActinideFirstZ;
    return 0;
}

inline int fBlockLastZForRow(int row)
{
    if (row == kMainPeriods + 1) return kLanthanideLastZ;
    if (row == kTableRows) return kActinideLastZ;
    return 0;
}

// 元素在周期表中的格子。f 区元素按 Z 范围排到下方两行；其余按 (period, group)。
inline TableSlot tableSlotOf(const chemistry::ElementMeta& element)
{
    if (element.block == 'f')
    {
        const int row = fBlockRowForZ(element.Z);
        if (row != 0)
        {
            const int firstZ = fBlockFirstZForRow(row);
            return TableSlot{ row, kFBlockFirstCol + (element.Z - firstZ) };
        }
    }
    return TableSlot{ element.period, element.group };
}

// 主表某个 (period, group) 在真实周期表里是否存在（不是数据缺没缺的问题）：
// 第 1 周期只有 1、18 族；第 2、3 周期没有 d 区（3-12 族本来就不存在）；第 4 周期起 1-18 族完整。
inline bool mainCellExists(int period, int group)
{
    if (period <= 0 || period > kMainPeriods || group <= 0 || group > kTableGroups)
        return false;
    if (period == 1) return group == 1 || group == 18;
    if (period <= 3) return group <= 2 || group >= 13;
    return true;
}

// 主表第 6/7 周期第 3 列是 f 区占位格（「57-71」「89-103」），不直接放元素。
inline bool isFBlockPlaceholder(int period, int group)
{
    return group == kFBlockFirstCol && (period == 6 || period == 7);
}

// 占位格对应的第一个 f 区元素 Z（57 或 89）；不是占位格返回 0。
inline int fBlockPlaceholderFirstZ(int period, int group)
{
    if (!isFBlockPlaceholder(period, group)) return 0;
    return (period == 6) ? kLanthanideFirstZ : kActinideFirstZ;
}

// 在布局里查 (row, col) 上的元素；空格返回 nullptr。
// 注意：主表 (6,3)/(7,3) 是占位格，查不到元素（f 区元素在 8/9 行）。
inline const chemistry::ElementMeta* tableElementAt(const chemistry::ElementDatabase& db,
                                                    int row, int col)
{
    for (const chemistry::ElementMeta& e : db.elements())
    {
        const TableSlot slot = tableSlotOf(e);
        if (slot.row == row && slot.col == col)
            return &e;
    }
    return nullptr;
}

// ---------- 尺寸（与 periodic_table.cpp 共用）----------
inline constexpr float kLabelColWidth = 24.0f;   // 左侧「周期号」列
inline constexpr float kCellHeight    = 34.0f;
inline constexpr float kCellGapWidth  = 2.0f;
inline constexpr float kCellMaxWidth  = 32.0f;
inline constexpr float kCellMinWidth  = 14.0f;
inline constexpr float kWindowPadX    = 16.0f;  // ImGui 窗口左右内边距（默认 8 + 8）
inline constexpr float kScreenMargin  = 20.0f;  // 默认窗口宽度相对屏幕留出的边距

// 窗口默认宽度（= 左右内边距 + 周期号列 + 18 格）。cellW 由调用方决定。
inline float tableWindowWidth(float cellW)
{
    return kWindowPadX + kLabelColWidth + kTableGroups * (cellW + kCellGapWidth);
}

// 按屏幕宽度算默认格子宽度：窗口尽量不越出屏幕，最大 32 px；格子 < 20 px 时 UI 只画符号。
// 可用宽 / 18 - gap 再夹到 [14, 32]；14 以下不开窗口，改用横向滚动。
inline float cellWidthForDisplay(float displayWidth)
{
    const float maxWindowW = std::max(300.0f, displayWidth - kScreenMargin);
    const float avail      = maxWindowW - kWindowPadX - kLabelColWidth;
    const float cellW      = avail / static_cast<float>(kTableGroups) - kCellGapWidth;
    return std::clamp(cellW, kCellMinWidth, kCellMaxWidth);
}

} // namespace ui

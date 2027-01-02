// src/ui/periodic_table.h
// 第 16 天：元素周期表面板（Atomotheca 模块第 2 天）。
//
// 分层：
//   本文件与 periodic_table.cpp 只依赖 Dear ImGui 和元素数据层，
//   【不】include <glad/glad.h>，也不碰任何 OpenGL 状态。
//   UI 层只读数据库，不改数据 —— 数据错了要回数据文件 / chemistry 层改，不在这里打补丁。

#pragma once

#include "app/atom_state.h"
#include "app/layout.h"
#include "chemistry/electron_config.h"
#include "chemistry/element_database.h"
#include "ui/editor_registry.h"

namespace ui
{

// 周期表面板的跨帧状态。
//
// 第 23 天起这里【只剩一个开关】：看哪个元素、哪个离子全部搬进了
// app::AtomState。以前 selectedZ / ionIndex 存在这里，再被能级图和
// 2D 视图各自换算一遍 —— 「谁在算什么」散在三个文件里，正是技术债 T2。
struct PeriodicTableState
{
    bool visible = true;   // 面板是否显示（P 键切换）
};

// 绘制周期表窗口（网格 + 选中元素详情）。
//
// atom 传引用：点格子写 atom.select(z)，点离子按钮写 atom.charge。
// 面板自己不保存「选了什么」——它只是 AtomState 的编辑界面。
// engine 由调用方传入（app_state 的共享引擎，D37）：中性结果直接取引擎缓存指针。
void drawPeriodicTable(const chemistry::ElementDatabase& db,
                       const chemistry::ElectronConfigEngine& engine,
                       app::AtomState& atom,
                       PeriodicTableState& state);

// W1-05：新工作台编辑器入口 —— 在给定 rect 内绘制周期表内容（网格 + 选中元素详情 + 氧化态按钮）。
// 不创建窗口、不读窗口全局；db / engine / atom 从 env 取（宿主每帧填，空则画占位）。
// 旧 drawPeriodicTable 窗口 wrapper 继续复用同一实现，保证 legacy 外观/行为等价。
void drawPeriodicEditor(const app::Rect& rect,
                        EditorInstanceState& instance,
                        const EditorDrawEnv& env);

// 以 ASCII 把周期表打到标准输出（--dump-table 用）。
//
// 存在的意义：窗口在这一层验证不了（开发环境没有 GL 上下文），
// 但「按 period / group 定位」的布局逻辑是纯计算，可以用终端输出核对。
// 输出约定：有元素打印符号，真实存在但数据库没收录的格子打印 '.'，不存在的格子留空。
void printPeriodicTableAscii(const chemistry::ElementDatabase& db);

} // namespace ui

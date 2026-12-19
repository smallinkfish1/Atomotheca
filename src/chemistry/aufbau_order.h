// src/chemistry/aufbau_order.h
// 第 29 天：Madelung（Aufbau）填充顺序、容量与 rank。
//
// 19 个亚层不手写：枚举 n=1..7、l=0..n-1，按 (n+l, n, l) 升序排序，
// 取到累计容量恰好覆盖 118 个电子为止。这是构造原理（Aufbau principle）
// 的规则化表达——规则生成的东西，换元素/改上限都不用重排表。
//
// 分层：chemistry/ 不 include glad / GLFW / ImGui / glm。

#pragma once

#include "chemistry/element_database.h"

#include <string>
#include <vector>

namespace chemistry
{

// 19 个亚层按填充顺序（rank 0..18），首次调用时构建，之后返回同一份静态只读表。
// 返回 const 引用而不是值：调用方（能级图、轨道面板、排布式计算）每帧都可能查，
// 不能每次构造一个新 vector；测试会断言多次调用拿到同一个地址。
const std::vector<Subshell>& aufbauSubshells();

// 单个亚层的最大电子数：2(2l+1)。l<0 返回 0。
int capacityOfL(int l);

// 主壳层 n 的最大电子数：2n²。n<1 返回 0。
int shellCapacity(int n);

// ---- 亚层文字工具（D33 从旧元素数据模块迁入）----
// l -> 's' / 'p' / 'd' / 'f'；越界返回 '?'。
char        subshellLetter(int l);

// 亚层名：n=3, l=2 -> "3d"（ASCII，不用上标）。
std::string subshellName(int n, int l);
std::string subshellName(const Subshell& s);

// 反向解析："2p" -> {n=2, l=1, rank=2}；只接受 n(1..7) + 单个 s/p/d/f 且 l < n。
// 失败返回 false 且不改动 *out。
bool parseSubshell(const std::string& text, Subshell* out);

} // namespace chemistry

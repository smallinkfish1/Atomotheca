// src/app/excitation.h
// 第 26 天：电子跃迁的演示状态（单电子，吸收 500 ms → 回落 500 ms → 回到基态）。
//
// 为什么单独一个文件而不是塞进 AtomState：
//   AtomState 只存「用户在选什么」（z / charge / view），派生值一律现算；
//   而这里是一个**有时间的瞬态过程**，要跨帧存活、要有起止时刻。
//   把它放进 AtomState 会让「换元素时电荷清零」那一类逻辑也跟着动到它。
//
// 只允许单电子跃迁：任何时刻最多一条箭头、最多一个电子离位。
// 再点一次 = 用新跃迁替换旧的（不是叠加），所以「连点 10 次」不会残留箭头。
//
// 依赖：<array>（只做时间推进与壳层副本，不依赖元素数据的具体类型）。
// 不碰 GL、不碰 ImGui —— 2D / 3D / 能级图三处都读这一个对象。

#pragma once

#include <array>

namespace app
{

enum class TransitionPhase
{
    Idle,     // 没有跃迁在演示
    Absorb,   // 0 .. 500 ms：电子被激发到上层（向上虚线箭头）
    Emit,     // 500 .. 1000 ms：回落（向下实线箭头），3D 壳层闪光
};

// 一个电子层的时长。两个 500 ms 是 D26 计划里定的；
// 合起来 1 秒整，正好够看清「向上 → 向下」两个方向。
constexpr double kAbsorbSeconds = 0.5;
constexpr double kEmitSeconds   = 0.5;

struct ExcitationState
{
    TransitionPhase phase = TransitionPhase::Idle;
    double t0 = 0.0;                  // 本次跃迁开始的时刻（glfwGetTime，秒）

    // 触发时看的那个原子。换元素/电荷后这些不再匹配，
    // 于是画面上自动不再画箭头（不用「记得去取消」）。
    int    z      = 0;
    int    charge = 0;

    // from = 低能亚层（电子原来在哪），to = 高能亚层（被激到哪）。
    int    fromN = 0, fromL = 0;
    int    toN   = 0, toL   = 0;

    // 光子波长（nm）。没有参考波长的跃迁不会启动，所以这里始终 > 0。
    double wavelengthNm = 0.0;

    // 0..1：回落阶段的闪光强度（Emit 刚开始时 = 1，结束时降到 0）。
    // 每帧在 updateExcitation() 里算好 —— 渲染层不用自己碰时间。
    float  flash = 0.0f;
};

// 开始（或替换）一次跃迁。nowSeconds = 当前帧时间。
void startExcitation(int z, int charge,
                     int fromN, int fromL, int toN, int toL,
                     double wavelengthNm, double nowSeconds);

// 按当前时间推进阶段并更新 flash。每帧调用一次是安全的。
void updateExcitation(double nowSeconds);

// 取消（换元素、换电荷、切晶体等「不再看这个原子」的时刻）。
void cancelExcitation();

// 这次跃迁演示的是不是「现在这个原子」。不匹配就当他不在。
bool excitationOn(int z, int charge);

// 当前阶段；不匹配或已结束时返回 Idle。
TransitionPhase excitationPhase(int z, int charge);

// 屏幕上应显示的壳层电子数（2D 玻尔视图用）：
//   吸收阶段：把 1 个电子从 from 层挪到 to 层（「电子跳层」）；
//   其它阶段：原样返回基态分布。
// 数组下标即主量子数（[0] 恒 0，与 ElectronConfigResult::shellElectrons 一致）。
// 只改一份副本，基态数据（AtomState / 引擎结果）永远不动。
std::array<int, 8> displayedShells(const std::array<int, 8>& base,
                                   int z, int charge);

}   // namespace app

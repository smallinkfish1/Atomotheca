// src/app/excitation.cpp
// 第 26 天：跃迁演示状态机的实现（只有时间推进，不画东西）。

#include "app/excitation.h"

#include "app/app_state.h"

#include <algorithm>

namespace app
{

void startExcitation(int z, int charge,
                     int fromN, int fromL, int toN, int toL,
                     double wavelengthNm, double nowSeconds)
{
    // 新跃迁直接覆盖旧的：不叠加、不排队。
    // 这是「只允许单电子跃迁」在实现上的落地 —— 状态里只有一组 (from, to)。
    ExcitationState s;
    s.phase        = TransitionPhase::Absorb;
    s.t0           = nowSeconds;
    s.z            = z;
    s.charge       = charge;
    s.fromN        = fromN;
    s.fromL        = fromL;
    s.toN          = toN;
    s.toL          = toL;
    s.wavelengthNm = wavelengthNm;
    s.flash        = 0.0f;
    g_excitation   = s;
}

void updateExcitation(double nowSeconds)
{
    ExcitationState& s = g_excitation;
    if (s.phase == TransitionPhase::Idle) return;

    const double elapsed = nowSeconds - s.t0;

    // 时钟回跳（或手动改了时间源）时直接收掉，不要卡在某个阶段里
    if (elapsed < 0.0)
    {
        s = ExcitationState{};
        return;
    }

    if (elapsed >= kAbsorbSeconds + kEmitSeconds)
    {
        s = ExcitationState{};
        return;
    }

    if (elapsed < kAbsorbSeconds)
    {
        s.phase = TransitionPhase::Absorb;
        s.flash = 0.0f;
        return;
    }

    s.phase = TransitionPhase::Emit;
    const double u = (elapsed - kAbsorbSeconds) / kEmitSeconds;   // 0..1
    s.flash = static_cast<float>(std::clamp(1.0 - u, 0.0, 1.0));
}

void cancelExcitation()
{
    g_excitation = ExcitationState{};
}

bool excitationOn(int z, int charge)
{
    const ExcitationState& s = g_excitation;
    return s.phase != TransitionPhase::Idle && s.z == z && s.charge == charge;
}

TransitionPhase excitationPhase(int z, int charge)
{
    return excitationOn(z, charge) ? g_excitation.phase : TransitionPhase::Idle;
}

std::array<int, 8> displayedShells(const std::array<int, 8>& base,
                                   int z, int charge)
{
    std::array<int, 8> shells = base;
    if (excitationPhase(z, charge) != TransitionPhase::Absorb) return shells;

    const ExcitationState& s = g_excitation;
    if (s.fromN < 1 || s.fromN > 8 || s.toN < 1 || s.toN > 8) return shells;
    if (shells[static_cast<std::size_t>(s.fromN - 1)] <= 0) return shells;

    --shells[static_cast<std::size_t>(s.fromN - 1)];
    ++shells[static_cast<std::size_t>(s.toN - 1)];
    return shells;
}

}   // namespace app

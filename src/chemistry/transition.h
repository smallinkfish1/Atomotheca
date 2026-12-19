// src/chemistry/transition.h
// 第 33 天：电子跃迁（示意，不是光谱计算）—— D26 的实现从旧元素数据模块迁入。
//
// 两条来源，只有这两条：
//   1. 类氢体系（净电子数 == 1：H、He+、Li2+ …）用 Rydberg 公式现算；
//   2. 其他元素查 assets/data/transitions.json —— 每条都写明 note，
//      数据里只收能对上已知谱线的少数示例，不做选择定则、不做多电子耦合。
//
// 分层：chemistry/ 不 include glad / GLFW / ImGui / glm。

#pragma once

#include "chemistry/electron_config.h"

#include <array>
#include <cstddef>
#include <string>
#include <vector>

namespace chemistry
{

// 一条跃迁记录 = 「电子从 from 亚层跳到 to 亚层时吸收/放出的光子波长」。
struct Transition
{
    int         z            = 0;
    int         fromN        = 0;
    int         fromL        = 0;
    int         toN          = 0;
    int         toL          = 0;
    double      wavelengthNm = 0.0;
    std::string note;                // 例：Na D lines 589.0/589.6 nm (schematic)
};

class TransitionDatabase
{
public:
    // 解析 transitions.json。失败不改动已有内容，原因写进 *error（定位到 transitions[k]）。
    bool loadFromFile(const std::string& path, std::string* error = nullptr);
    void clear();

    // 精确匹配 (z, from, to)，方向必须一致（低能 → 高能）。找不到返回 nullptr。
    const Transition* find(int z, int fromN, int fromL, int toN, int toL) const;

    const std::vector<Transition>& all() const { return list_; }
    std::size_t                    size() const { return list_.size(); }
    bool                           empty() const { return list_.empty(); }

private:
    std::vector<Transition> list_;
};

// 类氢体系：净电子数恰好是 1。H（Z=1, 0 价）、He+（Z=2, +1）、Li2+（Z=3, +2）都算。
bool isHydrogenLike(const ElementMeta& e, int charge);

// E_n = -13.6 eV * Z^2 / n^2；dE = E_to - E_from；lambda(nm) = hc / dE。
// 只在 1 <= nFrom < nTo 时有效，否则返回 0。
//   H 的 2p -> 3s：13.6 * (1/4 - 1/9) = 1.8889 eV -> 656.4 nm（H-alpha）。
double hydrogenWavelengthNm(int z, int nFrom, int nTo);

// 统一入口：类氢走 Rydberg，其余查表。返回 0 表示「没有参考波长」。
// from 必须比 to 能量低（吸收方向）；发射用同一条记录，方向只体现在箭头上。
double transitionWavelengthNm(const ElementMeta& e, int charge,
                              int fromN, int fromL, int toN, int toL,
                              const TransitionDatabase& db);

// 波长 → 可见光光谱色（380..780 nm）；超出范围返回白色 (1,1,1)，
// 由调用方标注「非可见」。656 nm 必须落在红色区间。
std::array<float, 3> wavelengthToRgb(double nm);
bool        isVisibleWavelength(double nm);
const char* wavelengthBandName(double nm);   // "red" / "ultraviolet" / "infrared" / "n/a"

// 能级图上「现在能点来激发的目标亚层」：
//   最高占据亚层（HOMO）之上，按 Aufbau 顺序取前 count 个还没有电子的亚层。
//   「没有电子」包括两种情况：亚层行不存在，或者行在但 0 个电子（如 Na+ 的 3s）。
// 能级图的虚拟目标行与 --dump-transition 的默认表都走这一个函数，避免两处各排一份。
// 没有电子（如 H+）时返回空。
std::vector<Subshell> excitationTargets(const ElectronConfigResult& config, int count = 3);

// 最高占据亚层（有电子的亚层里能量最高的那个，按 rank 比较）。
// 返回 false 表示一个电子都没有。
bool highestOccupied(const ElectronConfigResult& config, Subshell* out);

} // namespace chemistry

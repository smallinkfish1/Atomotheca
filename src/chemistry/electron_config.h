// src/chemistry/electron_config.h
// 第 30 天：电子排布计算（按 Aufbau 顺序填充 + 例外补丁 + 壳层汇总）。
//
// 计算分四步：
//   1. 解析元素（parseInput：符号大小写不敏感 / 十进制 Z）；
//   2. 按 aufbauSubshells() 的 rank 顺序填充，每亚层 take = min(剩余, capacity)；
//   3. 应用 exceptions[Z] 补丁（按 (n,l) 覆盖电子数，不是整体替换）；
//   4. 校验（总电子 == Z、单亚层 ≤ capacity），通过才 valid=true，并按 n 汇总 shellElectrons。
//
// 第 31 天在此基础上补轨道展开（泡利 + 洪特）与 ASCII 排布式字符串；
// 第 36 天补 charge（离子）修正；第 37 天补缓存。
//
// 分层：chemistry/ 不 include glad / GLFW / ImGui / glm。

#pragma once

#include "chemistry/aufbau_order.h"
#include "chemistry/element_database.h"
#include "chemistry/orbital_state.h"

#include <array>
#include <string>
#include <vector>

namespace chemistry
{

struct SubshellResult
{
    Subshell                 key;        // n / l / rank / capacity
    int                      electrons = 0;
    std::vector<OrbitalState> orbitals;  // D31 起固定 2l+1 个；D30 先为空
};

struct ElectronConfigResult
{
    ElementMeta                       meta;            // 值拷贝，生命周期自包含
    int                               charge = 0;      // 正 = 阳离子，负 = 阴离子（D36 生效）
    std::array<int, 8>                shellElectrons{}; // 下标 [n]，n=1..7；[0] 恒 0
    std::vector<SubshellResult>       subshells;       // 按 rank 升序，只列 electrons > 0 的
    std::string                       configText;      // ASCII："1s2 2s2 2p4"（D31）
    std::string                       configAscii;     // 与 configText 同值（D31）
    int                               totalElectrons = 0;
    bool                              valid = false;
    std::string                       error;           // valid=false 时永远是英文 ASCII 原因
};

class ElectronConfigEngine
{
public:
    explicit ElectronConfigEngine(const ElementDatabase& db) : db_(db) {}

    // symbolOrZ："O" / "o" / "8"；失败返回 valid=false, error="unknown element: ..."
    ElectronConfigResult compute(const std::string& symbolOrZ, int charge = 0) const;

    // 按原子序数计算；查不到元素同样返回 invalid + error。
    ElectronConfigResult computeByZ(int z, int charge = 0) const;

    // ---- D33 过渡适配（D36 删除，语义同 applyIonCharge）----
    ElectronConfigResult computeIon(const std::string& symbolOrZ, int charge) const;
    ElectronConfigResult computeIonByZ(int z, int charge) const;

private:
    ElectronConfigResult computeForMeta(const ElementMeta& meta, int charge) const;

    const ElementDatabase& db_;
};

// 便捷入口：用 activeDatabase() 绑定的当前库；没有绑定库时返回 invalid。
ElectronConfigResult computeElectronConfig(const std::string& symbolOrZ, int charge = 0);

// ---- D33 过渡适配（D36 把电荷修正并入 compute(..., charge) 后删除）----
// 旧 orbital::Element::makeIon(charge) 的等价物，接在引擎的中性结果上：
//   阳离子：从最外层开始逐个失电子（n 大先、同 n 时 l 大先）；
//   阴离子：按 aufbauSubshells() 顺序往第一个未满亚层塞电子；
//   保留被剥空的亚层（electrons = 0），能级图要画出「4s 空了」这一行。
// 不修改 neutral；charge == 0 时原样返回 neutral。
ElectronConfigResult applyIonCharge(const ElectronConfigResult& neutral, int charge);

// 便捷入口（activeDatabase）：先算中性再套用上面的过渡适配。
ElectronConfigResult computeIonConfig(const std::string& symbolOrZ, int charge = 0);

// 离子显示名：("Fe", +2) -> "Fe2+"；("H", +1) -> "H+"（绝对值为 1 时不写数字）。
std::string ionLabel(const std::string& symbol, int charge);

// ---- 壳层数组工具（下标即主量子数 n：[0] 恒 0，[n] 对应 n=1..7）----
// 有电子的最高层号；全空返回 0。
int highestShell(const std::array<int, 8>& shells);

// 紧凑写法，跳过尾部空层：Fe 的 [0,2,8,14,2,...] -> "2 8 14 2"。
std::string formatShells(const std::array<int, 8>& shells);

// 按传入顺序（引擎结果是 rank 升序，4s 在 3d 前）拼接排布式，跳过 0 电子亚层。
// 一个电子都没有时返回 "(empty)"（与旧 Ion::configString 一致）。
std::string formatFillOrder(const std::vector<SubshellResult>& subshells);

} // namespace chemistry

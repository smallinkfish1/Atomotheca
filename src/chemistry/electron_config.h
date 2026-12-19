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

private:
    ElectronConfigResult computeForMeta(const ElementMeta& meta, int charge) const;

    const ElementDatabase& db_;
};

// 便捷入口：用 activeDatabase() 绑定的当前库；没有绑定库时返回 invalid。
ElectronConfigResult computeElectronConfig(const std::string& symbolOrZ, int charge = 0);

} // namespace chemistry

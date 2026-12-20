// src/chemistry/electron_config.h
// 第 30 天：电子排布计算（按 Aufbau 顺序填充 + 例外补丁 + 壳层汇总）。
//
// 计算步骤：
//   1. 解析元素（parseInput：符号大小写不敏感 / 十进制 Z）；
//   2. 按 aufbauSubshells() 的 rank 顺序填充，每亚层 take = min(剩余, capacity)；
//   3. 应用 exceptions[Z] 补丁（按 (n,l) 覆盖电子数，不是整体替换）；
//   4. 校验（总电子 == Z、单亚层 ≤ capacity）；
//   5. 电荷修正（D36：阳离子从最外层失电子，阴离子按 Aufbau 续填）；
//   6. 轨道展开（泡利 + 洪特）并按 n 汇总 shellElectrons / 生成排布式字符串。
//
// 第 31 天在此基础上补轨道展开（泡利 + 洪特）与 ASCII 排布式字符串；
// 第 36 天把 charge（离子）修正并入 compute / computeByZ；第 37 天补缓存。
//
// 电荷规则（D36）：
//   charge == 0  中性原子：Aufbau 填充 + 例外补丁；
//   charge > 0   阳离子：从最外层失电子（n 大先、同 n 时 l 大先），外层剥完可动内层；
//   charge < 0   阴离子：按 Aufbau 顺序往第一个未满亚层续填；
//   |charge| > kMaxAbsCharge 或正电荷超过总电子数 -> valid=false，error 为英文 ASCII 原因。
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

// 引擎支持的电荷绝对值上限（D36）：|charge| > 8 一律 invalid。
// 化学上常见氧化态最极端到 +7 / -3，留一格余量；再大既没有教学意义，
// 还会让阴离子往 4f / 5d 里塞电子、壳层图画得没法解释。
inline constexpr int kMaxAbsCharge = 8;

struct SubshellResult
{
    Subshell                 key;        // n / l / rank / capacity
    int                      electrons = 0;
    std::vector<OrbitalState> orbitals;  // D31 起固定 2l+1 个；D30 先为空
};

struct ElectronConfigResult
{
    ElementMeta                       meta;            // 值拷贝，生命周期自包含
    int                               charge = 0;      // 正 = 阳离子，负 = 阴离子（D36 起由 compute 生效）
    std::array<int, 8>                shellElectrons{}; // 下标 [n]，n=1..7；[0] 恒 0
    std::vector<SubshellResult>       subshells;       // 按 rank 升序；中性只列 electrons > 0 的，
                                                      // 阳离子保留被剥空的亚层（electrons = 0，供能级图画 4s 空了）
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
    // charge 语义见文件头（正 = 失电子，负 = 得电子；|charge| > kMaxAbsCharge invalid）。
    ElectronConfigResult compute(const std::string& symbolOrZ, int charge = 0) const;

    // 按原子序数计算；查不到元素同样返回 invalid + error。
    ElectronConfigResult computeByZ(int z, int charge = 0) const;

private:
    ElectronConfigResult computeForMeta(const ElementMeta& meta, int charge) const;

    const ElementDatabase& db_;
};

// 便捷入口：用 activeDatabase() 绑定的当前库；没有绑定库时返回 invalid。
ElectronConfigResult computeElectronConfig(const std::string& symbolOrZ, int charge = 0);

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

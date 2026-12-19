// src/chemistry/electron_config.cpp
// 第 30 天：填充、例外补丁、壳层汇总（轨道展开与排布式字符串在 D31 加入）。
//
// 关键约定：
//   - 错误不用异常（D3）：ElectronConfigResult.valid / error 表达；所有错误信息英文 ASCII。
//   - 例外是补丁（D2）：只改 exceptions[Z] 里列出的亚层，其余保持 Aufbau 结果；
//     补丁指向不存在的亚层、超容量、改完总电子不等于 Z 都算数据错误，返回 invalid。
//   - 分层：chemistry/ 不 include glad / GLFW / ImGui / glm。

#include "chemistry/electron_config.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace chemistry
{

namespace
{

// l -> 亚层字母；用于错误信息与 D31 排布式。越界返回 '?'（loader 已限制 l<=3，这里只防御）。
char subshellLetter(int l)
{
    switch (l)
    {
        case 0: return 's';
        case 1: return 'p';
        case 2: return 'd';
        case 3: return 'f';
        default: return '?';
    }
}

std::string subshellName(int n, int l)
{
    return std::to_string(n) + std::string(1, subshellLetter(l));
}

} // namespace

ElectronConfigResult ElectronConfigEngine::compute(const std::string& symbolOrZ,
                                                   int                charge) const
{
    ElectronConfigResult result;
    if (symbolOrZ.empty())
    {
        result.error = "unknown element: ";
        return result;
    }

    const int z = db_.parseInput(symbolOrZ);
    if (z == 0)
    {
        result.error = "unknown element: " + symbolOrZ;
        return result;
    }

    const ElementMeta* meta = db_.findByZ(z);
    if (meta == nullptr)
    {
        result.error = "unknown element: " + symbolOrZ;
        return result;
    }
    return computeForMeta(*meta, charge);
}

ElectronConfigResult ElectronConfigEngine::computeByZ(int z, int charge) const
{
    ElectronConfigResult result;
    const ElementMeta*   meta = db_.findByZ(z);
    if (meta == nullptr)
    {
        result.error = "unknown element: " + std::to_string(z);
        return result;
    }
    return computeForMeta(*meta, charge);
}

ElectronConfigResult ElectronConfigEngine::computeForMeta(const ElementMeta& meta,
                                                          int                charge) const
{
    ElectronConfigResult result;
    result.meta   = meta;
    result.charge = charge;

    // D30 只做中性原子；电荷修正在 D36 实现（先显式报错，不静默返回中性排布）。
    if (charge != 0)
    {
        result.error = "charge correction is not implemented yet (scheduled D36)";
        return result;
    }

    // ---- 第 2 步：按 rank 顺序填充 ----
    const std::vector<Subshell>& order = aufbauSubshells();
    std::vector<int>             counts(order.size(), 0);
    int                          remaining = meta.Z;
    for (std::size_t i = 0; i < order.size() && remaining > 0; ++i)
    {
        const int take = std::min(remaining, order[i].capacity());
        counts[i]      = take;
        remaining     -= take;
    }
    if (remaining > 0)
    {
        result.error = "not enough subshell capacity for Z=" + std::to_string(meta.Z);
        return result;
    }

    // ---- 第 3 步：应用 exceptions[Z] 补丁（按 (n,l) 覆盖）----
    const std::vector<ExceptionPatch>& patches = db_.exceptionsFor(meta.Z);
    for (const ExceptionPatch& patch : patches)
    {
        std::size_t index = order.size();
        for (std::size_t i = 0; i < order.size(); ++i)
        {
            if (order[i].n == patch.n && order[i].l == patch.l)
            {
                index = i;
                break;
            }
        }
        if (index == order.size())
        {
            result.error = "exception patch " + subshellName(patch.n, patch.l) +
                           " matches no Aufbau subshell";
            return result;
        }
        if (patch.electrons < 0)
        {
            result.error = "exception patch " + subshellName(patch.n, patch.l) +
                           " has negative electron count";
            return result;
        }
        if (patch.electrons > order[index].capacity())
        {
            result.error = "exception patch " + subshellName(patch.n, patch.l) +
                           " over capacity (" + std::to_string(patch.electrons) + " > " +
                           std::to_string(order[index].capacity()) + ")";
            return result;
        }
        counts[index] = patch.electrons;
    }

    // ---- 第 4 步：校验总电子数，再按 n 汇总壳层 ----
    int total = 0;
    for (int c : counts) total += c;
    if (total != meta.Z)
    {
        result.error = "total " + std::to_string(total) + " != " + std::to_string(meta.Z);
        return result;
    }

    result.totalElectrons = total;
    result.shellElectrons.fill(0);
    result.subshells.clear();
    result.subshells.reserve(order.size());
    for (std::size_t i = 0; i < order.size(); ++i)
    {
        if (counts[i] <= 0) continue;
        SubshellResult item;
        item.key       = order[i];
        item.electrons = counts[i];
        // D31：轨道展开（Pauli + Hund）填入 item.orbitals；D31：拼 configText / configAscii。
        result.subshells.push_back(std::move(item));
        if (order[i].n >= 1 && order[i].n <= 7)
            result.shellElectrons[static_cast<std::size_t>(order[i].n)] += counts[i];
    }

    result.valid = true;
    result.error.clear();
    return result;
}

ElectronConfigResult computeElectronConfig(const std::string& symbolOrZ, int charge)
{
    ElectronConfigResult result;
    const ElementDatabase* db = activeDatabase();
    if (db == nullptr)
    {
        result.error = "no active element database";
        return result;
    }
    return ElectronConfigEngine(*db).compute(symbolOrZ, charge);
}

} // namespace chemistry

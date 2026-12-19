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

// 展开后的轨道列表 -> ASCII 排布式字符串：按「n 升序，同 n 按 l 升序」拼接，
// 只含 electrons > 0 的亚层，例如 "1s2 2s2 2p4"（D10：只输出 ASCII，不用上标）。
std::string buildConfigText(const std::vector<SubshellResult>& subshells)
{
    std::vector<const SubshellResult*> ordered;
    ordered.reserve(subshells.size());
    for (const SubshellResult& item : subshells)
        ordered.push_back(&item);
    std::sort(ordered.begin(), ordered.end(),
              [](const SubshellResult* a, const SubshellResult* b)
              {
                  if (a->key.n != b->key.n) return a->key.n < b->key.n;
                  return a->key.l < b->key.l;
              });

    std::string text;
    for (const SubshellResult* item : ordered)
    {
        if (item->electrons <= 0) continue;
        if (!text.empty()) text.push_back(' ');
        text += subshellName(item->key.n, item->key.l);
        text += std::to_string(item->electrons);
    }
    return text;
}

// 轨道展开（泡利不相容 + 洪特规则）：
//   亚层有 e 个电子、m = 2l+1 个空间轨道；
//   先按洪特规则单占：single = min(e, m)，前 single 个轨道各放一个 spinUp；
//   余下 pairs = e - single 个电子再成对：前 pairs 个轨道各补一个 spinDown；
//   ml 从 -l 递增到 +l（第一个轨道 ml=-l）。
void fillOrbitals(int l, int electrons, std::vector<OrbitalState>* orbitals)
{
    orbitals->clear();
    const int m = 2 * l + 1;
    orbitals->resize(static_cast<std::size_t>(m));
    const int single = std::min(electrons, m);
    const int pairs  = electrons - single;
    for (int k = 0; k < m; ++k)
    {
        OrbitalState& o = (*orbitals)[static_cast<std::size_t>(k)];
        o.ml       = k - l;
        o.spinUp   = (k < single);
        o.spinDown = (k < pairs);
    }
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
        fillOrbitals(order[i].l, counts[i], &item.orbitals);
        result.subshells.push_back(std::move(item));
        if (order[i].n >= 1 && order[i].n <= 7)
            result.shellElectrons[static_cast<std::size_t>(order[i].n)] += counts[i];
    }

    // ---- 第 5 步（D31）：ASCII 排布式字符串（按 n、l 排，与 subshells 的 rank 顺序不同）----
    result.configText  = buildConfigText(result.subshells);
    result.configAscii = result.configText;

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

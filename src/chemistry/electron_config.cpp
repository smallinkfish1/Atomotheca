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
    // D37：中性结果走缓存（返回值版本做一次拷贝以兼容旧调用点）；离子现算不缓存。
    if (charge == 0) return *getCachedByZ(z);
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
    if (charge == 0) return *getCachedByZ(z);
    return computeForMeta(*meta, charge);
}

const ElectronConfigResult* ElectronConfigEngine::getCachedByZ(int z) const
{
    if (z < 1 || z >= kCacheSlots) return nullptr;
    std::optional<ElectronConfigResult>& slot = cache_[static_cast<std::size_t>(z)];
    if (slot.has_value())
    {
        ++cacheHits_;
        return &*slot;
    }

    const ElementMeta* meta = db_.findByZ(z);
    if (meta == nullptr) return nullptr;   // 无效 Z 不占缓存、不计入统计

    // 固定数组里的 optional：emplace 只构造内部对象，不搬动已返回的指针。
    slot.emplace(computeForMeta(*meta, 0));
    ++cacheMisses_;
    return &*slot;
}

ElectronConfigResult ElectronConfigEngine::computeForMeta(const ElementMeta& meta,
                                                          int                charge) const
{
    ElectronConfigResult result;
    result.meta   = meta;
    result.charge = charge;

    // D36：电荷绝对值上限。先于填充检查，坏参数不进入任何计算。
    if (charge > kMaxAbsCharge || charge < -kMaxAbsCharge)
    {
        result.error = "charge " + std::to_string(charge) + " is out of supported range [-" +
                       std::to_string(kMaxAbsCharge) + ", " + std::to_string(kMaxAbsCharge) + "]";
        return result;
    }

    // ---- 第 2 步：按 rank 顺序填充中性原子 ----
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

    // ---- 第 4 步：校验中性总电子数，建亚层列表（先只放有电子的）----
    int total = 0;
    for (int c : counts) total += c;
    if (total != meta.Z)
    {
        result.error = "total " + std::to_string(total) + " != " + std::to_string(meta.Z);
        return result;
    }

    result.subshells.clear();
    result.subshells.reserve(order.size());
    for (std::size_t i = 0; i < order.size(); ++i)
    {
        if (counts[i] <= 0) continue;
        SubshellResult item;
        item.key       = order[i];
        item.electrons = counts[i];
        result.subshells.push_back(std::move(item));
    }

    // ---- 第 5 步（D36）：电荷修正 ----
    if (charge > 0)
    {
        // 阳离子：从最外层开始逐个失电子（n 大先、同 n 时 l 大先）；
        // 外层全空后自然轮到内层。被剥空的亚层保留（electrons = 0），
        // 能级图要画出「4s 空了」这一行。
        for (int k = 0; k < charge; ++k)
        {
            int best = -1;
            for (std::size_t i = 0; i < result.subshells.size(); ++i)
            {
                const SubshellResult& item = result.subshells[i];
                if (item.electrons <= 0) continue;
                if (best < 0)
                {
                    best = static_cast<int>(i);
                    continue;
                }
                const Subshell& cur  = item.key;
                const Subshell& keep = result.subshells[static_cast<std::size_t>(best)].key;
                if (cur.n > keep.n || (cur.n == keep.n && cur.l > keep.l))
                    best = static_cast<int>(i);
            }
            if (best < 0)
            {
                result.error = "cannot remove " + std::to_string(charge) + " electrons from " +
                               meta.symbol + " (only " + std::to_string(meta.Z) + ")";
                result.totalElectrons = 0;
                return result;
            }
            --result.subshells[static_cast<std::size_t>(best)].electrons;
        }
    }
    else if (charge < 0)
    {
        // 阴离子：按 Aufbau 顺序找第一个没住满的亚层，往里塞电子
        for (int k = 0; k < -charge; ++k)
        {
            bool placed = false;
            for (const Subshell& s : order)
            {
                SubshellResult* target = nullptr;
                for (SubshellResult& item : result.subshells)
                {
                    if (item.key.n == s.n && item.key.l == s.l)
                    {
                        target = &item;
                        break;
                    }
                }
                if (target == nullptr)
                {
                    SubshellResult created;
                    created.key       = s;
                    created.electrons = 1;
                    result.subshells.push_back(created);
                    placed = true;
                    break;
                }
                if (target->electrons < s.capacity())
                {
                    ++target->electrons;
                    placed = true;
                    break;
                }
            }
            if (!placed)
            {
                result.error = "no empty subshell left for charge " + std::to_string(charge);
                result.totalElectrons = 0;
                return result;
            }
        }
        std::sort(result.subshells.begin(), result.subshells.end(),
                  [](const SubshellResult& a, const SubshellResult& b)
                  { return a.key.rank < b.key.rank; });
    }

    // ---- 重新展开轨道、汇总壳层与电子数 ----
    result.shellElectrons.fill(0);
    int ionTotal = 0;
    for (SubshellResult& item : result.subshells)
    {
        fillOrbitals(item.key.l, item.electrons, &item.orbitals);
        ionTotal += item.electrons;
        if (item.key.n >= 1 && item.key.n <= 7)
            result.shellElectrons[static_cast<std::size_t>(item.key.n)] += item.electrons;
    }
    result.totalElectrons = ionTotal;

    if (ionTotal != meta.Z - charge)
    {
        result.error = "total " + std::to_string(ionTotal) + " != " +
                       std::to_string(meta.Z - charge);
        return result;
    }

    // ---- 第 6 步（D31）：ASCII 排布式字符串 ----
    result.configText = buildConfigText(result.subshells);
    if (result.configText.empty()) result.configText = "(empty)";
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

std::string ionLabel(const std::string& symbol, int charge)
{
    std::string text = symbol;
    if (charge != 0)
    {
        if (charge > 1 || charge < -1)
            text += std::to_string(charge > 0 ? charge : -charge);
        text += (charge > 0) ? '+' : '-';
    }
    return text;
}

int highestShell(const std::array<int, 8>& shells)
{
    for (int n = 7; n >= 1; --n)
    {
        if (shells[static_cast<std::size_t>(n)] > 0) return n;
    }
    return 0;
}

std::string formatShells(const std::array<int, 8>& shells)
{
    const int last = highestShell(shells);
    std::string text;
    for (int n = 1; n <= last; ++n)
    {
        if (n > 1) text += ' ';
        text += std::to_string(shells[static_cast<std::size_t>(n)]);
    }
    return text;
}

std::string formatFillOrder(const std::vector<SubshellResult>& subshells)
{
    std::string text;
    for (const SubshellResult& item : subshells)
    {
        if (item.electrons <= 0) continue;
        if (!text.empty()) text.push_back(' ');
        text += subshellName(item.key.n, item.key.l);
        text += std::to_string(item.electrons);
    }
    if (text.empty()) text = "(empty)";
    return text;
}

} // namespace chemistry

// src/chemistry/transition.cpp
// 第 33 天：电子跃迁（D26 实现迁入 chemistry 命名空间，内核不变）。
//
// 本文件随 D26 跃迁实现一起迁入 chemistry/，是 chemistry/ 里第二个解析 JSON 的文件
// （除 element_database.cpp 外，D33 为 transitions.json 放行）；不 include 任何图形库。
// 允许 include nlohmann/json 的完整清单见 docs/data-sources.md。

#include "chemistry/transition.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <utility>

using json = nlohmann::json;

namespace chemistry
{

namespace
{

// 手算常数：E_n = -13.6 eV * Z^2 / n^2，hc = 1239.84 eV*nm。
// 和课本上「13.6 * (1/4 - 1/9) = 1.889 eV → 656 nm」这套算法逐位对得上，
// 不用更精确的 Rydberg 频率只是为了让手算能被复现（差 0.05 nm）。
constexpr double kRydbergEv = 13.6;
constexpr double kHcEvNm    = 1239.841984;

bool finitePositive(double v)
{
    return std::isfinite(v) && v > 0.0;
}

// 读 from / to 里的 { n, l }，带定位与范围检查
bool readLevel(const json& node, const std::string& where, int* n, int* l,
               std::string* error)
{
    if (!node.is_object())
    {
        *error = where + " must be an object with integer n and l";
        return false;
    }
    if (!node.contains("n") || !node["n"].is_number_integer() ||
        !node.contains("l") || !node["l"].is_number_integer())
    {
        *error = where + " needs integer n and l";
        return false;
    }
    *n = node["n"].get<int>();
    *l = node["l"].get<int>();
    if (*n < 1 || *n > 7 || *l < 0 || *l > 3 || *l >= *n)
    {
        *error = where + " is not a valid subshell (n " + std::to_string(*n) +
                 ", l " + std::to_string(*l) + ")";
        return false;
    }
    return true;
}

} // namespace

bool isHydrogenLike(const ElementMeta& e, int charge)
{
    // 净电子数恰好为 1：H、He+、Li2+ …… 能量只依赖 n 与 Z，可以用 Rydberg。
    return e.Z - charge == 1;
}

double hydrogenWavelengthNm(int z, int nFrom, int nTo)
{
    if (z < 1 || nFrom < 1 || nTo < 1 || nFrom >= nTo) return 0.0;

    const double nf = static_cast<double>(nFrom);
    const double nt = static_cast<double>(nTo);
    const double zz = static_cast<double>(z) * static_cast<double>(z);

    // E = -Ry * Z^2 / n^2  =>  dE = Ry * Z^2 * (1/nf^2 - 1/nt^2)
    const double dE = kRydbergEv * zz * (1.0 / (nf * nf) - 1.0 / (nt * nt));
    if (dE <= 0.0) return 0.0;
    return kHcEvNm / dE;
}

double transitionWavelengthNm(const ElementMeta& e, int charge,
                              int fromN, int fromL, int toN, int toL,
                              const TransitionDatabase& db)
{
    (void)fromL;
    (void)toL;
    if (isHydrogenLike(e, charge))
        return hydrogenWavelengthNm(e.Z, fromN, toN);

    const Transition* t = db.find(e.Z, fromN, fromL, toN, toL);
    return (t != nullptr) ? t->wavelengthNm : 0.0;
}

bool isVisibleWavelength(double nm)
{
    return finitePositive(nm) && nm >= 380.0 && nm <= 780.0;
}

const char* wavelengthBandName(double nm)
{
    if (!finitePositive(nm)) return "n/a";
    if (nm < 380.0)  return "ultraviolet";
    if (nm > 780.0)  return "infrared";
    if (nm < 450.0)  return "violet";
    if (nm < 495.0)  return "blue";
    if (nm < 570.0)  return "green";
    if (nm < 590.0)  return "yellow";
    if (nm < 620.0)  return "orange";
    return "red";                       // 645..780 是纯红，656 nm 落在这里
}

std::array<float, 3> wavelengthToRgb(double nm)
{
    // 不可见（<380 / >780）返回白色：白色不代表任何光谱色，
    // 是在说「这里没有颜色可看」，配合 "ultraviolet" / "infrared" 的文字。
    if (!isVisibleWavelength(nm)) return { 1.0f, 1.0f, 1.0f };

    // 分段线性近似。节点按肉眼能分出的色带定，645 nm 起就是纯红 ——
    // H-alpha 656 nm 必须落在「红」而不是橙红。
    struct Stop { double nm; float r, g, b; };
    static const Stop kStops[] = {
        { 380.0, 0.30f, 0.00f, 0.55f },   // 紫
        { 440.0, 0.05f, 0.00f, 1.00f },   // 蓝紫
        { 490.0, 0.00f, 0.80f, 1.00f },   // 青蓝
        { 510.0, 0.00f, 1.00f, 0.25f },   // 绿
        { 580.0, 1.00f, 0.95f, 0.00f },   // 黄
        { 620.0, 1.00f, 0.35f, 0.00f },   // 橙
        { 645.0, 1.00f, 0.00f, 0.00f },   // 红
        { 780.0, 0.70f, 0.00f, 0.00f },   // 深红
    };
    constexpr int kN = static_cast<int>(sizeof(kStops) / sizeof(kStops[0]));

    for (int i = 0; i + 1 < kN; ++i)
    {
        if (nm <= kStops[i + 1].nm)
        {
            const double span = kStops[i + 1].nm - kStops[i].nm;
            const float  u    = (span > 0.0) ? static_cast<float>((nm - kStops[i].nm) / span)
                                             : 0.0f;
            return {
                kStops[i].r + (kStops[i + 1].r - kStops[i].r) * u,
                kStops[i].g + (kStops[i + 1].g - kStops[i].g) * u,
                kStops[i].b + (kStops[i + 1].b - kStops[i].b) * u,
            };
        }
    }
    return { 0.70f, 0.00f, 0.00f };
}

bool highestOccupied(const ElectronConfigResult& config, Subshell* out)
{
    bool     found   = false;
    int      bestRank = -1;
    Subshell best;

    for (const SubshellResult& item : config.subshells)
    {
        if (item.electrons <= 0) continue;
        if (!found || item.key.rank > bestRank)
        {
            found    = true;
            bestRank = item.key.rank;
            best     = item.key;
        }
    }
    if (!found) return false;
    if (out != nullptr) *out = best;
    return true;
}

std::vector<Subshell> excitationTargets(const ElectronConfigResult& config, int count)
{
    std::vector<Subshell> targets;
    if (count <= 0) return targets;

    Subshell homo;
    if (!highestOccupied(config, &homo)) return targets;   // 没有电子就没法激发

    for (const Subshell& s : aufbauSubshells())
    {
        if (s.rank <= homo.rank) continue;

        // 「没有电子」而不是「行不存在」：阳离子剥电子后原亚层会留在表里
        // （Na+ 的 3s = 0），它仍是 HOMO 之上第一个空亚层，不能跳过。
        bool occupied = false;
        for (const SubshellResult& item : config.subshells)
        {
            if (item.key.n == s.n && item.key.l == s.l && item.electrons > 0)
            {
                occupied = true;
                break;
            }
        }
        if (occupied) continue;

        targets.push_back(s);
        if (static_cast<int>(targets.size()) >= count) break;
    }
    return targets;
}

// ------------------------------------------------------------
//  transitions.json
// ------------------------------------------------------------

const Transition* TransitionDatabase::find(int z, int fromN, int fromL,
                                           int toN, int toL) const
{
    for (const Transition& t : list_)
    {
        if (t.z == z && t.fromN == fromN && t.fromL == fromL &&
            t.toN == toN && t.toL == toL)
            return &t;
    }
    return nullptr;
}

void TransitionDatabase::clear()
{
    list_.clear();
}

bool TransitionDatabase::loadFromFile(const std::string& path, std::string* error)
{
    std::string dummy;
    std::string* err = error ? error : &dummy;
    err->clear();

    std::ifstream file(path);
    if (!file.is_open())
    {
        *err = "cannot open transition file: " + path;
        return false;
    }

    json root;
    try
    {
        file >> root;
    }
    catch (const json::parse_error& e)
    {
        *err = "JSON parse failed (byte offset " + std::to_string(e.byte) + "): " + e.what();
        return false;
    }

    if (!root.is_object() || !root.contains("transitions") ||
        !root["transitions"].is_array())
    {
        *err = "transition file top level must be an object with an array field \"transitions\"";
        return false;
    }
    const json& arr = root["transitions"];
    if (arr.empty())
    {
        *err = "the \"transitions\" array is empty";
        return false;
    }

    // 先解析到临时表，全部通过再替换（和元素库、晶体库同一个原则）。
    std::vector<Transition> parsed;
    parsed.reserve(arr.size());

    for (std::size_t i = 0; i < arr.size(); ++i)
    {
        const std::string where = "transitions[" + std::to_string(i) + "]";
        const json& node = arr[i];

        if (!node.is_object())
        {
            *err = where + " is not an object";
            return false;
        }
        if (!node.contains("z") || !node["z"].is_number_integer())
        {
            *err = where + " is missing integer field z";
            return false;
        }

        Transition t;
        t.z = node["z"].get<int>();
        if (t.z < 1 || t.z > 118)
        {
            *err = where + " z must be within 1..118, got " + std::to_string(t.z);
            return false;
        }

        if (!node.contains("from") || !node.contains("to"))
        {
            *err = where + " needs object fields from and to";
            return false;
        }
        std::string reason;
        if (!readLevel(node["from"], where + " from", &t.fromN, &t.fromL, &reason) ||
            !readLevel(node["to"],   where + " to",   &t.toN,   &t.toL,   &reason))
        {
            *err = reason;
            return false;
        }

        // 只收「低能 → 高能」的吸收方向；写成反向会在查找时找不到，
        // 也会让「这到底是激发还是发射」说不清 —— 发射用同一条记录反过来读。
        // 能量次序键就是 Madelung 的 (n+l, n)，越小越先填。
        auto energyKey = [](int n, int l) { return std::pair<int, int>{ n + l, n }; };
        if (energyKey(t.toN, t.toL) <= energyKey(t.fromN, t.fromL))
        {
            *err = where + " from must be lower in energy than to (Madelung order); "
                   "store the absorption direction only";
            return false;
        }

        if (!node.contains("wavelengthNm") || !node["wavelengthNm"].is_number())
        {
            *err = where + " is missing number field wavelengthNm";
            return false;
        }
        t.wavelengthNm = node["wavelengthNm"].get<double>();
        if (!finitePositive(t.wavelengthNm))
        {
            *err = where + " wavelengthNm must be a finite positive number, got " +
                   std::to_string(t.wavelengthNm);
            return false;
        }

        // note 必填：每条都是「示意」，来源/谱线名要跟着数据走，
        // 不然下一个人会把示意值当成精确光谱数据引用。
        if (!node.contains("note") || !node["note"].is_string() ||
            node["note"].get<std::string>().empty())
        {
            *err = where + " is missing non-empty string field note";
            return false;
        }
        t.note = node["note"].get<std::string>();

        for (const Transition& prev : parsed)
        {
            if (prev.z == t.z && prev.fromN == t.fromN && prev.fromL == t.fromL &&
                prev.toN == t.toN && prev.toL == t.toL)
            {
                *err = where + " duplicates an earlier " + std::to_string(t.z) + " " +
                       subshellName(t.fromN, t.fromL) + " -> " +
                       subshellName(t.toN, t.toL);
                return false;
            }
        }
        parsed.push_back(std::move(t));
    }

    list_.swap(parsed);
    return true;
}

} // namespace chemistry

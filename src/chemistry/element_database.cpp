// src/chemistry/element_database.cpp
// 第 28 天：schema v2 元素数据文件的加载、逐字段校验、查询与分类推导。
//
// 本文件是 schema v2 数据文件解析的入口（D12 允许 include nlohmann/json；D33 起
// chemistry/ 里另有 transition.cpp 解析 transitions.json）。
// UI / scene 一律通过 ElementDatabase / TransitionDatabase 查询，不自己读 JSON。
// 不 include 任何图形库。

#include "chemistry/element_database.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <string>
#include <utility>

using json = nlohmann::json;

namespace chemistry
{

namespace
{

constexpr int         kMaxZ = 118;
const ElementDatabase* g_active = nullptr;

std::string toLowerAscii(std::string text)
{
    for (char& c : text)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return text;
}

bool isAsciiDigits(const std::string& text)
{
    if (text.empty()) return false;
    for (const char c : text)
    {
        if (c < '0' || c > '9') return false;
    }
    return true;
}

// ---------- 字段读取助手：统一把报错写成「路径: 原因」 ----------

bool readIntInRange(const json& node, const char* key, const std::string& at,
                    int lo, int hi, int* out, std::string* err)
{
    if (!node.contains(key))
    {
        *err = at + "." + key + ": missing required field";
        return false;
    }
    const json& value = node[key];
    if (!value.is_number_integer())
    {
        *err = at + "." + key + ": expected integer, got " + value.type_name();
        return false;
    }
    const long long x = value.get<long long>();
    if (x < static_cast<long long>(lo) || x > static_cast<long long>(hi))
    {
        *err = at + "." + key + ": out of range " + std::to_string(lo) + ".." +
               std::to_string(hi) + " (got " + std::to_string(x) + ")";
        return false;
    }
    *out = static_cast<int>(x);
    return true;
}

bool readStringField(const json& node, const char* key, const std::string& at,
                     std::string* out, std::string* err)
{
    if (!node.contains(key))
    {
        *err = at + "." + key + ": missing required field";
        return false;
    }
    const json& value = node[key];
    if (!value.is_string())
    {
        *err = at + "." + key + ": expected string, got " + value.type_name();
        return false;
    }
    *out = value.get<std::string>();
    if (out->empty())
    {
        *err = at + "." + key + ": must not be empty";
        return false;
    }
    return true;
}

// 可空数值字段：必须是 number 或 null；缺失（字段不存在）按错误处理而不是当成 null。
bool readOptionalNumber(const json& node, const char* key, const std::string& at,
                        double minExclusive, double maxInclusive,
                        std::optional<float>* out, std::string* err)
{
    if (!node.contains(key))
    {
        *err = at + "." + key + ": missing required field (write null when the value is unknown)";
        return false;
    }
    const json& value = node[key];
    if (value.is_null())
    {
        *out = std::nullopt;
        return true;
    }
    if (!value.is_number())
    {
        *err = at + "." + key + ": expected number or null, got " + value.type_name();
        return false;
    }
    const double x = value.get<double>();
    if (!std::isfinite(x) || x <= minExclusive || x > maxInclusive)
    {
        *err = at + "." + key + ": value out of allowed range";
        return false;
    }
    *out = static_cast<float>(x);
    return true;
}

// block 与 (period, group, Z) 是否自洽。
bool placementProblem(const ElementMeta& e, std::string* reason)
{
    switch (e.block)
    {
    case 's':
        if (e.group == 1 || e.group == 2) return false;
        // He 是 s 区却放在第 18 族（第一周期只有 1s，排在最右列）
        if (e.Z == 2 && e.period == 1 && e.group == 18) return false;
        *reason = "block 's' only fits group 1, 2, or He at group 18";
        return true;
    case 'p':
        if (e.period >= 2 && e.group >= 13) return false;
        *reason = "block 'p' only fits periods 2..7 and groups 13..18";
        return true;
    case 'd':
        if (e.period >= 4 && e.group >= 3 && e.group <= 12) return false;
        *reason = "block 'd' only fits periods 4..7 and groups 3..12";
        return true;
    case 'f':
        if (e.group == 3 && e.period >= 6 &&
            ((e.Z >= 57 && e.Z <= 71) || (e.Z >= 89 && e.Z <= 103)))
            return false;
        *reason = "block 'f' only fits group 3, period 6/7, Z 57..71 or 89..103";
        return true;
    default:
        *reason = "unknown block";
        return true;
    }
}

// 解析 elements[i]；不写回任何全局状态。
bool parseElement(const json& node, std::size_t i, ElementMeta* out, std::string* err)
{
    const std::string base = "elements[" + std::to_string(i) + "]";
    if (!node.is_object())
    {
        *err = base + ": expected an object";
        return false;
    }

    ElementMeta e;

    if (!readIntInRange(node, "Z", base, 1, kMaxZ, &e.Z, err)) return false;

    // 符号：1–2 个 ASCII 字母，首字母大写（"Fe" / "H"）
    if (!readStringField(node, "symbol", base, &e.symbol, err)) return false;
    bool symbolOk = (e.symbol.size() == 1 || e.symbol.size() == 2);
    if (symbolOk)
    {
        const char c0 = e.symbol[0];
        symbolOk = (c0 >= 'A' && c0 <= 'Z');
        if (symbolOk && e.symbol.size() == 2)
        {
            const char c1 = e.symbol[1];
            symbolOk = (c1 >= 'a' && c1 <= 'z');
        }
    }
    if (!symbolOk)
    {
        *err = base + ".symbol: must be 1-2 ASCII letters, uppercase first (e.g. Fe)";
        return false;
    }

    if (!readStringField(node, "name_en", base, &e.nameEn, err)) return false;
    if (!readStringField(node, "name_cn", base, &e.nameCn, err)) return false;

    if (!readIntInRange(node, "period", base, 1, 7, &e.period, err)) return false;
    if (!readIntInRange(node, "group", base, 1, 18, &e.group, err)) return false;

    std::string blockText;
    if (!readStringField(node, "block", base, &blockText, err)) return false;
    if (blockText.size() != 1 || std::string("spdf").find(blockText[0]) == std::string::npos)
    {
        *err = base + ".block: must be one of s, p, d, f";
        return false;
    }
    e.block = blockText[0];

    std::string placement;
    if (placementProblem(e, &placement))
    {
        *err = base + ".block: " + placement + " (period " + std::to_string(e.period) +
               ", group " + std::to_string(e.group) + ")";
        return false;
    }

    // ---- 保留的既有字段（D7）----
    if (!node.contains("atomic_mass"))
    {
        *err = base + ".atomic_mass: missing required field";
        return false;
    }
    if (!node["atomic_mass"].is_number())
    {
        *err = base + ".atomic_mass: expected number, got " + node["atomic_mass"].type_name();
        return false;
    }
    e.atomicMass = node["atomic_mass"].get<double>();
    if (!std::isfinite(e.atomicMass) || e.atomicMass <= 0.0 || e.atomicMass > 400.0)
    {
        *err = base + ".atomic_mass: must be a positive number up to 400";
        return false;
    }

    if (!readIntInRange(node, "neutron_count", base, 0, 200, &e.neutronCount, err))
        return false;

    if (!node.contains("cpk_color"))
    {
        *err = base + ".cpk_color: missing required field";
        return false;
    }
    {
        const json& color = node["cpk_color"];
        if (!color.is_array() || color.size() != 3)
        {
            *err = base + ".cpk_color: expected an array of 3 numbers in 0..1";
            return false;
        }
        for (std::size_t c = 0; c < 3; ++c)
        {
            if (!color[c].is_number())
            {
                *err = base + ".cpk_color[" + std::to_string(c) +
                       "]: expected number, got " + color[c].type_name();
                return false;
            }
            const double v = color[c].get<double>();
            if (!std::isfinite(v) || v < 0.0 || v > 1.0)
            {
                *err = base + ".cpk_color[" + std::to_string(c) +
                       "]: out of range 0..1";
                return false;
            }
            e.cpkColor[c] = static_cast<float>(v);
        }
    }

    // ---- schema v2 新字段 ----
    if (!readOptionalNumber(node, "electronegativity", base, 0.0, 4.5,
                            &e.electronegativity, err))
        return false;
    if (!readOptionalNumber(node, "covalent_radius", base, 0.0, 5.0,
                            &e.covalentRadius, err))
        return false;
    if (!readOptionalNumber(node, "vdw_radius", base, 0.0, 6.0,
                            &e.vdwRadius, err))
        return false;

    if (!node.contains("common_oxidation_states"))
    {
        *err = base + ".common_oxidation_states: missing required field (write [] when none)";
        return false;
    }
    {
        const json& ox = node["common_oxidation_states"];
        if (!ox.is_array())
        {
            *err = base + ".common_oxidation_states: expected an array of integers";
            return false;
        }
        int  previous = 0;
        bool hasPrevious = false;
        for (std::size_t k = 0; k < ox.size(); ++k)
        {
            const std::string at = base + ".common_oxidation_states[" + std::to_string(k) + "]";
            if (!ox[k].is_number_integer())
            {
                *err = at + ": expected integer, got " + ox[k].type_name();
                return false;
            }
            const long long x = ox[k].get<long long>();
            if (x < -8 || x > 8)
            {
                *err = at + ": out of range -8..8 (got " + std::to_string(x) + ")";
                return false;
            }
            if (hasPrevious && static_cast<int>(x) <= previous)
            {
                *err = at + ": must be strictly increasing without duplicates";
                return false;
            }
            previous = static_cast<int>(x);
            hasPrevious = true;
            e.commonOxidationStates.push_back(previous);
        }
    }

    if (!node.contains("common_ions"))
    {
        *err = base + ".common_ions: missing required field (write [] when there are no common ions)";
        return false;
    }
    {
        const json& ions = node["common_ions"];
        if (!ions.is_array())
        {
            *err = base + ".common_ions: expected an array";
            return false;
        }
        for (std::size_t k = 0; k < ions.size(); ++k)
        {
            const std::string at = base + ".common_ions[" + std::to_string(k) + "]";
            const json& ionNode = ions[k];
            if (!ionNode.is_object())
            {
                *err = at + ": expected an object";
                return false;
            }

            IonInfo info;
            if (!readIntInRange(ionNode, "charge", at, -8, 8, &info.charge, err))
                return false;
            if (info.charge == 0)
            {
                *err = at + ".charge: must be non-zero";
                return false;
            }

            if (!ionNode.contains("radius_pm"))
            {
                *err = at + ".radius_pm: missing required field";
                return false;
            }
            if (!ionNode["radius_pm"].is_number())
            {
                *err = at + ".radius_pm: expected number, got " + ionNode["radius_pm"].type_name();
                return false;
            }
            info.radiusPm = ionNode["radius_pm"].get<double>();
            if (!std::isfinite(info.radiusPm) || info.radiusPm < 0.0)
            {
                *err = at + ".radius_pm: must be 0 (no reliable value) or >= 1 pm";
                return false;
            }
            if (info.radiusPm > 0.0 && info.radiusPm < 1.0)
            {
                *err = at + ".radius_pm: must be 0 (no reliable value) or >= 1 pm (got " +
                       std::to_string(info.radiusPm) + ")";
                return false;
            }

            if (!readStringField(ionNode, "name_zh", at, &info.nameZh, err)) return false;

            for (const IonInfo& prev : e.commonIons)
            {
                if (prev.charge == info.charge)
                {
                    *err = at + ".charge: duplicate charge " + std::to_string(info.charge);
                    return false;
                }
            }
            e.commonIons.push_back(std::move(info));
        }
    }

    *out = std::move(e);
    return true;
}

// 解析顶层 exceptions；键是 Z 的十进制字符串，值是补丁数组。
bool parseExceptions(const json& root, const std::vector<ElementMeta>& elements,
                     std::vector<std::vector<ExceptionPatch>>* out, std::string* err)
{
    if (!root.contains("exceptions"))
    {
        *err = "exceptions: missing required field (write {} when there are no exceptions)";
        return false;
    }
    const json& ex = root["exceptions"];
    if (!ex.is_object())
    {
        *err = "exceptions: expected an object mapping Z to patch arrays";
        return false;
    }

    for (auto it = ex.begin(); it != ex.end(); ++it)
    {
        const std::string key = it.key();
        if (!isAsciiDigits(key) || key.size() > 3)
        {
            *err = "exceptions[" + key + "]: key must be a decimal atomic number";
            return false;
        }
        const int z = std::stoi(key);
        if (z < 1 || z > kMaxZ)
        {
            *err = "exceptions[" + key + "]: atomic number out of range 1.." + std::to_string(kMaxZ);
            return false;
        }

        const bool hasElement = std::any_of(
            elements.begin(), elements.end(),
            [z](const ElementMeta& e) { return e.Z == z; });
        if (!hasElement)
        {
            *err = "exceptions[" + key + "]: no element with Z=" + std::to_string(z) + " in elements";
            return false;
        }

        const json& patches = it.value();
        if (!patches.is_array())
        {
            *err = "exceptions[" + key + "]: expected an array of patches";
            return false;
        }

        std::vector<ExceptionPatch>& dest = (*out)[static_cast<std::size_t>(z)];
        for (std::size_t k = 0; k < patches.size(); ++k)
        {
            const std::string at = "exceptions[" + key + "][" + std::to_string(k) + "]";
            const json& node = patches[k];
            if (!node.is_object())
            {
                *err = at + ": expected an object";
                return false;
            }

            ExceptionPatch patch;
            if (!readIntInRange(node, "n", at, 1, 7, &patch.n, err)) return false;
            if (!readIntInRange(node, "l", at, 0, 3, &patch.l, err)) return false;
            if (patch.l >= patch.n)
            {
                *err = at + ".l: must be less than n (got n=" + std::to_string(patch.n) +
                       ", l=" + std::to_string(patch.l) + ")";
                return false;
            }
            const int capacity = 2 * (2 * patch.l + 1);
            if (!readIntInRange(node, "electrons", at, 0, capacity, &patch.electrons, err))
                return false;

            if (node.contains("note"))
            {
                if (!node["note"].is_string())
                {
                    *err = at + ".note: expected string, got " + node["note"].type_name();
                    return false;
                }
                patch.note = node["note"].get<std::string>();
            }

            for (const ExceptionPatch& prev : dest)
            {
                if (prev.n == patch.n && prev.l == patch.l)
                {
                    *err = at + ".n: duplicate patch for subshell n=" +
                           std::to_string(patch.n) + ", l=" + std::to_string(patch.l);
                    return false;
                }
            }
            dest.push_back(std::move(patch));
        }
    }
    return true;
}

} // namespace

// ============================================================
//  加载
// ============================================================

bool ElementDatabase::loadFromFile(const std::string& path, std::string* error)
{
    std::string  localError;
    std::string* err = error ? error : &localError;
    err->clear();

    std::ifstream file(path);
    if (!file.is_open())
    {
        *err = "cannot open file: " + path;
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

    if (!root.is_object())
    {
        *err = "JSON top level must be an object";
        return false;
    }

    if (!root.contains("schemaVersion") || !root["schemaVersion"].is_number_integer())
    {
        *err = "schemaVersion: expected integer 2";
        return false;
    }
    {
        long long schema = 0;
        try
        {
            schema = root["schemaVersion"].get<long long>();
        }
        catch (const std::exception& ex)
        {
            *err = std::string("schemaVersion: invalid value (") + ex.what() + ")";
            return false;
        }
        if (schema != 2)
        {
            *err = "schemaVersion: expected 2 (got " + std::to_string(schema) + ")";
            return false;
        }
    }

    if (!root.contains("elements") || !root["elements"].is_array())
    {
        *err = "elements: expected an array";
        return false;
    }
    const json& array = root["elements"];
    if (array.empty())
    {
        *err = "the \"elements\" array is empty";
        return false;
    }

    // 先解析到临时容器，全部成功再整体替换（失败不留下半份数据）。
    std::vector<ElementMeta> parsed;
    parsed.reserve(array.size());

    for (std::size_t i = 0; i < array.size(); ++i)
    {
        ElementMeta element;
        try
        {
            if (!parseElement(array[i], i, &element, err)) return false;
        }
        catch (const std::exception& ex)
        {
            *err = "elements[" + std::to_string(i) + "]: invalid field value (" + ex.what() + ")";
            return false;
        }

        for (std::size_t j = 0; j < parsed.size(); ++j)
        {
            if (parsed[j].Z == element.Z)
            {
                *err = "elements[" + std::to_string(i) + "].Z: duplicate atomic number " +
                       std::to_string(element.Z) + " (first at elements[" +
                       std::to_string(j) + "])";
                return false;
            }
            if (parsed[j].symbol == element.symbol)
            {
                *err = "elements[" + std::to_string(i) + "].symbol: duplicate symbol " +
                       element.symbol + " (first at elements[" + std::to_string(j) + "])";
                return false;
            }
        }
        parsed.push_back(std::move(element));
    }

    std::vector<std::vector<ExceptionPatch>> parsedExceptions(static_cast<std::size_t>(kMaxZ) + 1);
    try
    {
        if (!parseExceptions(root, parsed, &parsedExceptions, err)) return false;
    }
    catch (const std::exception& ex)
    {
        *err = std::string("exceptions: invalid field value (") + ex.what() + ")";
        return false;
    }

    // 按 Z 升序保存，findByZ 才能二分；输入顺序错了也照常工作。
    std::sort(parsed.begin(), parsed.end(),
              [](const ElementMeta& a, const ElementMeta& b) { return a.Z < b.Z; });

    elements_.swap(parsed);
    exceptions_.swap(parsedExceptions);
    return true;
}

// ============================================================
//  查询
// ============================================================

const ElementMeta* ElementDatabase::findByZ(int z) const
{
    const auto it = std::lower_bound(
        elements_.begin(), elements_.end(), z,
        [](const ElementMeta& e, int value) { return e.Z < value; });
    if (it == elements_.end() || it->Z != z) return nullptr;
    return &(*it);
}

const ElementMeta* ElementDatabase::findBySymbol(const std::string& sym) const
{
    if (sym.empty()) return nullptr;
    const std::string want = toLowerAscii(sym);
    for (const ElementMeta& e : elements_)
    {
        if (toLowerAscii(e.symbol) == want) return &e;
    }
    return nullptr;
}

int ElementDatabase::parseInput(const std::string& symbolOrZ) const
{
    if (symbolOrZ.empty()) return 0;

    if (isAsciiDigits(symbolOrZ))
    {
        if (symbolOrZ.size() > 3) return 0;
        int z = 0;
        for (const char c : symbolOrZ) z = z * 10 + (c - '0');
        return findByZ(z) ? z : 0;
    }

    const ElementMeta* element = findBySymbol(symbolOrZ);
    return element ? element->Z : 0;
}

const std::vector<ExceptionPatch>& ElementDatabase::exceptionsFor(int z) const
{
    static const std::vector<ExceptionPatch> kNone;
    if (z < 1 || z > kMaxZ) return kNone;
    const std::size_t index = static_cast<std::size_t>(z);
    if (index >= exceptions_.size()) return kNone;
    return exceptions_[index];
}

// ============================================================
//  分类推导（D4）
// ============================================================

std::string ElementDatabase::categoryOf(const ElementMeta& element) const
{
    // f 区两行：57–71 镧系，89–103 锕系（group=3 只是数据里的占位）
    if (element.block == 'f')
    {
        if (element.Z >= 57 && element.Z <= 71) return "lanthanide";
        if (element.Z >= 89 && element.Z <= 103) return "actinide";
        return "unknown";
    }

    // d 区整块是过渡金属（含 Zn / Cd / Hg 等填满 d 层的元素）
    if (element.block == 'd') return "transition-metal";

    if (element.group == 18) return "noble-gas";
    if (element.group == 17) return "halogen";
    if (element.Z == 1) return "nonmetal";        // H 在第 1 列但不是碱金属
    if (element.group == 1) return "alkali-metal";
    if (element.group == 2) return "alkaline-earth-metal";

    // p 区：按教科书常用划分（只影响周期表分类与底色，不动任何物性数据）
    static const int kMetalloids[] = { 5, 14, 32, 33, 51, 52 };     // B Si Ge As Sb Te
    static const int kNonmetals[]  = { 1, 6, 7, 8, 15, 16, 34 };    // H C N O P S Se
    for (const int z : kMetalloids)
    {
        if (element.Z == z) return "metalloid";
    }
    for (const int z : kNonmetals)
    {
        if (element.Z == z) return "nonmetal";
    }
    return "post-transition-metal";
}

// ============================================================
//  当前活动数据库
// ============================================================

void setActiveDatabase(const ElementDatabase* db)
{
    g_active = db;
}

const ElementDatabase* activeDatabase()
{
    return g_active;
}

} // namespace chemistry

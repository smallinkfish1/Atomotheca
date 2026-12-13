// src/orbital/element.cpp
// Atomotheca 数据层实现：JSON 解析、校验、电子排布、离子推算。
//
// 本文件唯一允许的外部依赖是 nlohmann/json（header-only）。
// 不 include 任何图形库。

#include "orbital/element.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <fstream>
#include <sstream>
#include <utility>

using json = nlohmann::json;

namespace orbital
{

// ============================================================
//  亚层基础
// ============================================================

int subshellCapacity(int l)
{
    // 一个轨道装 2 个电子（自旋相反），l 亚层有 (2l+1) 个轨道
    return 2 * (2 * l + 1);
}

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

std::string subshellName(const Subshell& s)
{
    return std::to_string(s.n) + subshellLetter(s.l);
}

bool isFull(const Subshell& s)
{
    return s.electrons >= subshellCapacity(s.l);
}

// ============================================================
//  排序
// ============================================================

std::vector<Subshell> sortByShell(std::vector<Subshell> subshells)
{
    std::sort(subshells.begin(), subshells.end(),
              [](const Subshell& a, const Subshell& b)
              {
                  if (a.n != b.n) return a.n < b.n;
                  return a.l < b.l;
              });
    return subshells;
}

std::vector<Subshell> sortByEnergy(std::vector<Subshell> subshells)
{
    // Madelung 规则：n+l 小的能量低、先填；n+l 相同时 n 小的先填。
    // 这条规则能自动产出经典的交错：4s(4+0=4) 排在 3d(3+2=5) 之前。
    std::sort(subshells.begin(), subshells.end(),
              [](const Subshell& a, const Subshell& b)
              {
                  const int sa = a.n + a.l;
                  const int sb = b.n + b.l;
                  if (sa != sb) return sa < sb;
                  return a.n < b.n;
              });
    return subshells;
}

std::string formatConfigOrdered(const std::vector<Subshell>& subshells)
{
    std::ostringstream oss;
    bool first = true;
    for (const Subshell& s : subshells)
    {
        if (s.electrons <= 0) continue;          // 空亚层不写进排布式
        if (!first) oss << ' ';
        oss << subshellName(s) << s.electrons;
        first = false;
    }
    if (first) oss << "(empty)";                  // 一个电子都没有（如 H+）
    return oss.str();
}

std::string formatConfig(const std::vector<Subshell>& subshells)
{
    // 入参可能没排过序，这里先按书写顺序排一份副本，保证输出稳定
    return formatConfigOrdered(sortByShell(subshells));
}

int countElectrons(const std::vector<Subshell>& subshells)
{
    int sum = 0;
    for (const Subshell& s : subshells) sum += s.electrons;
    return sum;
}

// ------------------------------------------------------------
//  按电子层聚合
// ------------------------------------------------------------
std::array<int, 8> electronsByShell(const std::vector<Subshell>& subshells)
{
    std::array<int, 8> shells {};
    for (const Subshell& s : subshells)
    {
        // n 从 1 开始，数组下标从 0 开始。数据层校验保证 n >= 1，
        // 但这里仍然挡一下越界：聚合函数被 2D 和 3D 两处调用，
        // 越界写内存比少算一个电子难查得多。
        if (s.n < 1 || s.n > 8) continue;
        shells[static_cast<std::size_t>(s.n - 1)] += s.electrons;
    }
    return shells;
}

int highestShell(const std::array<int, 8>& shells)
{
    for (int n = 8; n >= 1; --n)
    {
        if (shells[static_cast<std::size_t>(n - 1)] > 0)
            return n;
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
        text += std::to_string(shells[static_cast<std::size_t>(n - 1)]);
    }
    return text;
}

// ============================================================
//  离子
// ============================================================

std::string ionLabel(const std::string& symbol, int charge)
{
    std::string text = symbol;
    if (charge != 0)
    {
        // 惯例：电荷绝对值是 1 时不写数字，H+ 而不是 H1+
        if (charge > 1 || charge < -1)
            text += std::to_string(charge > 0 ? charge : -charge);
        text += (charge > 0) ? '+' : '-';
    }
    return text;
}

// Madelung 填充顺序的前若干个 (n, l)，n 最大算到 7 够用。
// 外层循环枚举 n+l（能量主要由它决定），内层枚举 n；
// 同 sum 时 n 小的先 —— 这就是 4s(4+0) 排在 3d(3+2) 之前的原因。
std::vector<std::pair<int, int>> energySequence()
{
    std::vector<std::pair<int, int>> seq;
    for (int sum = 1; sum <= 10; ++sum)
    {
        for (int n = 1; n <= sum; ++n)
        {
            const int l = sum - n;
            if (l < 0 || l > 3) continue;
            if (l >= n) continue;       // 物理上不存在的组合，如 1p、2d
            seq.emplace_back(n, l);
        }
    }
    return seq;
}

Ion Element::makeIon(int charge) const
{
    Ion ion;
    ion.charge    = charge;
    ion.subshells = sortByShell(subshells);

    if (charge > 0)
    {
        // ---- 阳离子：按「先失最外层」逐个剥电子 ----
        // 不能按 Aufbau 逆序剥！Fe 的填充顺序末尾是 4s，但 4s 是最外层，
        // 电离时 4s 先走，所以 Fe2+ 是 3d6，不是 3d4 4s2。
        for (int k = 0; k < charge; ++k)
        {
            int best = -1;
            for (int i = 0; i < static_cast<int>(ion.subshells.size()); ++i)
            {
                if (ion.subshells[i].electrons <= 0) continue;
                if (best < 0) { best = i; continue; }

                const Subshell& cur  = ion.subshells[i];
                const Subshell& keep = ion.subshells[best];
                // n 大的先失；n 相同时 l 大的先失
                if (cur.n > keep.n || (cur.n == keep.n && cur.l > keep.l))
                    best = i;
            }
            if (best < 0) break;             // 电子已经剥光，剩下的电荷无意义
            ion.subshells[best].electrons -= 1;
        }
    }
    else if (charge < 0)
    {
        // ---- 阴离子：按能级顺序找第一个没住满的亚层，往里塞 ----
        const std::vector<std::pair<int, int>> seq = energySequence();

        for (int k = 0; k < -charge; ++k)
        {
            for (const auto& nl : seq)
            {
                auto it = std::find_if(ion.subshells.begin(), ion.subshells.end(),
                                       [&](const Subshell& s)
                                       { return s.n == nl.first && s.l == nl.second; });

                if (it == ion.subshells.end())
                {
                    // 这个亚层还不存在 → 新建一个，装第 1 个电子
                    Subshell s;
                    s.n = nl.first;
                    s.l = nl.second;
                    s.electrons = 1;
                    ion.subshells.push_back(s);
                    break;
                }
                if (!isFull(*it))
                {
                    it->electrons += 1;
                    break;
                }
                // 住满了就继续看下一个能级
            }
        }
        ion.subshells = sortByShell(ion.subshells);
    }

    return ion;
}

// ============================================================
//  JSON 解析
// ============================================================

namespace
{

// 把 json 里一个对象读成 Subshell，顺便做范围检查
bool readSubshell(const json& node, Subshell* out, std::string* error)
{
    if (!node.is_object())
    {
        *error = "subshells 里的元素必须是对象";
        return false;
    }
    if (!node.contains("n") || !node["n"].is_number_integer())
    {
        *error = "subshell 缺少整数 n";
        return false;
    }
    if (!node.contains("l") || !node["l"].is_number_integer())
    {
        *error = "subshell 缺少整数 l";
        return false;
    }
    if (!node.contains("e") || !node["e"].is_number_integer())
    {
        *error = "subshell 缺少整数 e（电子数）";
        return false;
    }

    out->n         = node["n"].get<int>();
    out->l         = node["l"].get<int>();
    out->electrons = node["e"].get<int>();

    if (out->n < 1 || out->n > 7)
    {
        *error = "n 必须在 1..7 之间，实际 " + std::to_string(out->n);
        return false;
    }
    if (out->l < 0 || out->l > 3)
    {
        *error = "l 必须在 0..3 之间，实际 " + std::to_string(out->l);
        return false;
    }
    if (out->l >= out->n)
    {
        *error = "不存在 " + subshellName(*out) + " 这种亚层（要求 l < n）";
        return false;
    }
    if (out->electrons < 0 || out->electrons > subshellCapacity(out->l))
    {
        *error = subshellName(*out) + " 的电子数 " + std::to_string(out->electrons) +
                 " 超出容量 " + std::to_string(subshellCapacity(out->l));
        return false;
    }
    return true;
}

// 把文本左对齐补到 width 列，至少留一个空格分隔。
// 控制台报告的列对齐全靠它：离子名有 "H+"（2 字符）也有 "Fe3+"（4 字符）。
std::string padRight(const std::string& text, std::size_t width)
{
    return text.size() < width ? text + std::string(width - text.size(), ' ') : text + ' ';
}

// 离子半径的显示文本。
//   0      → "n/a"：该价态在六配位下没有可靠值（铬(Ⅵ)、锰(Ⅶ) 只以含氧酸根出现）
//   64.5   → "64.5 pm"
// 特意用 ostringstream 的默认浮点格式（6 位有效数字）：78 打 "78"、64.5 打 "64.5"，
// 与 JSON 里写的字面量一致。若用 std::fixed 会变成 "78.000000"，和文件对不上，
// 让人怀疑数据被改过。
std::string ionRadiusText(double pm)
{
    if (pm <= 0.0) return "n/a";
    std::ostringstream s;
    s << pm << " pm";
    return s.str();
}

// 校验一个元素是否自洽，返回空字符串表示通过
std::string validateElement(const Element& e)
{
    if (e.atomicNumber < 1 || e.atomicNumber > 118)
        return "atomicNumber 必须在 1..118 之间";

    if (e.subshells.empty())
        return "subshells 不能为空";

    // 同一元素里不能出现两个相同的 (n, l)
    for (std::size_t i = 0; i < e.subshells.size(); ++i)
    {
        for (std::size_t j = i + 1; j < e.subshells.size(); ++j)
        {
            if (e.subshells[i].n == e.subshells[j].n &&
                e.subshells[i].l == e.subshells[j].l)
                return "亚层重复: " + subshellName(e.subshells[i]);
        }
    }

    // 电子总数必须等于质子数，这一条能抓出绝大多数手写数据错误
    const int total = countElectrons(e.subshells);
    if (total != e.atomicNumber)
        return "亚层电子总数 " + std::to_string(total) +
               " 与原子序数 " + std::to_string(e.atomicNumber) + " 不符";

    // ---- D22 新增：中子数与区块 ----
    // 中子数不能为负。上限不校验：氢 0、氦 2 是合法的，而「中子数离谱地大」
    // 只可能是把质量数写成了原子量（55.845），那会被下面的整数解析先挡掉。
    if (e.neutronCount < 0)
        return "neutronCount 不能为负，得到 " + std::to_string(e.neutronCount);

    // block 只认四个值。注意这里【不】用 subshells 反推 block：
    //   「最后被填充的亚层」要先排序再由 l 映射，而排布例外（Cr 3d5 4s1、Cu 3d10 4s1）
    //   正好是最容易推错的地方 —— 用推算去校验手写数据，等于拿同一套假设验自己。
    //   JSON 是唯一来源，代码只检查它是不是四个合法值之一。
    if (e.block != "s" && e.block != "p" && e.block != "d" && e.block != "f")
        return "block 必须是 s / p / d / f 之一，得到 \"" + e.block + "\"";

    // ---- 常见离子：合理性 + 半径 + 推算结果自检 ----
    for (std::size_t i = 0; i < e.commonIons.size(); ++i)
    {
        const IonInfo& info = e.commonIons[i];
        const std::string at = "commonIons[" + std::to_string(i) + "]（" +
                               ionLabel(e.symbol, info.charge) + "）";

        // H+ 是裸质子（0 个电子），合法；所以边界是 q > Z 才算剥空
        if (info.charge > e.atomicNumber)
            return at + " 电荷 +" + std::to_string(info.charge) + " 大于电子数，电子不够剥";
        if (info.charge < 0 && -info.charge > 14)
            return at + " 电荷 " + std::to_string(info.charge) + " 过小，超出单原子阴离子的合理范围";

        // 半径为 0 表示「六配位下无可靠值」，合法；负数说明写错了。
        // 这条阈值不是吹毛求疵：离子半径最大的是 P3- / As3- 那一档（212 / 222 pm），
        // 若有人把 Å 当 pm 填（0.53 而不是 53），上面那条 < 0 抓不到，
        // 所以再加一条下限：除 0 以外不得小于 1 pm。
        if (info.radiusPm < 0.0 || (info.radiusPm > 0.0 && info.radiusPm < 1.0))
            return at + " 的 radiusPm 应为 0（无可靠值）或 ≥ 1，得到 " +
                   std::to_string(info.radiusPm);

        // 电价不能重复，否则周期表的离子按钮会出现两个一模一样的
        for (std::size_t j = 0; j < i; ++j)
        {
            if (e.commonIons[j].charge == info.charge)
                return at + " 与 commonIons[" + std::to_string(j) + "] 电价重复";
        }

        // 推算出的电子数必须正好等于 Z - q；不等说明 makeIon 的逻辑坏了
        const Ion ion = e.makeIon(info.charge);
        const int expected = e.atomicNumber - info.charge;
        if (ion.electronCount() != expected)
            return at + " 推算得 " + std::to_string(ion.electronCount()) +
                   " 个电子，应为 " + std::to_string(expected);
    }

    return {};
}

} // namespace

bool ElementDatabase::loadFromFile(const std::string& path, std::string* error)
{
    std::string dummy;
    std::string* err = error ? error : &dummy;
    err->clear();

    std::ifstream file(path);
    if (!file.is_open())
    {
        *err = "打不开文件: " + path;
        return false;
    }

    json root;
    try
    {
        file >> root;
    }
    catch (const json::parse_error& e)
    {
        // e.byte 是出错位置（字节偏移），大文件靠它定位
        *err = "JSON 解析失败（字节偏移 " + std::to_string(e.byte) + "）: " + e.what();
        return false;
    }

    if (!root.is_object() || !root.contains("elements") || !root["elements"].is_array())
    {
        *err = "JSON 顶层必须是对象，且含一个数组字段 \"elements\"";
        return false;
    }

    const json& arr = root["elements"];
    if (arr.empty())
    {
        *err = "\"elements\" 数组是空的";
        return false;
    }

    // 先解析到一个临时 vector，全部成功再整体替换。
    // 这样失败时数据库不会被写坏一半（异常安全的基本要求）。
    std::vector<Element> parsed;
    parsed.reserve(arr.size());

    for (std::size_t i = 0; i < arr.size(); ++i)
    {
        const json& node = arr[i];
        // 报错定位：「第 26 个元素（Fe，下标 25）」。
        // 两个数字都留：序号给人数的，下标给 grep / 脚本用的（JSON 数组下标从 0 起）。
        const std::string where = "第 " + std::to_string(i + 1) + " 个元素";
        const std::string index = std::to_string(i);

        if (!node.is_object())
        {
            *err = where + "（下标 " + index + "）不是对象";
            return false;
        }

        // 解析出 symbol 之后的报错统一走这个，省得每处手拼括号
        const auto at = [&](const std::string& symbol)
        {
            return where + "（" + symbol + "，下标 " + index + "）";
        };

        Element e;
        try
        {
            if (!node.contains("symbol") || !node["symbol"].is_string())
            {
                *err = where + " 缺少字符串字段 symbol";
                return false;
            }
            e.symbol       = node["symbol"].get<std::string>();
            e.name         = node.value("name", std::string{});
            e.nameZh       = node.value("nameZh", std::string{});
            e.atomicNumber = node.value("atomicNumber", 0);
            e.atomicMass   = node.value("atomicMass", 0.0);
            e.period       = node.value("period", 0);
            e.group        = node.value("group", 0);
            e.category     = node.value("category", std::string{});

            // neutronCount 与 block 是 D22 起的【必填】字段。
            // 用 contains + 类型双重检查而不是 node.value() 带默认值：
            // 带默认值的话，漏写 neutronCount 会让铁变成「0 个中子」，
            // 而 0 是氢的合法值，校验抓不到，错误会一路潜伏到 3D 原子核画面上。
            if (!node.contains("neutronCount") || !node["neutronCount"].is_number_integer())
            {
                *err = at(e.symbol) + " 缺少整数字段 neutronCount";
                return false;
            }
            e.neutronCount = node["neutronCount"].get<int>();

            if (!node.contains("block") || !node["block"].is_string())
            {
                *err = at(e.symbol) + " 缺少字符串字段 block";
                return false;
            }
            e.block = node["block"].get<std::string>();

            if (node.contains("cpkColor") && node["cpkColor"].is_array() &&
                node["cpkColor"].size() == 3)
            {
                for (int c = 0; c < 3; ++c)
                    e.cpkColor[c] = node["cpkColor"][c].get<float>();
            }

            if (!node.contains("subshells") || !node["subshells"].is_array())
            {
                *err = at(e.symbol) + " 缺少数组字段 subshells";
                return false;
            }
            for (const json& s : node["subshells"])
            {
                Subshell sub;
                std::string reason;
                if (!readSubshell(s, &sub, &reason))
                {
                    *err = at(e.symbol) + " 的亚层有误: " + reason;
                    return false;
                }
                e.subshells.push_back(sub);
            }
            e.subshells = sortByShell(e.subshells);

            if (!node.contains("commonIons") || !node["commonIons"].is_array())
            {
                // 空数组是合法的（稀有气体），但字段本身必须存在：
                // 「没写」和「写了空」是两件事，前者通常是漏改。
                *err = at(e.symbol) + " 缺少数组字段 commonIons（没有常见离子就写 []）";
                return false;
            }
            for (std::size_t k = 0; k < node["commonIons"].size(); ++k)
            {
                const json& ionNode = node["commonIons"][k];
                const std::string ionAt = at(e.symbol) + " 的 commonIons[" +
                                          std::to_string(k) + "]";

                if (!ionNode.is_object() ||
                    !ionNode.contains("charge")   || !ionNode["charge"].is_number_integer() ||
                    !ionNode.contains("radiusPm") || !ionNode["radiusPm"].is_number())
                {
                    *err = ionAt + " 必须是对象，且含整数 charge 与数 radiusPm，例如 "
                                   "{ \"charge\": 2, \"radiusPm\": 78, \"nameZh\": \"亚铁离子\" }";
                    return false;
                }

                IonInfo info;
                info.charge   = ionNode["charge"].get<int>();
                info.radiusPm = ionNode["radiusPm"].get<double>();
                info.nameZh   = ionNode.value("nameZh", std::string{});

                if (info.nameZh.empty())
                {
                    *err = ionAt + " 缺少 nameZh（中文名，如「亚铁离子」）";
                    return false;
                }
                e.commonIons.push_back(std::move(info));
            }
        }
        catch (const json::type_error& ex)
        {
            // 字段类型写错了（比如 atomicNumber 写成了字符串）。
            // 这里不用 at()：异常发生时 symbol 可能还没解析出来，写了就是空括号。
            *err = where + "（下标 " + index + "）字段类型错误: " + ex.what();
            return false;
        }

        const std::string problem = validateElement(e);
        if (!problem.empty())
        {
            *err = at(e.symbol) + " 校验失败: " + problem;
            return false;
        }

        // 符号、原子序数都必须在全表范围内唯一
        for (const Element& prev : parsed)
        {
            if (prev.symbol == e.symbol)
            {
                *err = "元素符号重复: " + e.symbol;
                return false;
            }
            if (prev.atomicNumber == e.atomicNumber)
            {
                *err = "原子序数重复: " + std::to_string(e.atomicNumber);
                return false;
            }
        }

        parsed.push_back(std::move(e));
    }

    // 按原子序数排好，后续按 Z 查、按周期表画格子都省事
    std::sort(parsed.begin(), parsed.end(),
              [](const Element& a, const Element& b)
              { return a.atomicNumber < b.atomicNumber; });

    elements_.swap(parsed);
    return true;
}

void ElementDatabase::clear()
{
    elements_.clear();
}

const Element* ElementDatabase::find(const std::string& symbol) const
{
    for (const Element& e : elements_)
        if (e.symbol == symbol) return &e;
    return nullptr;
}

const Element* ElementDatabase::findByZ(int atomicNumber) const
{
    for (const Element& e : elements_)
        if (e.atomicNumber == atomicNumber) return &e;
    return nullptr;
}

// ============================================================
//  控制台报告
// ============================================================

std::string describe(const Element& e)
{
    std::ostringstream out;

    out << e.name << " (" << e.symbol << ")";
    if (!e.nameZh.empty()) out << "  " << e.nameZh;
    out << "\n";
    out << "  atomic number : " << e.atomicNumber << "\n";
    out << "  neutron count : " << e.neutronCount
        << "   (最常见同位素，质量数 A = " << e.massNumber() << ")\n";
    out << "  atomic mass   : " << e.atomicMass << "\n";
    out << "  period / group: " << e.period << " / " << e.group << "\n";
    out << "  category      : " << e.category << "\n";
    out << "  block         : " << e.block << "\n";
    out << "  electrons     : " << e.electronCount() << "\n";
    out << "  config        : " << e.configString() << "\n";
    out << "  shells        : " << formatShells(electronsByShell(e.subshells)) << "\n";

    // 能级顺序：和书写顺序不同时才打印，省得读者以为代码写错了
    const std::vector<Subshell> byEnergy = e.energyOrderedSubshells();
    const std::string energyText = formatConfigOrdered(byEnergy);
    if (energyText != e.configString())
        out << "  energy order  : " << energyText << "   (填充次序，4s 在 3d 之前)\n";

    out << "  subshells     :\n";
    for (const Subshell& s : e.subshells)
    {
        const int cap = subshellCapacity(s.l);
        // 用等号方块直观显示"住满没住满"
        std::string bar(static_cast<std::size_t>(s.electrons), '=');
        std::string pad(static_cast<std::size_t>(cap - s.electrons), '.');
        out << "    " << subshellName(s) << "  " << s.electrons << "/" << cap
            << "  [" << bar << pad << "]\n";
    }

    if (e.commonIons.empty())
    {
        out << "  common ions   : (none)\n";
    }
    else
    {
        out << "  common ions   :\n";
        for (const IonInfo& info : e.commonIons)
        {
            const Ion ion = e.makeIon(info.charge);
            const std::string name = ion.label(e.symbol);
            out << "    " << padRight(name, 5)
                << padRight(ionRadiusText(info.radiusPm), 9)
                << "electrons=" << ion.electronCount()
                << "  " << ion.configString()
                << "  shells=" << formatShells(electronsByShell(ion.subshells))
                << "  " << info.nameZh << "\n";
        }
    }

    return out.str();
}

std::string describeShells(const Element& e, int charge)
{
    std::ostringstream out;

    // 离子排布由 makeIon 推算 —— 和窗口里画的是同一条路径，
    // 所以这份 ASCII 输出对得上，屏幕上就一定对得上（剩下的只是几何摆放）。
    // charge = 0 时 makeIon 原样返回中性排布，不需要单独一条分支。
    const Ion ion = e.makeIon(charge);
    const std::array<int, 8> shells = electronsByShell(ion.subshells);
    const int shellCount = highestShell(shells);

    out << ion.label(e.symbol) << "  (" << e.name << ", " << e.nameZh << ")\n";

    // 核：质子数来自 Z，中子数来自 D22 补的 neutronCount。
    // 这一行同时是第 24 天 3D 核的验收依据（Fe 必须是 26 红 + 30 灰）。
    out << "  nucleus       : " << e.atomicNumber << " p + " << e.neutronCount << " n"
        << "   (A = " << e.massNumber() << ")\n";
    out << "  electrons     : " << ion.electronCount() << "   charge "
        << (charge > 0 ? "+" : "") << charge << "\n";
    out << "  shells        : " << shellCount << "   [" << formatShells(shells) << "]\n";

    // 每层一行，一个 'o' 代表一个电子。Fe 的第三层 14 个是最宽的，
    // 换成 5–7 周期最多到 32 个，一行 40 字符仍不会折行。
    for (int n = 1; n <= shellCount; ++n)
    {
        const int count = shells[static_cast<std::size_t>(n - 1)];
        out << "    n=" << n << "  " << padRight(std::to_string(count) + "e", 4)
            << std::string(static_cast<std::size_t>(count), 'o') << "\n";
    }

    out << "  config        : " << ion.configString() << "\n";
    return out.str();
}

} // namespace orbital

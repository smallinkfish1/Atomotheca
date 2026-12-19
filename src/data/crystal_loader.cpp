// src/data/crystal_loader.cpp
// 第 25 天：晶体 JSON 的解析与校验。
//
// 校验的原则和 D22 的元素库一致：**能拒绝的就别默默修正**。
// 分数坐标写成 1.2 不是「差一点点」，而是「这个位点在胞外」——
// 静默夹到 1.0 会让一个写错的数据文件看起来正常工作，
// 等到第 28 天发现晶格对不上时，已经不知道是哪一天改坏的。
//
// 每条报错都要能定位：顶层字段报字段名，位点级报 sites[k]。

#include "data/crystal_loader.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <string>

using json = nlohmann::json;

namespace data
{
namespace
{

// index.json 里的清单项可能是 "nacl.json" 也可能是子目录里的路径，
// 所以只做「末尾有没有斜杠」的判断，不假设只有文件名。
std::string joinPath(const std::string& dir, const std::string& file)
{
    if (dir.empty()) return file;
    if (dir.back() == '/' || dir.back() == '\\') return dir + file;
    return dir + "/" + file;
}

std::string dirName(const std::string& path)
{
    const std::size_t slash = path.find_last_of("/\\");
    return (slash == std::string::npos) ? std::string{} : path.substr(0, slash + 1);
}

std::string lowerCase(std::string s)
{
    for (char& c : s)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// 读三个数。JSON 里的数组必须是长度 3 的数字数组 ——
// 长度 2 或 4 都说明写错了，不能取前三个凑合。
bool readVec3(const json& node, const std::string& what,
              Vec3d* out, std::string* error)
{
    if (!node.is_array() || node.size() != 3)
    {
        *error = what + " 必须是长度 3 的数字数组";
        return false;
    }
    for (const json& v : node)
    {
        if (!v.is_number())
        {
            *error = what + " 的每个分量都必须是数字";
            return false;
        }
        if (!std::isfinite(v.get<double>()))
        {
            *error = what + " 含非有限数值（NaN / inf）";
            return false;
        }
    }
    *out = Vec3d{ node[0].get<double>(), node[1].get<double>(),
                  node[2].get<double>() };
    return true;
}

} // namespace

bool loadCrystalFile(const std::string& path, Crystal* out, std::string* error)
{
    std::string dummy;
    std::string* err = error ? error : &dummy;
    err->clear();

    if (out == nullptr)
    {
        *err = "loadCrystalFile: 输出指针为空";
        return false;
    }

    std::ifstream file(path);
    if (!file.is_open())
    {
        *err = "打不开晶体文件: " + path;
        return false;
    }

    json root;
    try
    {
        file >> root;
    }
    catch (const json::parse_error& e)
    {
        *err = "JSON 解析失败（字节偏移 " + std::to_string(e.byte) + "）: " + e.what();
        return false;
    }

    if (!root.is_object())
    {
        *err = "顶层必须是对象";
        return false;
    }

    Crystal crystal;

    // ---------- 名字 ----------
    if (!root.contains("name") || !root["name"].is_string() ||
        root["name"].get<std::string>().empty())
    {
        *err = "缺少非空字符串字段 name（命令行用它选晶体，例如 --dump-crystal nacl）";
        return false;
    }
    crystal.name      = root["name"].get<std::string>();
    crystal.nameZh    = root.value("nameZh", std::string{});
    crystal.structure = root.value("structure", std::string{});

    // ---------- 晶格 ----------
    if (!root.contains("lattice") || !root["lattice"].is_object())
    {
        *err = "缺少对象字段 lattice（含 a / b / c 三个晶格矢量）";
        return false;
    }
    const json& lattice = root["lattice"];
    for (const char* axis : { "a", "b", "c" })
    {
        Vec3d* target = (axis[0] == 'a') ? &crystal.a
                      : (axis[0] == 'b') ? &crystal.b
                                         : &crystal.c;
        if (!lattice.contains(axis))
        {
            *err = std::string("lattice 缺少字段 ") + axis;
            return false;
        }
        if (!readVec3(lattice[axis], std::string("lattice.") + axis, target, err))
            return false;
    }

    if (length(crystal.a) <= 0.0 || length(crystal.b) <= 0.0 ||
        length(crystal.c) <= 0.0)
    {
        *err = "lattice 的 a / b / c 长度都必须大于 0";
        return false;
    }

    // 第 25 天只做立方/正交。斜方、六方的分数坐标还要配上 α/β/γ，
    // 现在放进来会得到「看起来能画、距离全错」的晶体 —— 宁可拒绝。
    if (!isOrthogonal(crystal))
    {
        *err = "只支持正交晶格（a / b / c 两两垂直）；"
               "带角度的晶格要等第 28 天补 alpha / beta / gamma";
        return false;
    }

    // ---------- 位点 ----------
    if (!root.contains("sites") || !root["sites"].is_array())
    {
        *err = "缺少数组字段 sites";
        return false;
    }
    const json& sites = root["sites"];
    if (sites.empty())
    {
        *err = "sites 是空的 —— 一个晶胞至少要有 1 个位点";
        return false;
    }

    crystal.sites.reserve(sites.size());

    for (std::size_t i = 0; i < sites.size(); ++i)
    {
        const json& node = sites[i];
        const std::string where = "sites[" + std::to_string(i) + "]";

        if (!node.is_object())
        {
            *err = where + " 不是对象";
            return false;
        }

        CrystalSite site;

        if (!node.contains("element") || !node["element"].is_string() ||
            node["element"].get<std::string>().empty())
        {
            *err = where + " 缺少非空字符串字段 element";
            return false;
        }
        site.element = node["element"].get<std::string>();

        if (!node.contains("frac"))
        {
            *err = where + "（" + site.element + "）缺少字段 frac";
            return false;
        }
        if (!readVec3(node["frac"], where + "（" + site.element + "）的 frac",
                      &site.frac, err))
        {
            return false;
        }

        // 分数坐标必须落在胞内。写成 1.0 是允许的（等价于下一个胞的 0，
        // 面心/顶点混写时很常见），超过 1 就是真的写错了。
        const double comps[3] = { site.frac.x, site.frac.y, site.frac.z };
        for (int k = 0; k < 3; ++k)
        {
            if (comps[k] < 0.0 || comps[k] > 1.0)
            {
                *err = where + "（" + site.element + "）的 frac 必须在 [0, 1] 内（现在是 " +
                       std::to_string(comps[k]) + "）";
                return false;
            }
        }

        if (node.contains("charge"))
        {
            if (!node["charge"].is_number_integer())
            {
                *err = where + "（" + site.element + "）的 charge 必须是整数";
                return false;
            }
            site.charge = node["charge"].get<int>();
            if (std::abs(site.charge) > 8)
            {
                *err = where + "（" + site.element + "）的 charge 超出 [-8, 8]";
                return false;
            }
        }

        crystal.sites.push_back(site);
    }

    // ---------- 默认复制次数 ----------
    if (root.contains("repeat"))
    {
        if (!root["repeat"].is_number_integer())
        {
            *err = "repeat 必须是整数";
            return false;
        }
        crystal.repeat = root["repeat"].get<int>();
        if (crystal.repeat < 1 || crystal.repeat > 3)
        {
            *err = "repeat 必须取 1..3（现在是 " + std::to_string(crystal.repeat) +
                   "）；>3 会有 512 个以上的球，第 25 天不打算默认承担这个量";
            return false;
        }
    }

    *out = std::move(crystal);
    return true;
}

bool CrystalDatabase::loadFromIndex(const std::string& indexPath, std::string* error)
{
    std::string dummy;
    std::string* err = error ? error : &dummy;
    err->clear();

    std::ifstream file(indexPath);
    if (!file.is_open())
    {
        *err = "打不开晶体清单: " + indexPath;
        return false;
    }

    json root;
    try
    {
        file >> root;
    }
    catch (const json::parse_error& e)
    {
        *err = "JSON 解析失败（字节偏移 " + std::to_string(e.byte) + "）: " + e.what();
        return false;
    }

    if (!root.is_object() || !root.contains("crystals") ||
        !root["crystals"].is_array())
    {
        *err = "清单顶层必须是对象，且含一个数组字段 \"crystals\"";
        return false;
    }

    const json& list = root["crystals"];
    if (list.empty())
    {
        *err = "清单里的 \"crystals\" 数组是空的";
        return false;
    }

    // 先全部解析到临时 vector：任何一个文件坏了都不会留下半个数据库。
    std::vector<Crystal> parsed;
    parsed.reserve(list.size());
    const std::string dir = dirName(indexPath);

    for (std::size_t i = 0; i < list.size(); ++i)
    {
        if (!list[i].is_string())
        {
            *err = "crystals[" + std::to_string(i) + "] 不是字符串";
            return false;
        }

        const std::string file = list[i].get<std::string>();
        Crystal crystal;
        std::string fileError;
        if (!loadCrystalFile(joinPath(dir, file), &crystal, &fileError))
        {
            *err = file + ": " + fileError;
            return false;
        }

        // 短名重复会让 `--dump-crystal nacl` 的结果取决于清单顺序，
        // 这种「两个文件都叫 nacl」的错误必须现在拦住。
        const std::string lowered = lowerCase(crystal.name);
        for (const Crystal& other : parsed)
        {
            if (lowerCase(other.name) == lowered)
            {
                *err = file + ": 名称 \"" + crystal.name + "\" 与 " + other.name +
                       " 重复";
                return false;
            }
        }

        parsed.push_back(std::move(crystal));
    }

    crystals_ = std::move(parsed);
    return true;
}

void CrystalDatabase::clear()
{
    crystals_.clear();
}

const Crystal* CrystalDatabase::find(const std::string& name) const
{
    const std::string lowered = lowerCase(name);
    for (const Crystal& c : crystals_)
    {
        if (lowerCase(c.name) == lowered) return &c;
    }
    return nullptr;
}

} // namespace data

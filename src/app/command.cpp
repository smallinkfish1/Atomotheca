// src/app/command.cpp
// 阶段 E（D45）：命令行解析、命令名解析、补全与自文档文本。
//
// 这里不含任何具体命令 —— 命令表在 command_table.cpp（唯一一张 CommandSpec 表）。
// 解析器不知道 ImGui / 文件 / 元素数据库的存在，所以能被 tests/test_command.cpp 直接调用。

#include "app/command.h"

#include <cctype>
#include <string>
#include <vector>

namespace app
{

namespace
{

std::string trim(const std::string& s)
{
    std::size_t b = 0;
    std::size_t e = s.size();
    while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
    while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
    return s.substr(b, e - b);
}

std::string toLower(std::string s)
{
    for (char& c : s)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

bool startsWith(const char* text, const std::string& prefix)
{
    if (text == nullptr) return false;
    std::size_t i = 0;
    for (; i < prefix.size(); ++i)
    {
        if (text[i] == '\0') return false;
        if (std::tolower(static_cast<unsigned char>(text[i])) != prefix[i]) return false;
    }
    return true;
}

CommandResult failResult(const std::string& msg)
{
    CommandResult r;
    r.ok = false;
    r.message = msg;
    return r;
}

struct ParsedLine
{
    bool                     ok    = true;
    bool                     empty = true;
    bool                     bang  = false;
    std::string              name;
    std::vector<std::string> args;
    std::string              error;
};

// 解析一行：去前导冒号 / 末尾 `!` / 空白分割 / 双引号含空格。
// 末尾 `!`：先剥掉再分割，且只对整行最后一个非空白字符生效。
ParsedLine parseLine(const std::string& raw)
{
    ParsedLine p;
    std::string s = trim(raw);
    if (!s.empty() && s[0] == ':')
        s = trim(s.substr(1));
    if (s.empty())
        return p;

    if (s.back() == '!')
    {
        p.bang = true;
        s.pop_back();
        while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back())))
            s.pop_back();
        if (s.empty())
            return p;
    }

    p.empty = false;
    std::vector<std::string> tokens;
    std::string current;
    bool inQuotes = false;
    bool hasToken = false;

    for (std::size_t i = 0; i < s.size(); ++i)
    {
        const char c = s[i];
        if (inQuotes)
        {
            if (c == '\\' && i + 1 < s.size() && (s[i + 1] == '"' || s[i + 1] == '\\'))
            {
                current.push_back(s[++i]);
                hasToken = true;
            }
            else if (c == '"')
            {
                inQuotes = false;
            }
            else
            {
                current.push_back(c);
                hasToken = true;
            }
        }
        else if (c == '"')
        {
            inQuotes = true;
            hasToken = true;
        }
        else if (std::isspace(static_cast<unsigned char>(c)))
        {
            if (hasToken)
            {
                tokens.push_back(current);
                current.clear();
                hasToken = false;
            }
        }
        else
        {
            current.push_back(c);
            hasToken = true;
        }
    }

    if (inQuotes)
    {
        p.ok = false;
        p.error = "E: unterminated quote";
        return p;
    }
    if (hasToken)
        tokens.push_back(current);

    if (tokens.empty())
    {
        p.empty = true;
        return p;
    }

    p.name = tokens.front();
    p.args.assign(tokens.begin() + 1, tokens.end());
    return p;
}

// 命令名解析：完整名 → 显式缩写 → 唯一前缀；都不中时报 unknown / ambiguous。
// 注：唯一前缀只在「命令名」上找；缩写只认显式登记的（避免 :cl 同时撞 cloud/close）。
const CommandSpec* resolveCommand(const std::string& lowerName, std::string* error)
{
    const std::vector<CommandSpec>& table = CommandRegistry::specs();

    for (const CommandSpec& spec : table)
        if (lowerName == spec.name)
            return &spec;

    for (const CommandSpec& spec : table)
        if (spec.abbrev != nullptr && spec.abbrev[0] != '\0' && lowerName == spec.abbrev)
            return &spec;

    std::vector<const CommandSpec*> matches;
    for (const CommandSpec& spec : table)
        if (startsWith(spec.name, lowerName))
            matches.push_back(&spec);

    if (matches.size() == 1)
        return matches.front();

    if (matches.size() > 1)
    {
        std::string list;
        for (std::size_t i = 0; i < matches.size(); ++i)
        {
            if (i > 0) list += ", ";
            list += matches[i]->name;
        }
        *error = "E: ambiguous command: " + lowerName + " (" + list + ")";
        return nullptr;
    }

    *error = "E: unknown command: " + lowerName;
    return nullptr;
}

bool containsName(const std::vector<std::string>& names, const std::string& name)
{
    for (const std::string& n : names)
        if (n == name) return true;
    return false;
}

const char* categoryTitle(CommandCategory c)
{
    switch (c)
    {
    case CommandCategory::File:    return "File & session";
    case CommandCategory::Panel:   return "Panels, views & atoms";
    case CommandCategory::Dump:    return "Data dumps";
    case CommandCategory::Set:     return "Settings";
    case CommandCategory::Edit:    return "Editor (stage G)";
    case CommandCategory::Crystal: return "Crystals (stage H)";
    }
    return "Commands";
}

}   // namespace

CommandResult CommandRegistry::execute(const std::string& line)
{
    ParsedLine p = parseLine(line);
    if (!p.ok)
        return failResult(p.error);
    if (p.empty)
        return CommandResult{};   // 空行：忽略

    std::string lower = toLower(p.name);

    // `:e!` 等价 `:reload`（计划 §6.2）；`:e` 仍是 edit 的缩写（阶段 G 占位）。
    if (p.bang && lower == "e")
        lower = "reload";

    std::string error;
    const CommandSpec* spec = resolveCommand(lower, &error);
    if (spec == nullptr)
        return failResult(error);

    if (spec->handler == nullptr)
        return failResult("E: command has no handler: " + std::string(spec->name));

    CommandResult result = spec->handler(p.args);
    // `!` 后缀：阶段 E 先接受并忽略（:q! 等与 :q 相同）；参数个数仍由处理器校验。
    return result;
}

std::vector<std::string> CommandRegistry::complete(const std::string& line)
{
    // 注意不能先 trim 掉尾随空格：'table ' 表示已经进入参数位（D46 才补参数），
    // 此时命令名补全应当为空。只去掉前导空白与可选冒号。
    std::string s = line;
    std::size_t begin = 0;
    while (begin < s.size() && std::isspace(static_cast<unsigned char>(s[begin]))) ++begin;
    s = s.substr(begin);
    if (!s.empty() && s[0] == ':')
    {
        s = s.substr(1);
        begin = 0;
        while (begin < s.size() && std::isspace(static_cast<unsigned char>(s[begin]))) ++begin;
        s = s.substr(begin);
    }

    const std::vector<CommandSpec>& table = specs();
    std::vector<std::string> out;

    // 空输入按 Tab：列出全部命令名（弹窗自己限制行数）
    if (s.empty())
    {
        for (const CommandSpec& spec : table)
            out.emplace_back(spec.name);
        return out;
    }

    // D45 只补命令名：已经出现空白（进入参数）就不给候选，D46 再接参数补全
    for (const char c : s)
        if (std::isspace(static_cast<unsigned char>(c)))
            return out;

    const std::string lower = toLower(s);
    for (const CommandSpec& spec : table)
    {
        const bool nameMatch = startsWith(spec.name, lower);
        const bool abbrevMatch = spec.abbrev != nullptr && startsWith(spec.abbrev, lower);
        if ((nameMatch || abbrevMatch) && !containsName(out, spec.name))
            out.emplace_back(spec.name);
    }
    return out;
}

std::string CommandRegistry::helpText(const std::string& topic)
{
    const std::vector<CommandSpec>& table = specs();

    if (!topic.empty())
    {
        std::string low = trim(topic);
        if (!low.empty() && low[0] == ':')
            low = low.substr(1);
        low = toLower(low);

        for (const CommandSpec& spec : table)
        {
            const bool nameMatch = low == spec.name;
            const bool abbrevMatch = spec.abbrev != nullptr && spec.abbrev[0] != '\0' &&
                                     low == spec.abbrev;
            if (!nameMatch && !abbrevMatch)
                continue;

            std::string text = ":";
            text += spec.name;
            if (spec.abbrev != nullptr && spec.abbrev[0] != '\0')
                text += std::string("  (abbrev :") + spec.abbrev + ")";
            if (spec.args != nullptr && spec.args[0] != '\0')
                text += std::string(" ") + spec.args;
            text += "\n  ";
            text += spec.desc;
            text += "\n";
            return text;
        }
        return "E: unknown command: " + low + "\n";
    }

    // 按分类生成（只列分类里确实有命令的；阶段占位命令带 "[stage]" 标记）
    static const CommandCategory kOrder[] = {
        CommandCategory::File, CommandCategory::Panel, CommandCategory::Dump,
        CommandCategory::Set, CommandCategory::Edit, CommandCategory::Crystal
    };

    std::string text;
    for (const CommandCategory cat : kOrder)
    {
        bool any = false;
        for (const CommandSpec& spec : table)
            if (spec.category == cat) any = true;
        if (!any) continue;

        if (!text.empty()) text += "\n";
        text += categoryTitle(cat);
        text += "\n";

        for (const CommandSpec& spec : table)
        {
            if (spec.category != cat) continue;
            std::string left = std::string("  :") + spec.name;
            if (spec.args != nullptr && spec.args[0] != '\0')
                left += std::string(" ") + spec.args;
            while (left.size() < 26) left.push_back(' ');
            text += left;
            text += spec.desc;
            if (spec.stage != Stage::Now)
                text += " (later stage)";
            text += "\n";
        }
    }
    return text;
}

}   // namespace app

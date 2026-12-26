// src/app/command_table.cpp
// 阶段 E（D45）：命令表的唯一实现（CommandSpec 数组 + 各命令的纯处理器）。
//
// 处理器只做三件事：参数个数校验、参数格式 / 数据层校验、返回 CommandAction。
// 它不调用文件加载、不改 g_atom / g_ui / g_orbital —— 副作用由 ui/shell_actions 执行，
// 这样命令层可以在没有窗口、没有 ImGui 的测试里直接断言。
//
// 注意：本文件读 g_elements / g_crystals 做「元素 / 晶体是否存在」的校验；
// 两个全局库都是纯数据层（chemistry/、data/），不涉及 GL / ImGui。

#include "app/command.h"

#include "app/app_state.h"
#include "orbital/cloud.h"
#include "orbital/shape.h"

#include <cctype>
#include <climits>
#include <cstdlib>
#include <string>
#include <vector>

#ifndef APP_VERSION
#  define APP_VERSION "dev"
#endif

namespace app
{
namespace
{

// ---------- 结果构造 ----------
CommandResult okMessage(const std::string& msg)
{
    CommandResult r;
    r.ok = true;
    r.message = msg;
    return r;
}

CommandResult fail(const std::string& msg)
{
    CommandResult r;
    r.ok = false;
    r.message = msg;
    return r;
}

CommandResult action(ActionKind kind, int iarg = 0, const std::string& sarg = std::string(),
                     const std::string& msg = std::string())
{
    CommandResult r;
    r.ok = true;
    r.message = msg;
    r.action.kind = kind;
    r.action.iarg = iarg;
    r.action.sarg = sarg;
    return r;
}

std::string toLower(std::string s)
{
    for (char& c : s)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// 参数个数约束。ok=false 时 result 里已是 E: 消息。
bool checkArity(CommandResult* result, const std::vector<std::string>& args,
                std::size_t minCount, std::size_t maxCount, const char* usage)
{
    if (args.size() < minCount)
    {
        *result = fail(std::string("E: argument required: ") + usage);
        return false;
    }
    if (args.size() > maxCount)
    {
        *result = fail("E: too many arguments (expected " + std::to_string(maxCount) + ")");
        return false;
    }
    return true;
}

// 元素符号 / 原子序数：返回 Z，0 失败时填 error。
int resolveElement(const std::string& arg, std::string* error)
{
    if (g_elements.empty())
    {
        *error = "E: element database is not loaded";
        return 0;
    }
    const int z = g_elements.parseInput(arg);
    if (z == 0)
    {
        *error = "E: unknown element: " + arg + " (try :table)";
        return 0;
    }
    return z;
}

std::string elementLabel(int z)
{
    if (const chemistry::ElementMeta* e = g_elements.findByZ(z))
        return e->symbol + "  (Z=" + std::to_string(e->Z) + ")";
    return "Z=" + std::to_string(z);
}

// ---------- A. 文件与会话 ----------
CommandResult handleOpen(const std::vector<std::string>& args)
{
    CommandResult r;
    if (!checkArity(&r, args, 0, 1, "open <file>"))
        return r;
    if (args.empty())
        return action(ActionKind::OpenDialog);
    return action(ActionKind::OpenFile, 0, args[0]);
}

CommandResult handleReload(const std::vector<std::string>& args)
{
    CommandResult r;
    if (!checkArity(&r, args, 0, 0, "reload"))
        return r;
    return action(ActionKind::Reload);
}

CommandResult handleStartup(const std::vector<std::string>& args)
{
    CommandResult r;
    if (!checkArity(&r, args, 0, 0, "startup"))
        return r;
    return action(ActionKind::GoStartup);
}

CommandResult handleQuit(const std::vector<std::string>& args)
{
    CommandResult r;
    if (!checkArity(&r, args, 0, 0, "q"))
        return r;
    return action(ActionKind::Quit);
}

CommandResult handleVersion(const std::vector<std::string>& args)
{
    CommandResult r;
    if (!checkArity(&r, args, 0, 0, "version"))
        return r;
    return okMessage(std::string("Atomotheca v") + APP_VERSION +
                     "  |  C++17 / OpenGL 3.3 / Dear ImGui");
}

CommandResult handleHelp(const std::vector<std::string>& args)
{
    CommandResult r;
    if (!checkArity(&r, args, 0, 1, "help [topic]"))
        return r;
    // Help 面板与 Output 浮层分别在 D48 / D46 完成；D45 先明确告诉用户。
    return fail("E: help panel is available from day 48");
}

// ---------- B. 面板、视图与原子 ----------
CommandResult handlePanel(const std::vector<std::string>& args)
{
    CommandResult r;
    if (!checkArity(&r, args, 1, 1, "panel <name>"))
        return r;

    const std::string name = toLower(args[0]);
    if (name == "settings")
        return fail("E: settings panel is available from day 48");
    if (name == "help")
        return fail("E: help panel is available from day 48");
    if (name == "editor")
        return fail("E: editor is available in stage G");

    static const char* const kPanelNames[] = {
        "control", "periodic", "levels", "orbital", "cloud", "molecules"
    };
    for (const char* valid : kPanelNames)
    {
        if (name == valid)
            return action(ActionKind::OpenPanel, 0, name);
    }

    return fail("E: unknown panel: " + args[0] +
                " (try control, periodic, levels, orbital, cloud, molecules)");
}

CommandResult handlePanels(const std::vector<std::string>& args)
{
    CommandResult r;
    if (!checkArity(&r, args, 0, 0, "panels"))
        return r;
    return fail("E: Panels & Views switcher is available from day 47");
}

CommandResult handleClose(const std::vector<std::string>& args)
{
    CommandResult r;
    if (!checkArity(&r, args, 0, 0, "close"))
        return r;
    return action(ActionKind::CloseTop);
}

CommandResult handleOnly(const std::vector<std::string>& args)
{
    CommandResult r;
    if (!checkArity(&r, args, 0, 0, "only"))
        return r;
    return action(ActionKind::CloseOthers);
}

CommandResult handleView(const std::vector<std::string>& args)
{
    CommandResult r;
    if (!checkArity(&r, args, 1, 1, "view <3d|2d>"))
        return r;
    const std::string mode = toLower(args[0]);
    if (mode != "3d" && mode != "2d")
        return fail("E: expected 3d or 2d: " + args[0]);
    return action(ActionKind::SetView, 0, mode);
}

CommandResult handleModel(const std::vector<std::string>& args)
{
    CommandResult r;
    if (!checkArity(&r, args, 1, 1, "model <ball|space>"))
        return r;
    const std::string mode = toLower(args[0]);
    if (mode == "ball")  return action(ActionKind::SetModel, 0);
    if (mode == "space") return action(ActionKind::SetModel, 1);
    return fail("E: expected ball or space: " + args[0]);
}

CommandResult handleLabels(const std::vector<std::string>& args)
{
    CommandResult r;
    if (!checkArity(&r, args, 1, 1, "labels <all|selected|off>"))
        return r;
    const std::string mode = toLower(args[0]);
    if (mode != "all" && mode != "selected" && mode != "off")
        return fail("E: expected all, selected or off: " + args[0]);
    return action(ActionKind::SetLabels, 0, mode);
}

CommandResult handleRotate(const std::vector<std::string>& args)
{
    CommandResult r;
    if (!checkArity(&r, args, 0, 1, "rotate [on|off]"))
        return r;
    if (args.empty())
        return action(ActionKind::SetRotate, -1);
    const std::string mode = toLower(args[0]);
    if (mode == "on")  return action(ActionKind::SetRotate, 1);
    if (mode == "off") return action(ActionKind::SetRotate, 0);
    return fail("E: expected on or off: " + args[0]);
}

CommandResult handleCharge(const std::vector<std::string>& args)
{
    CommandResult r;
    if (!checkArity(&r, args, 1, 1, "charge <+n|-n|0>"))
        return r;

    const std::string& token = args[0];
    // `0`（不带符号）是「回到中性」；`+0` / `-0` 是零增量
    if (token == "0")
        return action(ActionKind::SetCharge, 0, "reset");

    std::size_t i = 0;
    if (i < token.size() && (token[i] == '+' || token[i] == '-')) ++i;
    if (i >= token.size())
        return fail("E: invalid charge: " + token);
    for (std::size_t k = i; k < token.size(); ++k)
        if (!std::isdigit(static_cast<unsigned char>(token[k])))
            return fail("E: invalid charge: " + token);

    const long value = std::strtol(token.c_str(), nullptr, 10);
    if (value < -1000 || value > 1000)
        return fail("E: invalid charge: " + token);
    return action(ActionKind::SetCharge, static_cast<int>(value));
}

CommandResult handleElement(const std::vector<std::string>& args)
{
    CommandResult r;
    if (!checkArity(&r, args, 1, 1, "element <sym|Z>"))
        return r;
    std::string error;
    const int z = resolveElement(args[0], &error);
    if (z == 0)
        return fail(error);
    return action(ActionKind::SelectElement, z, std::string(), elementLabel(z));
}

CommandResult handleTable(const std::vector<std::string>& args)
{
    CommandResult r;
    if (!checkArity(&r, args, 0, 0, "table"))
        return r;
    return action(ActionKind::OpenPanel, 0, "periodic");
}

CommandResult handleLevels(const std::vector<std::string>& args)
{
    CommandResult r;
    if (!checkArity(&r, args, 0, 1, "levels [sym]"))
        return r;
    int z = 0;
    if (!args.empty())
    {
        std::string error;
        z = resolveElement(args[0], &error);
        if (z == 0)
            return fail(error);
    }
    return action(ActionKind::OpenPanel, z, "levels");
}

CommandResult handleOrbital(const std::vector<std::string>& args)
{
    CommandResult r;
    if (!checkArity(&r, args, 1, 1, "orbital <shape>"))
        return r;
    orbital::ShapeKind kind = orbital::ShapeKind::S;
    if (!orbital::parseShapeKind(args[0], &kind))
        return fail("E: unknown orbital: " + args[0] +
                    " (try s, px, py, pz, dxy, dyz, dxz, dx2-y2, dz2)");
    return action(ActionKind::SetOrbital, static_cast<int>(kind), orbital::shapeName(kind));
}

CommandResult handleCloud(const std::vector<std::string>& args)
{
    CommandResult r;
    if (!checkArity(&r, args, 0, 1, "cloud [n orbital]"))
        return r;
    if (args.empty())
        return action(ActionKind::SetCloud, 0, std::string());

    int n = 0;
    orbital::ShapeKind kind = orbital::ShapeKind::S;
    if (!orbital::parseOrbitalSpec(args[0], &n, &kind))
        return fail("E: invalid orbital: " + args[0] + " (try 2p, 3dz2)");
    return action(ActionKind::SetCloud, n, orbital::shapeName(kind));
}

CommandResult handleCrystal(const std::vector<std::string>& args)
{
    CommandResult r;
    if (!checkArity(&r, args, 0, 1, "crystal [name]"))
        return r;
    if (g_crystals.empty())
        return fail("E: crystal database is not loaded");
    if (args.empty())
        return action(ActionKind::SetCrystal, 0, std::string());
    const data::Crystal* found = g_crystals.find(args[0]);
    if (found == nullptr)
        return fail("E: unknown crystal: " + args[0] + " (try nacl)");
    return action(ActionKind::SetCrystal, 0, found->name);
}

CommandResult handleMolecules(const std::vector<std::string>& args)
{
    CommandResult r;
    if (!checkArity(&r, args, 0, 0, "molecules"))
        return r;
    return action(ActionKind::OpenPanel, 0, "molecules");
}

CommandResult handleSettings(const std::vector<std::string>& args)
{
    CommandResult r;
    if (!checkArity(&r, args, 0, 0, "settings"))
        return r;
    return fail("E: settings panel is available from day 48");
}

// ---------- D. 设置（D48）----------
CommandResult handleSet(const std::vector<std::string>& /*args*/)
{
    return fail("E: :set is available from day 48");
}

// ---------- E. 编辑器（阶段 G）----------
CommandResult handleEdit(const std::vector<std::string>& args)
{
    CommandResult r;
    if (!checkArity(&r, args, 0, 1, "edit [file]"))
        return r;
    return fail("E: editor is available in stage G");
}

CommandResult handleWrite(const std::vector<std::string>& args)
{
    CommandResult r;
    if (!checkArity(&r, args, 0, 1, "write [file]"))
        return r;
    return fail("E: write is available in stage G");
}

}   // namespace

const std::vector<CommandSpec>& CommandRegistry::specs()
{
    static const std::vector<CommandSpec> kSpecs = {
        // ---------- A. 文件与会话 ----------
        { "open",     "o",    "<file>",            "open a .mol / .pdb file (no arg: file dialog)", CommandCategory::File, Stage::Now, handleOpen },
        { "reload",   "",     "",                  "reload the current molecule file",              CommandCategory::File, Stage::Now, handleReload },
        { "startup",  "home", "",                  "return to the startup page",                    CommandCategory::File, Stage::Now, handleStartup },
        { "q",        "",     "",                  "quit the program",                              CommandCategory::File, Stage::Now, handleQuit },
        { "qa",       "qall", "",                  "quit all (same as :q)",                         CommandCategory::File, Stage::Now, handleQuit },
        { "version",  "ver",  "",                  "show version and build info",                   CommandCategory::File, Stage::Now, handleVersion },
        { "help",     "h",    "[topic]",           "show command help",                             CommandCategory::File, Stage::Now, handleHelp },

        // ---------- B. 面板、视图与原子 ----------
        { "panel",      "p",    "<name>",          "open and focus a panel",                        CommandCategory::Panel, Stage::Now, handlePanel },
        { "panels",     "",     "",                "open the Panels & Views switcher",              CommandCategory::Panel, Stage::Now, handlePanels },
        { "close",      "clo",  "",                "close the topmost panel",                       CommandCategory::Panel, Stage::Now, handleClose },
        { "only",       "",     "",                "close all panels except the topmost",           CommandCategory::Panel, Stage::Now, handleOnly },
        { "view",       "",     "<3d|2d>",         "switch 3D molecule / 2D atom view",             CommandCategory::Panel, Stage::Now, handleView },
        { "model",      "",     "<ball|space>",    "ball-and-stick / space-filling",                CommandCategory::Panel, Stage::Now, handleModel },
        { "labels",     "",     "<all|selected|off>", "atom label policy",                          CommandCategory::Panel, Stage::Now, handleLabels },
        { "rotate",     "",     "[on|off]",        "toggle or set auto-rotate",                     CommandCategory::Panel, Stage::Now, handleRotate },
        { "charge",     "ch",   "<+n|-n|0>",       "change ion charge (+ loses electrons)",         CommandCategory::Panel, Stage::Now, handleCharge },
        { "element",    "el",   "<sym|Z>",         "select the current element",                    CommandCategory::Panel, Stage::Now, handleElement },
        { "table",      "t",    "",                "open the periodic table panel",                 CommandCategory::Panel, Stage::Now, handleTable },
        { "levels",     "lv",   "[sym]",           "open energy levels (optionally select element)",CommandCategory::Panel, Stage::Now, handleLevels },
        { "orbital",    "orb",  "<shape>",         "show a 3D orbital shape",                       CommandCategory::Panel, Stage::Now, handleOrbital },
        { "cloud",      "cl",   "[n orbital]",     "show the electron cloud (e.g. 3dz2, 2p)",       CommandCategory::Panel, Stage::Now, handleCloud },
        { "crystal",    "cr",   "[name]",          "show an ionic crystal (default nacl)",          CommandCategory::Panel, Stage::Now, handleCrystal },
        { "molecules",  "mol",  "",                "open the Molecules panel",                      CommandCategory::Panel, Stage::Now, handleMolecules },
        { "settings",   "",     "",                "open the Settings panel",                       CommandCategory::Panel, Stage::Now, handleSettings },

        // ---------- D. 设置 ----------
        { "set",        "",     "[key=value]",     "list or change settings",                       CommandCategory::Set, Stage::Now, handleSet },

        // ---------- E. 编辑器（阶段 G 占位）----------
        { "edit",       "e",    "[file]",          "edit a molecule (stage G)",                     CommandCategory::Edit, Stage::Edit, handleEdit },
        { "write",      "w",    "[file]",          "write the molecule to .mol (stage G)",          CommandCategory::Edit, Stage::Edit, handleWrite },
    };
    return kSpecs;
}

}   // namespace app

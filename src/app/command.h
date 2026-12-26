// src/app/command.h
// 阶段 E（D45）：Vim 式命令行 —— 解析 / 命令表 / 补全 / 帮助文本（纯逻辑）。
//
// 分层：
//   - 本文件与 command.cpp / command_table.cpp 不 include ImGui / glad / GLFW / glm；
//     输入一行文本，输出 CommandResult（消息 + 输出文本 + 动作）。
//   - 真正的副作用（加载文件、开面板、改电荷、退出窗口）由 ui/shell 执行动作，
//     所以命令层可以在 tests/test_command.cpp 里无窗口单测。
//   - 命令表只有一份（CommandSpec 数组，在 command_table.cpp）：
//     `:` 执行、Tab 补全、`:help` 都从这张表读，不另抄一份清单。
//
// 语法（Vim UI 计划 §6.2）：
//     :name [arg1 [arg2 ...]][!]
//   - 前导 `:` 可省略；命令名大小写不敏感；参数空白分割，双引号包住含空格的路径
//   - 显式缩写优先（o → open、p → panel、cl → cloud、clo → close、cr → crystal …），
//     其次唯一前缀（op → open）；前缀命中多个则报歧义并列出候选
//   - 末尾 `!` 先接受（:q! / :w!），阶段 E 忽略其强制语义
//   - 空行忽略；未知命令 / 缺参数 / 歧义 / 阶段未到都返回 "E: ..." 消息

#pragma once

#include <string>
#include <vector>

namespace app
{

enum class CommandCategory
{
    File,
    Panel,
    Dump,
    Set,
    Edit,
    Crystal
};

enum class Stage
{
    Now,
    Edit,
    Crystal
};

// 命令执行完交给 UI 的动作。app 层不直接操作 ImGui / GLFW。
enum class ActionKind
{
    None,
    OpenFile,        // sarg = 路径
    OpenDialog,      // 桌面：弹文件对话框（Web 上由 shell 给提示）
    Reload,          // 重读当前文件
    GoStartup,       // 返回启动页
    Quit,            // 关闭窗口（Web 上忽略）
    OpenPanel,       // sarg = 面板名；iarg = 附带原子序数（levels 可选）
    CloseTop,        // 关闭最上层面板
    CloseOthers,     // 关闭除最上层外的面板
    ShowSwitcher,    // 打开 Panels & Views 选择器（D47）
    SetCharge,       // iarg = 电荷增量；sarg == "reset" 表示归零
    SelectElement,   // iarg = 原子序数
    SetView,         // sarg = "3d" / "2d"
    SetModel,        // iarg = 0 球棍 / 1 空间填充
    SetLabels,       // sarg = "all" / "selected" / "off"
    SetRotate,       // iarg = -1 切换 / 0 off / 1 on
    SetOrbital,      // iarg = ShapeKind；sarg = 标准形状名
    SetCloud,        // iarg = n（0 表示不改轨道）；sarg = 形状名（空 = 不改）
    SetCrystal,      // sarg = 晶体短名（空 = 当前 / 默认）
    SetOption,       // D48 :set 预留
    Output           // 长文本输出（D46 Output 浮层）
};

struct CommandAction
{
    ActionKind  kind = ActionKind::None;
    int         iarg = 0;
    float       farg = 0.0f;
    std::string sarg;
};

struct CommandResult
{
    bool          ok = true;
    std::string   message;   // 命令行短消息（成功回显 / "E: ..." 错误）
    std::string   output;    // 非空 → Output 浮层（D46 起使用）
    CommandAction action;
};

// 一条命令的静态描述 + 处理器。
// 处理器只做参数解析与数据层校验，返回动作，不碰 UI / 状态副作用。
struct CommandSpec;

using CommandHandler = CommandResult (*)(const std::vector<std::string>& args);

struct CommandSpec
{
    const char*     name;      // "open"
    const char*     abbrev;    // "o"；没有显式缩写写 nullptr / ""
    const char*     args;      // "<file>" / "[shape]"；无参数写 ""
    const char*     desc;      // 一行英文说明（补全 / 帮助共用）
    CommandCategory category;
    Stage           stage;
    CommandHandler  handler;
};

class CommandRegistry
{
public:
    // command_table.cpp 里的唯一命令表。
    static const std::vector<CommandSpec>& specs();

    // 解析 + 查表 + 执行处理器。永远返回结果（错误也是结果，ok=false）。
    static CommandResult execute(const std::string& line);

    // 命令名补全（D45 只补命令名；参数补全 D46 加入）。
    // 返回按命令表顺序排列的完整命令名，可能为空；纯函数，可单测。
    static std::vector<std::string> complete(const std::string& line);

    // 由命令表生成的帮助文本（D48 Help 面板复用；D45 先提供纯函数）。
    // 无 topic：按分类列出全部命令；有 topic：单条详情（name / abbrev / args / desc）。
    static std::string helpText(const std::string& topic = std::string());
};

}   // namespace app

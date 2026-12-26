// tests/test_command.cpp
// 阶段 E（D45）：命令解析、显式缩写 / 唯一前缀、歧义、错误消息、第一批命令动作与补全。
//
// 只链 app/command.cpp + app/command_table.cpp + app/mode.cpp + mv_data：
// 不链 glad / glfw / imgui —— 命令层是纯逻辑，没有窗口也能跑。
// 元素 / 晶体数据库从 MV_SOURCE_DIR 读取，校验「元素是否存在」等数据层规则。

#include "check.h"

#include "app/app_state.h"
#include "app/command.h"

#include <string>
#include <vector>

namespace
{

app::CommandResult run(const std::string& line)
{
    return app::CommandRegistry::execute(line);
}

bool hasCandidate(const std::vector<std::string>& list, const std::string& name)
{
    for (const std::string& s : list)
        if (s == name) return true;
    return false;
}

}   // namespace

int main()
{
    using app::ActionKind;
    using app::CommandRegistry;

    // ---------- 数据层：加载元素与晶体库 ----------
    const std::string src = std::string(MV_SOURCE_DIR);
    std::string error;
    const bool elementsOk = g_elements.loadFromFile(src + "/assets/data/elements.json", &error);
    CHECK(elementsOk);
    if (!elementsOk)
        std::cerr << "element db error: " << error << "\n";
    const bool crystalsOk = g_crystals.loadFromIndex(src + "/assets/data/crystals/index.json", &error);
    CHECK(crystalsOk);
    if (!crystalsOk)
        std::cerr << "crystal db error: " << error << "\n";

    // ---------- 命令表完整性 ----------
    {
        const std::vector<app::CommandSpec>& specs = CommandRegistry::specs();
        CHECK(!specs.empty());
        for (std::size_t i = 0; i < specs.size(); ++i)
        {
            CHECK(specs[i].name != nullptr && specs[i].name[0] != '\0');
            CHECK(specs[i].handler != nullptr);
            CHECK(specs[i].desc != nullptr && specs[i].desc[0] != '\0');
            for (std::size_t j = i + 1; j < specs.size(); ++j)
                CHECK(std::string(specs[i].name) != specs[j].name);
        }
    }

    // ---------- 解析基础 ----------
    {
        app::CommandResult r = run("   ");
        CHECK(r.ok);
        CHECK(r.action.kind == ActionKind::None);
        CHECK(r.message.empty());

        r = run(":");
        CHECK(r.ok);
        CHECK(r.action.kind == ActionKind::None);

        // 前导冒号可省；命令名大小写不敏感
        r = run("version");
        CHECK(r.ok);
        CHECK_CONTAINS(r.message, "Atomotheca v");
        const app::CommandResult r2 = run(":VERSION");
        CHECK(r2.ok);
        CHECK_EQ(r2.message, r.message);

        // 唯一前缀
        r = run("op");
        CHECK(r.ok);
        CHECK(r.action.kind == ActionKind::OpenDialog);

        // 显式缩写优先于前缀歧义：cl -> cloud（而不是 close）；clo -> close
        r = run("cl 3dz2");
        CHECK(r.ok);
        CHECK(r.action.kind == ActionKind::SetCloud);
        CHECK_EQ(r.action.iarg, 3);
        r = run("clo");
        CHECK(r.ok);
        CHECK(r.action.kind == ActionKind::CloseTop);

        // 歧义：pa 同时匹配 panel / panels
        r = run("pa");
        CHECK(!r.ok);
        CHECK_EQ(r.message, std::string("E: ambiguous command: pa (panel, panels)"));

        // 歧义：v 同时匹配 version / view
        r = run("v");
        CHECK(!r.ok);
        CHECK_CONTAINS(r.message, "E: ambiguous command: v (");
        CHECK_CONTAINS(r.message, "version");

        // 未知命令
        r = run("foo");
        CHECK(!r.ok);
        CHECK_EQ(r.message, std::string("E: unknown command: foo"));
        r = run(":Foo");
        CHECK(!r.ok);
        CHECK_EQ(r.message, std::string("E: unknown command: foo"));

        // `!` 后缀先接受（:q! / :qa! 等价）；e! 等价 reload
        r = run("q!");
        CHECK(r.ok);
        CHECK(r.action.kind == ActionKind::Quit);
        r = run(":qa!");
        CHECK(r.ok);
        CHECK(r.action.kind == ActionKind::Quit);
        r = run("e!");
        CHECK(r.ok);
        CHECK(r.action.kind == ActionKind::Reload);

        // 双引号参数含空格
        r = run("open \"my file.mol\"");
        CHECK(r.ok);
        CHECK(r.action.kind == ActionKind::OpenFile);
        CHECK_EQ(r.action.sarg, std::string("my file.mol"));

        r = run("open \"unterminated");
        CHECK(!r.ok);
        CHECK_CONTAINS(r.message, "E: unterminated quote");

        // 参数过多
        r = run("open a.mol b.mol");
        CHECK(!r.ok);
        CHECK_EQ(r.message, std::string("E: too many arguments (expected 1)"));
        r = run("version x");
        CHECK(!r.ok);
        CHECK_EQ(r.message, std::string("E: too many arguments (expected 0)"));
    }

    // ---------- A. 文件与会话 ----------
    {
        app::CommandResult r = run(":open");
        CHECK(r.ok);
        CHECK(r.action.kind == ActionKind::OpenDialog);
        r = run(":o assets/water.mol");
        CHECK(r.ok);
        CHECK(r.action.kind == ActionKind::OpenFile);
        CHECK_EQ(r.action.sarg, std::string("assets/water.mol"));

        r = run("reload");
        CHECK(r.ok);
        CHECK(r.action.kind == ActionKind::Reload);

        r = run("startup");
        CHECK(r.ok);
        CHECK(r.action.kind == ActionKind::GoStartup);
        r = run(":home");
        CHECK(r.ok);
        CHECK(r.action.kind == ActionKind::GoStartup);

        r = run("q");
        CHECK(r.ok);
        CHECK(r.action.kind == ActionKind::Quit);
        r = run("qa");
        CHECK(r.ok);
        CHECK(r.action.kind == ActionKind::Quit);

        // D48 占位：help 命令存在但 Help 面板未完成
        r = run("help");
        CHECK(!r.ok);
        CHECK_CONTAINS(r.message, "E:");
        r = run(":h");
        CHECK(!r.ok);
        CHECK_CONTAINS(r.message, "E:");
    }

    // ---------- B. 面板 / 视图 / 原子 ----------
    {
        app::CommandResult r = run("panel periodic");
        CHECK(r.ok);
        CHECK(r.action.kind == ActionKind::OpenPanel);
        CHECK_EQ(r.action.sarg, std::string("periodic"));

        r = run(":p control");
        CHECK(r.ok);
        CHECK(r.action.kind == ActionKind::OpenPanel);
        CHECK_EQ(r.action.sarg, std::string("control"));

        r = run("panel molecules");
        CHECK(r.ok);
        CHECK_EQ(r.action.sarg, std::string("molecules"));

        r = run("panel orb");
        CHECK(!r.ok);
        CHECK_CONTAINS(r.message, "E: unknown panel: orb");

        r = run("panel settings");
        CHECK(!r.ok);
        CHECK_CONTAINS(r.message, "E:");
        r = run("panel editor");
        CHECK(!r.ok);
        CHECK_CONTAINS(r.message, "stage G");

        r = run("panels");
        CHECK(!r.ok);
        CHECK_CONTAINS(r.message, "E:");

        r = run("close");
        CHECK(r.ok);
        CHECK(r.action.kind == ActionKind::CloseTop);
        r = run("only");
        CHECK(r.ok);
        CHECK(r.action.kind == ActionKind::CloseOthers);

        r = run("view 2d");
        CHECK(r.ok);
        CHECK(r.action.kind == ActionKind::SetView);
        CHECK_EQ(r.action.sarg, std::string("2d"));
        r = run("view 3D");
        CHECK(r.ok);
        CHECK_EQ(r.action.sarg, std::string("3d"));
        r = run("view");
        CHECK(!r.ok);
        CHECK_EQ(r.message, std::string("E: argument required: view <3d|2d>"));
        r = run("view 4d");
        CHECK(!r.ok);
        CHECK_EQ(r.message, std::string("E: expected 3d or 2d: 4d"));

        r = run("model ball");
        CHECK(r.ok);
        CHECK(r.action.kind == ActionKind::SetModel);
        CHECK_EQ(r.action.iarg, 0);
        r = run("model space");
        CHECK(r.ok);
        CHECK_EQ(r.action.iarg, 1);
        r = run("model big");
        CHECK(!r.ok);
        CHECK_CONTAINS(r.message, "E: expected ball or space: big");

        r = run("labels all");
        CHECK(r.ok);
        CHECK(r.action.kind == ActionKind::SetLabels);
        CHECK_EQ(r.action.sarg, std::string("all"));
        r = run("labels selected");
        CHECK(r.ok);
        CHECK_EQ(r.action.sarg, std::string("selected"));
        r = run("labels off");
        CHECK(r.ok);
        CHECK_EQ(r.action.sarg, std::string("off"));
        r = run("labels none");
        CHECK(!r.ok);
        CHECK_CONTAINS(r.message, "E: expected all, selected or off: none");

        r = run("rotate");
        CHECK(r.ok);
        CHECK(r.action.kind == ActionKind::SetRotate);
        CHECK_EQ(r.action.iarg, -1);
        r = run("rotate on");
        CHECK(r.ok);
        CHECK_EQ(r.action.iarg, 1);
        r = run("rotate off");
        CHECK(r.ok);
        CHECK_EQ(r.action.iarg, 0);
        r = run("rotate maybe");
        CHECK(!r.ok);
        CHECK_CONTAINS(r.message, "E: expected on or off: maybe");

        // 电荷：+n / -n 是增量；裸 0 是回到中性
        r = run("charge +1");
        CHECK(r.ok);
        CHECK(r.action.kind == ActionKind::SetCharge);
        CHECK_EQ(r.action.iarg, 1);
        CHECK(r.action.sarg.empty());
        r = run(":ch -2");
        CHECK(r.ok);
        CHECK_EQ(r.action.iarg, -2);
        r = run("charge 0");
        CHECK(r.ok);
        CHECK(r.action.kind == ActionKind::SetCharge);
        CHECK_EQ(r.action.iarg, 0);
        CHECK_EQ(r.action.sarg, std::string("reset"));
        r = run("charge");
        CHECK(!r.ok);
        CHECK_EQ(r.message, std::string("E: argument required: charge <+n|-n|0>"));
        r = run("charge foo");
        CHECK(!r.ok);
        CHECK_EQ(r.message, std::string("E: invalid charge: foo"));
        r = run("charge 1x");
        CHECK(!r.ok);
        CHECK_CONTAINS(r.message, "E: invalid charge: 1x");

        // 元素
        r = run("element Fe");
        CHECK(r.ok);
        CHECK(r.action.kind == ActionKind::SelectElement);
        CHECK_EQ(r.action.iarg, 26);
        CHECK_CONTAINS(r.message, "Fe");
        r = run(":el 8");
        CHECK(r.ok);
        CHECK_EQ(r.action.iarg, 8);
        r = run("element fe");
        CHECK(r.ok);
        CHECK_EQ(r.action.iarg, 26);
        r = run("element Xx");
        CHECK(!r.ok);
        CHECK_EQ(r.message, std::string("E: unknown element: Xx (try :table)"));

        r = run("table");
        CHECK(r.ok);
        CHECK(r.action.kind == ActionKind::OpenPanel);
        CHECK_EQ(r.action.sarg, std::string("periodic"));

        r = run("levels");
        CHECK(r.ok);
        CHECK(r.action.kind == ActionKind::OpenPanel);
        CHECK_EQ(r.action.sarg, std::string("levels"));
        CHECK_EQ(r.action.iarg, 0);
        r = run(":lv Fe");
        CHECK(r.ok);
        CHECK_EQ(r.action.sarg, std::string("levels"));
        CHECK_EQ(r.action.iarg, 26);
        r = run("levels Xx");
        CHECK(!r.ok);
        CHECK_CONTAINS(r.message, "E: unknown element: Xx");

        // 轨道形状
        r = run("orbital pz");
        CHECK(r.ok);
        CHECK(r.action.kind == ActionKind::SetOrbital);
        CHECK_EQ(r.action.sarg, std::string("p_z"));
        CHECK_EQ(r.action.iarg, static_cast<int>(orbital::ShapeKind::Pz));
        r = run(":orb dz2");
        CHECK(r.ok);
        CHECK_EQ(r.action.sarg, std::string("d_z2"));
        r = run(":orb fz");
        CHECK(!r.ok);
        CHECK_EQ(r.message, std::string("E: unknown orbital: fz (try s, px, py, pz, dxy, dyz, dxz, dx2-y2, dz2)"));
        r = run("orbital");
        CHECK(!r.ok);
        CHECK_CONTAINS(r.message, "E: argument required: orbital <shape>");

        // 电子云
        r = run("cloud");
        CHECK(r.ok);
        CHECK(r.action.kind == ActionKind::SetCloud);
        CHECK_EQ(r.action.iarg, 0);
        CHECK(r.action.sarg.empty());
        r = run(":cl 3dz2");
        CHECK(r.ok);
        CHECK(r.action.kind == ActionKind::SetCloud);
        CHECK_EQ(r.action.iarg, 3);
        CHECK_EQ(r.action.sarg, std::string("d_z2"));
        r = run("cloud 2p");
        CHECK(r.ok);
        CHECK_EQ(r.action.iarg, 2);
        CHECK_EQ(r.action.sarg, std::string("p_z"));
        r = run("cloud 2d");
        CHECK(!r.ok);
        CHECK_CONTAINS(r.message, "E: invalid orbital: 2d");
        r = run("cloud fz");
        CHECK(!r.ok);
        CHECK_CONTAINS(r.message, "E: invalid orbital: fz");

        // 晶体
        r = run("crystal nacl");
        CHECK(r.ok);
        CHECK(r.action.kind == ActionKind::SetCrystal);
        CHECK_EQ(r.action.sarg, std::string("nacl"));
        r = run(":cr NaCl");
        CHECK(r.ok);
        CHECK_EQ(r.action.sarg, std::string("nacl"));
        r = run("crystal");
        CHECK(r.ok);
        CHECK(r.action.kind == ActionKind::SetCrystal);
        CHECK(r.action.sarg.empty());
        r = run("crystal cscl");
        CHECK(!r.ok);
        CHECK_CONTAINS(r.message, "E: unknown crystal: cscl");

        r = run("molecules");
        CHECK(r.ok);
        CHECK(r.action.kind == ActionKind::OpenPanel);
        CHECK_EQ(r.action.sarg, std::string("molecules"));
        r = run(":mol");
        CHECK(r.ok);
        CHECK_EQ(r.action.sarg, std::string("molecules"));

        // 阶段占位
        r = run("edit");
        CHECK(!r.ok);
        CHECK_EQ(r.message, std::string("E: editor is available in stage G"));
        r = run("write x.mol");
        CHECK(!r.ok);
        CHECK_CONTAINS(r.message, "stage G");
        r = run("settings");
        CHECK(!r.ok);
        CHECK_CONTAINS(r.message, "E:");
        r = run("set labels=off");
        CHECK(!r.ok);
        CHECK_CONTAINS(r.message, "E:");
    }

    // ---------- 补全 ----------
    {
        CHECK(hasCandidate(CommandRegistry::complete("ta"), "table"));
        const std::vector<std::string> op = CommandRegistry::complete("op");
        CHECK_EQ(op.size(), static_cast<std::size_t>(1));
        CHECK(hasCandidate(op, "open"));

        const std::vector<std::string> pa = CommandRegistry::complete(":pa");
        CHECK_EQ(pa.size(), static_cast<std::size_t>(2));
        CHECK(hasCandidate(pa, "panel"));
        CHECK(hasCandidate(pa, "panels"));

        // 显式缩写的补全：home -> startup
        CHECK(hasCandidate(CommandRegistry::complete("home"), "startup"));

        // 已经有参数（含空格）时 D45 不补参数
        CHECK(CommandRegistry::complete("table ").empty());
        CHECK(CommandRegistry::complete("zzz").empty());

        // 空输入列出全部命令名
        const std::vector<std::string> all = CommandRegistry::complete("");
        CHECK_EQ(all.size(), CommandRegistry::specs().size());
    }

    // ---------- 帮助文本（由命令表生成）----------
    {
        const std::string all = CommandRegistry::helpText();
        for (const app::CommandSpec& spec : CommandRegistry::specs())
            CHECK_CONTAINS(all, std::string(":") + spec.name);

        const std::string openHelp = CommandRegistry::helpText("open");
        CHECK_CONTAINS(openHelp, ":open");
        CHECK_CONTAINS(openHelp, "open a .mol / .pdb file");

        const std::string abbrevHelp = CommandRegistry::helpText("o");
        CHECK_CONTAINS(abbrevHelp, ":open");

        const std::string unknown = CommandRegistry::helpText("nosuch");
        CHECK_CONTAINS(unknown, "E: unknown command: nosuch");
    }

    TEST_MAIN_END();
}

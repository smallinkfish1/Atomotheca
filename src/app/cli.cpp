// src/app/cli.cpp
// 第 21 天：从 main.cpp 原样搬过来的命令行分支（--help / --version / 五个 --dump）。
//
// 这一段是「纯数据层验证」的地盘：全部不打开窗口、不需要 GL 上下文，
// 所以在没有显卡的沙箱 / CI 里也能跑。也正因为如此，它和 main 里的
// 窗口初始化应该分开 —— 两件事的失败原因完全不同。

#include "app/cli.h"

#include "app/app_state.h"
#include "app/scene.h"
#include "orbital/cloud.h"
#include "orbital/element.h"
#include "orbital/shape.h"
#include "scene/atom_scene.h"
#include "scene/ionic_scene.h"
#include "ui/energy_diagram.h"
#include "ui/periodic_table.h"

#include <cctype>
#include <exception>
#include <iostream>
#include <string>

#ifndef APP_VERSION
#  define APP_VERSION "0.3.0-dev"
#endif

namespace cli {

namespace {

#ifndef __EMSCRIPTEN__

void printHelp()
{
    std::cout
        << "Molecule Viewer v" << APP_VERSION << "\n\n"
        << "用法: molecule_viewer [分子文件] [--dump <元素符号>]\n"
        << "                      [--dump-table] [--dump-levels <元素符号>]\n"
        << "                      [--dump-shells <元素符号> [电荷]]\n"
        << "                      [--dump-atom3d <元素符号> [电荷]]\n"
        << "                      [--dump-crystal <晶体名> [复制次数]]\n"
        << "                      [--dump-orbital [形状]]\n"
        << "                      [--dump-cloud [n+形状]]\n\n"
        << "  [分子文件]   支持 .mol (V2000) 和 .pdb\n"
        << "               省略时默认加载 assets/methane.mol\n\n"
        << "  --dump <符号>  打印元素的原子参数（中子数、区块、电子排布）与所有常见离子\n"
        << "                 （含 Shannon 六配位离子半径），然后退出。\n"
        << "                 用来单独验证数据层，不打开窗口。\n\n"
        << "                 例: --dump O   --dump Fe\n\n"
        << "  --dump-table   以 ASCII 打印周期表（18 族 × N 周期），然后退出。\n"
        << "                 用来核对「按 period/group 定位」的排布是否正确，\n"
        << "                 同样不需要显卡。'.' 表示真实存在但数据库没收录。\n\n"
        << "  --dump-levels <符号> 以 ASCII 打印能级图（中性原子 + 所有常见离子）。\n"
        << "                 从上到下是能量由高到低，所以 4s 会出现在 3d 下面。\n"
        << "                 例: --dump-levels Fe\n\n"
        << "  --dump-shells <符号> [电荷]\n"
        << "                 以 ASCII 打印「核 + 电子层」：质子/中子数、每层几个电子，\n"
        << "                 以及一个 o 代表一个电子的条形图。这是 2D 玻尔视图的文本版，\n"
        << "                 也是第 24 天 3D 壳层的同一份数据。\n"
        << "                 电荷省略时为中性原子。\n"
        << "                 例: --dump-shells Fe   --dump-shells Fe 2   --dump-shells O -2\n\n"
        << "  --dump-atom3d <符号> [电荷]\n"
        << "                 打印 3D 原子模型（核 + 电子壳层）的构建结果：核子数、\n"
        << "                 核半径、每层半径与电子数、以及两个批次各自的 draw call 数。\n"
        << "                 半径以「最外层壳半径 = 1」为单位。这是 --dump-shells 的\n"
        << "                 3D 版：壳层电子数必须与它逐字相同（同一个聚合函数）。\n"
        << "                 例: --dump-atom3d Fe   --dump-atom3d O -2\n\n"
        << "  --dump-crystal <晶体名> [复制次数]\n"
        << "                 打印离子晶体的构建结果：晶格常数、位点数、每种离子的\n"
        << "                 半径与个数、最近邻距离与配位数、近邻壳层表，以及\n"
        << "                 1 次 draw call 覆盖多少颗球。复制次数取 1..3（1×1×1 … 3×3×3），\n"
        << "                 省略时用晶体文件里写的默认值。\n"
        << "                 半径是 Shannon 六配位值，不是「球棍模型」的显示半径 ——\n"
        << "                 NaCl 里 Na⁺ 102 pm 与 Cl⁻ 181 pm 之比就是这个功能的主题。\n"
        << "                 例: --dump-crystal nacl   --dump-crystal nacl 2\n\n"
        << "  --dump-orbital [形状]  打印轨道网格的自检结果与 ASCII 剖面。\n"
        << "                 形状可取 s / px / py / pz /\n"
        << "                          dxy / dyz / dxz / dx2y2 / dz2，省略则九个全打。\n"
        << "                 检查顶点数、包围盒、法线长度、三角形绕序、\n"
        << "                 顶点是否落在解析曲面上、有向体积是否对得上。\n"
        << "                 例: --dump-orbital   --dump-orbital dz2\n\n"
        << "  --dump-cloud [n形状]  打印电子云采样的自检结果与 ASCII 剖面。\n"
        << "                 写法是「主量子数 + 形状」：1s / 2pz / 3dz2 / 4dxy，\n"
        << "                 省略则打一组默认轨道的摘要表。\n"
        << "                 检查 <r> 与 <r2> 是否对上闭式解、<cos2> 是否对上球面积分、\n"
        << "                 径向节面数是否等于 n-l-1、径向 CDF 的 KS 统计量。\n"
        << "                 例: --dump-cloud   --dump-cloud 3dz2\n\n"
        << "操作:\n"
        << "  左键拖拽     旋转视角\n"
        << "  左键单击     选中原子\n"
        << "  Shift+单击   追加选中第二个原子\n"
        << "  滚轮         缩放\n"
        << "  空格         切换 球棍 / 空间填充 模型\n"
        << "  Tab          显示 / 隐藏控制面板\n"
        << "  P            显示 / 隐藏元素周期表\n"
        << "  L            显示 / 隐藏能级图\n"
        << "  O            显示 / 隐藏轨道形状（s / p / d）\n"
        << "  C            显示 / 隐藏电子云（概率密度点云）\n"
        << "  V            切换原子视图 2D（玻尔壳层）/ 3D\n"
        << "  A            显示 / 隐藏 3D 原子模型（核 + 电子壳层）\n"
        << "  N            显示 / 隐藏原子模型里的核子\n"
        << "  E            显示 / 隐藏原子模型里的电子壳层\n"
        << "  I            显示 / 隐藏离子晶体（与原子模型互斥）\n"
        << "  Ctrl+O       打开分子文件\n"
        << "  + / -        当前原子的电荷 +1 / -1（0 → Fe2+ → Fe3+ …）\n"
        << "  Esc          取消选择；没有选中时退出\n";
}

// 元素不存在时把可用符号列出来 —— 比只说"没有这个元素"有用得多
void printUnknownElement(const std::string& symbol)
{
    std::cerr << "[错误] 数据库里没有元素: " << symbol << "\n";
    std::cerr << "       当前可用: ";
    for (const orbital::Element& e : g_elements.elements())
        std::cerr << e.symbol << ' ';
    std::cerr << "\n";
}

// --dump-cloud 的默认摘要表。特意把 1s / 2s / 3s 排在一起：
// 三者的角向部分完全一样，只有径向不同。第 19 天的 |Y| 形状画出来是同一颗球，
// 这里却能看出「一个球套一个球」——这就是补上 R_nl 的意义。
int runDumpCloud(int n, orbital::ShapeKind kind, bool spec,
                 const std::string& badSpec)
{
    const int kDumpPoints = 20000;   // 2 万点下统计量已经够用，全打一遍只要几十毫秒

    if (!badSpec.empty())
    {
        std::cerr << "[错误] 不存在这个轨道: " << badSpec << "\n";
        std::cerr << "       写法是「主量子数 + 形状」，例如 3dz2 / 4p_x / 1s。\n";
        std::cerr << "       n 只能取 1..6，并且 l <= n-1（所以 1p、2d 都不存在）；\n"
                  << "       角向部分目前只做到 s / p / d，f 及更高还没实现。\n";
        return -1;
    }

    if (spec)
    {
        std::cout << orbital::describeCloud(n, kind, kDumpPoints);
        return 0;
    }

    struct Entry
    {
        int                n;
        orbital::ShapeKind kind;
    };
    static const Entry kDefaults[] = {
        { 1, orbital::ShapeKind::S   },
        { 2, orbital::ShapeKind::S   },
        { 3, orbital::ShapeKind::S   },
        { 2, orbital::ShapeKind::Pz  },
        { 3, orbital::ShapeKind::Pz  },
        { 3, orbital::ShapeKind::Dz2 },
        { 3, orbital::ShapeKind::Dxy },
        { 4, orbital::ShapeKind::S   },
    };

    std::cout << "electron cloud sampling check   (20000 points each, seed = 1)\n";
    std::cout << "  <r> / <r2> : sample vs closed form      cos2 : sample vs sphere integral\n";
    std::cout << "  r98 : radius holding 98% (a0)           nodes : measured / n-l-1\n\n";

    for (const Entry& e : kDefaults)
        std::cout << orbital::cloudSummaryLine(e.n, e.kind, kDumpPoints) << "\n";

    std::cout << "\nuse --dump-cloud 3dz2 for one orbital in full (stats + ASCII slice)\n";
    return 0;
}

// 「可选整数」的解析：只有下一个词确实能读成整数时才吃掉它。
// 第 23 天叫 takeOptionalCharge（电荷），第 25 天 --dump-crystal 的复制次数
// 要的是同一套逻辑，于是改名 —— 名字说的是它做的事，不是某个调用点的语义。
//
// 为什么要有这条规则：可选参数在命令行里天生有歧义 —— 下一个词也可能是
// 分子文件路径。`--dump-shells Fe methane.mol` 必须把 methane.mol 留给后面，
// 而不是报「电荷写错了」。
//
// 电荷是带符号的（O -2），所以首字符除了数字还允许 '+' / '-'。
// 形如 "+x"、"2.5" 这种「看起来想写电荷」的，标记为 bad 而不是默默忽略：
// 用户显然是想写电荷，静默丢弃会让他以为程序算错了。
bool takeOptionalInt(int argc, char** argv, int& i, int& value, bool& bad)
{
    if (i + 1 >= argc) return false;

    const std::string next = argv[i + 1];
    if (next.empty()) return false;
    if (!std::isdigit(static_cast<unsigned char>(next[0])) &&
        next[0] != '+' && next[0] != '-')
    {
        return false;
    }

    std::size_t used = 0;
    try
    {
        value = std::stoi(next, &used);
    }
    catch (const std::exception&)
    {
        bad  = true;
        used = next.size();
    }
    if (used != next.size()) bad = true;

    ++i;
    return true;
}

#endif   // !__EMSCRIPTEN__

}   // namespace

Options parse(int argc, char** argv)
{
    Options opt;

#ifdef __EMSCRIPTEN__
    // Web：没有命令行参数。数据库由 main 自己加载。
    (void)argc;
    (void)argv;
    return opt;
#else
    std::string dumpSymbol;        // --dump 的目标元素符号，空表示不 dump
    bool        dumpTable = false; // --dump-table：打印 ASCII 周期表
    std::string dumpLevelsSymbol;  // --dump-levels 的目标元素符号
    bool        dumpOrbital    = false;
    bool        dumpOrbitalAll = false;   // 不带形状参数 = 九个形状全打
    orbital::ShapeKind dumpOrbitalKind = orbital::ShapeKind::S;

    bool        dumpCloud     = false;
    bool        dumpCloudSpec = false;
    std::string dumpCloudBad;             // 形如 "2d" / "7s"：想写轨道，但这组合不存在
    int         dumpCloudN    = 1;
    orbital::ShapeKind dumpCloudKind = orbital::ShapeKind::S;

    // --dump-shells <符号> [电荷]
    std::string dumpShellsSymbol;
    int         dumpShellsCharge = 0;
    bool        dumpShellsBadCharge = false;

    // --dump-atom3d <符号> [电荷]（第 24 天）
    std::string dumpAtomSymbol;
    int         dumpAtomCharge = 0;
    bool        dumpAtomBadCharge = false;

    // --dump-crystal <晶体名> [复制次数]（第 25 天）
    std::string dumpCrystalName;
    // -1 = 命令行没给，用晶体文件里的默认值。
    // 不用 0 当哨兵：0 是用户可能真的敲出来的值，那时应该报错而不是悄悄用默认值。
    int         dumpCrystalRepeat    = -1;
    bool        dumpCrystalBadRepeat = false;

    for (int i = 1; i < argc; ++i)
    {
        const std::string arg = argv[i];

        if (arg == "-h" || arg == "--help")
        {
            printHelp();
            opt.exitNow  = true;
            opt.exitCode = 0;
            return opt;
        }
        if (arg == "-v" || arg == "--version")
        {
            std::cout << "Molecule Viewer v" << APP_VERSION << "\n";
            opt.exitNow  = true;
            opt.exitCode = 0;
            return opt;
        }

        // --dump 排他执行：打印完就退出，不初始化 GLFW，也不需要分子文件
        if (arg == "--dump")
        {
            if (i + 1 >= argc)
            {
                std::cerr << "[错误] --dump 后面要跟元素符号，例如: --dump Fe\n";
                opt.exitNow  = true;
                opt.exitCode = -1;
                return opt;
            }
            dumpSymbol = argv[++i];
            continue;
        }

        if (arg == "--dump-table")
        {
            dumpTable = true;
            continue;
        }

        if (arg == "--dump-levels")
        {
            if (i + 1 >= argc)
            {
                std::cerr << "[错误] --dump-levels 后面要跟元素符号，例如: --dump-levels Fe\n";
                opt.exitNow  = true;
                opt.exitCode = -1;
                return opt;
            }
            dumpLevelsSymbol = argv[++i];
            continue;
        }

        // --dump-shells <符号> [电荷]
        // 电荷是可选的，所以按「下一个词能不能读成带符号整数」决定要不要吃掉它。
        if (arg == "--dump-shells")
        {
            if (i + 1 >= argc)
            {
                std::cerr << "[错误] --dump-shells 后面要跟元素符号，例如: --dump-shells Fe\n"
                          << "       可选第二个参数是电荷: --dump-shells Fe 2\n";
                opt.exitNow  = true;
                opt.exitCode = -1;
                return opt;
            }
            dumpShellsSymbol = argv[++i];
            takeOptionalInt(argc, argv, i, dumpShellsCharge, dumpShellsBadCharge);
            continue;
        }

        // --dump-atom3d <符号> [电荷]（第 24 天：核 + 电子壳层的文本版）
        if (arg == "--dump-atom3d")
        {
            if (i + 1 >= argc)
            {
                std::cerr << "[错误] --dump-atom3d 后面要跟元素符号，例如: --dump-atom3d Fe\n"
                          << "       可选第二个参数是电荷: --dump-atom3d Fe 2\n";
                opt.exitNow  = true;
                opt.exitCode = -1;
                return opt;
            }
            dumpAtomSymbol = argv[++i];
            takeOptionalInt(argc, argv, i, dumpAtomCharge, dumpAtomBadCharge);
            continue;
        }

        // --dump-crystal <晶体名> [复制次数]（第 25 天）
        // 晶体名是必填的，复制次数可选 —— 晶体名不会是纯数字，所以
        // 「下一个词能读成整数」就能无歧义地判定要不要吃掉它。
        if (arg == "--dump-crystal")
        {
            if (i + 1 >= argc)
            {
                std::cerr << "[错误] --dump-crystal 后面要跟晶体名，例如: --dump-crystal nacl\n"
                          << "       可选第二个参数是复制次数 1..3: --dump-crystal nacl 2\n";
                opt.exitNow  = true;
                opt.exitCode = -1;
                return opt;
            }
            dumpCrystalName = argv[++i];
            takeOptionalInt(argc, argv, i, dumpCrystalRepeat, dumpCrystalBadRepeat);
            continue;
        }

        // --dump-orbital [形状]
        // 形状参数是可选的，而「可选参数」在命令行里天然有歧义（下一个词
        // 也可能是分子文件路径）。所以只在它确实能解析成形状名时才吃掉它。
        if (arg == "--dump-orbital")
        {
            dumpOrbital    = true;
            dumpOrbitalAll = true;

            if (i + 1 < argc)
            {
                orbital::ShapeKind k = orbital::ShapeKind::S;
                if (orbital::parseShapeKind(argv[i + 1], &k))
                {
                    dumpOrbitalKind = k;
                    dumpOrbitalAll  = false;
                    ++i;
                }
            }
            continue;
        }

        // --dump-cloud [n + 形状]，同样的可选参数处理
        if (arg == "--dump-cloud")
        {
            dumpCloud = true;

            if (i + 1 < argc)
            {
                int                nn = 1;
                orbital::ShapeKind k  = orbital::ShapeKind::S;
                if (orbital::parseOrbitalSpec(argv[i + 1], &nn, &k))
                {
                    dumpCloudN    = nn;
                    dumpCloudKind = k;
                    dumpCloudSpec = true;
                    ++i;
                }
                else
                {
                    // 以数字开头就说明用户想写轨道（2d、7s、0s…），只是组合不存在。
                    // 这种要报错，不能默默按「没给参数」处理——那样会打一张
                    // 摘要表，用户还以为 2d 被接受了。
                    const std::string next = argv[i + 1];
                    if (!next.empty() && std::isdigit(static_cast<unsigned char>(next[0])))
                        dumpCloudBad = next;
                }
            }
            continue;
        }

        opt.moleculePath = arg;
    }

    // ---------- 元素数据库 ----------
    // 放在 GLFW 初始化之前：--dump 是纯数据层验证，不需要窗口，
    // 数据和渲染彻底解耦，headless（无显卡/CI）环境也能跑。
    std::string dbError;
    const bool  dbOk = scene::loadElementDatabase(&dbError);
    if (!dbOk)
    {
        std::cerr << "[错误] 元素数据库加载失败: " << dbError << "\n";
        std::cerr << "       分子查看器继续运行，但 Atomotheca 面板不可用。\n";
    }
    else
    {
        std::cout << "元素数据库: " << g_elements.size() << " 个元素";
        // 顺带打印氧的排布，一眼确认数据层是通的
        if (const orbital::Element* oxygen = g_elements.find("O"))
            std::cout << "  |  示例 O: " << oxygen->configString();
        std::cout << std::endl;
    }

    // ---------- 晶体数据库（第 25 天）----------
    // 和元素库一样，在 GLFW 之前加载：--dump-crystal 是纯数据/纯几何验证。
    // 失败不致命：分子查看器照常运行，只是晶体面板与 --dump-crystal 不可用。
    std::string crystalError;
    const bool  crystalOk = scene::loadCrystalDatabase(&crystalError);
    if (!crystalOk)
        std::cerr << "[错误] 晶体数据库加载失败: " << crystalError << "\n";

    // ---------- --dump ----------
    if (!dumpSymbol.empty())
    {
        opt.exitNow = true;
        if (!dbOk) { opt.exitCode = -1; return opt; }

        const orbital::Element* element = scene::findElementLoose(dumpSymbol);
        if (element == nullptr)
        {
            printUnknownElement(dumpSymbol);
            opt.exitCode = -1;
            return opt;
        }

        std::cout << orbital::describe(*element);
        opt.exitCode = 0;
        return opt;
    }

    // ---------- --dump-table ----------
    // 窗口在这一层验证不了（开发环境没有 GL 上下文），
    // 但排布逻辑是纯计算，用终端输出就能核对 18 族的定位对不对。
    if (dumpTable)
    {
        opt.exitNow = true;
        if (!dbOk) { opt.exitCode = -1; return opt; }
        ui::printPeriodicTableAscii(g_elements);
        opt.exitCode = 0;
        return opt;
    }

    // ---------- --dump-levels ----------
    // 和 --dump-table 同一个思路：窗口在这一层验证不了，但「谁在谁上方」是纯数据。
    // 一次把中性原子和所有常见离子都打出来，顺便核一遍 makeIon() 的推算结果。
    if (!dumpLevelsSymbol.empty())
    {
        opt.exitNow = true;
        if (!dbOk) { opt.exitCode = -1; return opt; }

        const orbital::Element* element = scene::findElementLoose(dumpLevelsSymbol);
        if (element == nullptr)
        {
            printUnknownElement(dumpLevelsSymbol);
            opt.exitCode = -1;
            return opt;
        }

        ui::printEnergyDiagramAscii(g_elements, element->atomicNumber, 0);
        for (const orbital::IonInfo& ion : element->commonIons)
            ui::printEnergyDiagramAscii(g_elements, element->atomicNumber, ion.charge);
        opt.exitCode = 0;
        return opt;
    }

    // ---------- --dump-shells ----------
    // 2D 玻尔视图在第 23 天做，但它画的是同心圆 —— 没有 GL 上下文看不见。
    // 「Fe 是 2 8 14 2 四层」这件事是纯数据，用终端核对最快，
    // 而且第 24 天的 3D 壳层要显示的是同一份数（同一个聚合函数）。
    if (!dumpShellsSymbol.empty())
    {
        opt.exitNow = true;
        if (!dbOk) { opt.exitCode = -1; return opt; }

        if (dumpShellsBadCharge)
        {
            std::cerr << "[错误] 电荷要写成整数，例如: --dump-shells Fe 2 / --dump-shells O -2\n";
            opt.exitCode = -1;
            return opt;
        }

        const orbital::Element* element = scene::findElementLoose(dumpShellsSymbol);
        if (element == nullptr)
        {
            printUnknownElement(dumpShellsSymbol);
            opt.exitCode = -1;
            return opt;
        }

        // 电荷不能剥到「负电子」，也不能超过 D22 定的阴离子上限
        const int charge = dumpShellsCharge;
        if (charge > element->atomicNumber || charge < app::MIN_CHARGE)
        {
            std::cerr << "[错误] " << element->symbol << " 的电荷 " << charge
                      << " 超出范围 [" << app::MIN_CHARGE << ", "
                      << element->atomicNumber << "]\n";
            opt.exitCode = -1;
            return opt;
        }

        std::cout << orbital::describeShells(*element, charge);
        opt.exitCode = 0;
        return opt;
    }

    // ---------- --dump-atom3d ----------
    // 第 24 天：3D 核与壳层的几何在窗口里才看得见，但「几个球、每层多大」
    // 是纯数据。这份输出同时是验收依据：
    //   Fe → 56 个核子（26 p + 30 n）、4 层、82 个不透明实例 = 1 次 draw call。
    if (!dumpAtomSymbol.empty())
    {
        opt.exitNow = true;
        if (!dbOk) { opt.exitCode = -1; return opt; }

        if (dumpAtomBadCharge)
        {
            std::cerr << "[错误] 电荷要写成整数，例如: --dump-atom3d Fe 2 / --dump-atom3d O -2\n";
            opt.exitCode = -1;
            return opt;
        }

        const orbital::Element* element = scene::findElementLoose(dumpAtomSymbol);
        if (element == nullptr)
        {
            printUnknownElement(dumpAtomSymbol);
            opt.exitCode = -1;
            return opt;
        }

        if (dumpAtomCharge > element->atomicNumber || dumpAtomCharge < app::MIN_CHARGE)
        {
            std::cerr << "[错误] " << element->symbol << " 的电荷 " << dumpAtomCharge
                      << " 超出范围 [" << app::MIN_CHARGE << ", "
                      << element->atomicNumber << "]\n";
            opt.exitCode = -1;
            return opt;
        }

        // outerRadius = 1：所有半径都以「最外层壳」为单位，和分子尺度无关，
        // 这样输出可以逐字比对（不依赖当前加载了哪个分子）。
        scene::AtomSceneParams params;
        params.outerRadius = 1.0f;

        std::cout << scene::describeAtomScene(*element, dumpAtomCharge, params);
        opt.exitCode = 0;
        return opt;
    }

    // ---------- --dump-crystal ----------
    // 第 25 天：晶体在窗口里画得对不对，最终只能靠肉眼；但「几个球、离多远、
    // 配位数几」是纯几何，可以逐字核对。这份输出就是那三个问题的答案：
    //   nacl  → 8 个离子、Na-Cl 282 pm、配位数 6（不是胞内可见的 3）
    if (!dumpCrystalName.empty())
    {
        opt.exitNow = true;
        if (!dbOk) { opt.exitCode = -1; return opt; }
        if (!crystalOk) { opt.exitCode = -1; return opt; }

        if (dumpCrystalBadRepeat)
        {
            std::cerr << "[错误] 复制次数要写成整数，例如: --dump-crystal nacl 2\n";
            opt.exitCode = -1;
            return opt;
        }

        const data::Crystal* crystal = g_crystals.find(dumpCrystalName);
        if (crystal == nullptr)
        {
            std::cerr << "[错误] 没有叫这个的晶体: " << dumpCrystalName << "\n";
            std::cerr << "       当前可用: ";
            for (const data::Crystal& c : g_crystals.crystals())
                std::cerr << c.name << ' ';
            std::cerr << "\n";
            opt.exitCode = -1;
            return opt;
        }

        // 没给（-1）才用晶体文件里的默认值；给了就按给的校验
        const int repeat = (dumpCrystalRepeat < 0) ? crystal->repeat
                                                   : dumpCrystalRepeat;
        if (repeat < 1 || repeat > 3)
        {
            std::cerr << "[错误] 复制次数只能取 1..3（现在是 " << repeat
                      << "）；3×3×3 = 216 个球，再多就该等第 28 天的晶体库了\n";
            opt.exitCode = -1;
            return opt;
        }

        // 元素符号是否存在要在建场景之前查：数据文件里写错一个符号，
        // 报错必须指到 sites[k]，而不是画面上少一颗球。
        std::string speciesError;
        if (!scene::validateCrystalSpecies(*crystal, g_elements, &speciesError))
        {
            std::cerr << "[错误] " << crystal->name << ": " << speciesError << "\n";
            opt.exitCode = -1;
            return opt;
        }

        // targetRadius = 1：和 --dump-atom3d 一样，所有长度以「包围半径」为单位，
        // 输出因此与当前加载了哪个分子无关，可以逐字比对。
        scene::IonicSceneParams params;
        params.targetRadius = 1.0f;
        params.repeat       = repeat;

        std::cout << scene::describeIonicScene(*crystal, g_elements, params);
        opt.exitCode = 0;
        return opt;
    }

    // ---------- --dump-orbital ----------
    // 几何是纯数学，不需要 GL 上下文，也不需要元素数据库。
    if (dumpOrbital)
    {
        opt.exitNow = true;
        if (dumpOrbitalAll)
        {
            for (int k = 0; k < orbital::SHAPE_COUNT; ++k)
            {
                std::cout << orbital::describeShape(static_cast<orbital::ShapeKind>(k));
                std::cout << "\n";
            }
        }
        else
        {
            std::cout << orbital::describeShape(dumpOrbitalKind);
        }
        opt.exitCode = 0;
        return opt;
    }

    // ---------- --dump-cloud ----------
    // 采样也是纯数学：不开窗口、不需要元素数据库，无显卡环境照样能跑。
    if (dumpCloud)
    {
        opt.exitNow  = true;
        opt.exitCode = runDumpCloud(dumpCloudN, dumpCloudKind, dumpCloudSpec, dumpCloudBad);
        return opt;
    }

    return opt;
#endif   // __EMSCRIPTEN__
}

}   // namespace cli

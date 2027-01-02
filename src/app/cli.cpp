// src/app/cli.cpp
// 第 21 天：从 main.cpp 原样搬过来的命令行分支（--help / --version / 五个 --dump）。
//
// 这一段是「纯数据层验证」的地盘：全部不打开窗口、不需要 GL 上下文，
// 所以在没有显卡的沙箱 / CI 里也能跑。也正因为如此，它和 main 里的
// 窗口初始化应该分开 —— 两件事的失败原因完全不同。

#include "app/cli.h"

#include "app/app_state.h"
#include "app/scene.h"
#include "chemistry/aufbau_order.h"
#include "chemistry/electron_config.h"
#include "chemistry/element_database.h"
#include "chemistry/transition.h"
#include "orbital/cloud.h"
#include "orbital/shape.h"
#include "path_utils.h"
#include "scene/atom_scene.h"
#include "scene/ionic_scene.h"
#include "ui/energy_diagram.h"
#include "ui/periodic_table.h"

#include <cctype>
#include <chrono>
#include <exception>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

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
        << "Usage: molecule_viewer [molecule file] [--dump <symbol>]\n"
        << "                      [--dump-table] [--dump-levels <symbol>]\n"
        << "                      [--dump-shells <symbol> [charge]]\n"
        << "                      [--dump-atom3d <symbol> [charge]]\n"
        << "                      [--dump-crystal <name> [repeat]]\n"
        << "                      [--dump-transition <symbol> [charge] [from to]]\n"
        << "                      [--dump-orbital [shape]]\n"
        << "                      [--dump-cloud [n+shape]]\n"
        << "                      [--dump-cache-stats]\n\n"
        << "  [molecule file]  .mol (V2000) or .pdb\n"
        << "                   defaults to assets/methane.mol when omitted\n\n"
        << "  --dump <symbol>  print the full element report: static fields (including\n"
        << "                   electronegativity, covalent / vdw radii, oxidation states),\n"
        << "                   computed electron configuration, per-shell counts, subshell\n"
        << "                   occupations and every common ion (Shannon CN=6 radius), then exit.\n"
        << "                   verifies the data layer and chemistry engine; no window is opened.\n\n"
        << "                   e.g. --dump O   --dump Fe\n\n"
        << "  --dump-table     print the periodic table as ASCII (18 groups x N periods), then exit.\n"
        << "                   verifies the period/group placement; no GPU needed.\n"
        << "                   '.' marks a real element that is not in the database.\n\n"
        << "  --dump-levels <symbol>  print the energy level diagram as ASCII\n"
        << "                   (neutral atom + every common ion).\n"
        << "                   top to bottom is high to low energy, so 4s appears below 3d.\n"
        << "                   e.g. --dump-levels Fe\n\n"
        << "  --dump-shells <symbol> [charge]\n"
        << "                   print nucleus + electron shells as ASCII: protons/neutrons,\n"
        << "                   electrons per shell, and one 'o' per electron.\n"
        << "                   text version of the 2D Bohr view and the same data as the\n"
        << "                   3D shells. charge is omitted for the neutral atom.\n"
        << "                   e.g. --dump-shells Fe   --dump-shells Fe 2   --dump-shells O -2\n\n"
        << "  --dump-atom3d <symbol> [charge]\n"
        << "                   print the 3D atom model (nucleus + electron shells) build\n"
        << "                   result: nucleon counts, nucleus radius, per-shell radius and\n"
        << "                   electron count, and the draw call count of both batches.\n"
        << "                   radii are in units of the outermost shell radius = 1.\n"
        << "                   shell electron counts must match --dump-shells verbatim.\n"
        << "                   e.g. --dump-atom3d Fe   --dump-atom3d O -2\n\n"
        << "  --dump-crystal <name> [repeat]\n"
        << "                   print the ionic crystal build result: lattice constants,\n"
        << "                   site count, radius and count of each ion, nearest neighbour\n"
        << "                   distance and coordination number, neighbour shell table, and\n"
        << "                   how many spheres one draw call covers. repeat is 1..3\n"
        << "                   (1x1x1 ... 3x3x3); defaults to the value in the crystal file.\n"
        << "                   radii are Shannon CN=6 values, not display radii.\n"
        << "                   e.g. --dump-crystal nacl   --dump-crystal nacl 2\n\n"
        << "  --dump-transition <symbol> [charge] [from to]\n"
        << "                   print excitation reference wavelengths for the ion:\n"
        << "                   from the highest occupied subshell (HOMO) to the first\n"
        << "                   three empty subshells above it, or one explicit pair.\n"
        << "                   hydrogen-like ions (H / He+ / Li2+) use the Rydberg formula;\n"
        << "                   everything else looks up transitions.json (schematic values).\n"
        << "                   e.g. --dump-transition H   --dump-transition H 0 2p 3s\n"
        << "                        --dump-transition Na\n\n"
        << "  --dump-orbital [shape]  print the orbital mesh self-check and an ASCII slice.\n"
        << "                   shape: s / px / py / pz /\n"
        << "                          dxy / dyz / dxz / dx2y2 / dz2; all nine when omitted.\n"
        << "                   checks vertex count, bounding box, normal length, winding,\n"
        << "                   surface error, and signed volume.\n"
        << "                   e.g. --dump-orbital   --dump-orbital dz2\n\n"
        << "  --dump-cloud [n+shape]  print the cloud sampling self-check and an ASCII slice.\n"
        << "                   written as principal n + shape: 1s / 2pz / 3dz2 / 4dxy;\n"
        << "                   prints a summary table of default orbitals when omitted.\n"
        << "                   checks <r>, <r2>, <cos2>, radial node count, and the KS statistic.\n"
        << "                   e.g. --dump-cloud   --dump-cloud 3dz2\n\n"
        << "  --dump-cache-stats  print the neutral (charge = 0) configuration cache stats:\n"
        << "                   100 passes over 118 elements, hits / misses, pointer stability,\n"
        << "                   and lookup time; exits non-zero if hits / pointers are wrong.\n\n"
        << "Controls:\n"
        << "  drag LMB      rotate view\n"
        << "  click LMB     select atom\n"
        << "  Shift+click   add a 2nd atom\n"
        << "  wheel         zoom\n"
        << "  Space         ball-and-stick / space-filling\n"
        << "  Tab           show / hide control panel\n"
        << "  P             show / hide periodic table\n"
        << "  L             show / hide energy levels\n"
        << "  O             show / hide orbital shape (s / p / d)\n"
        << "  C             show / hide electron cloud (probability density points)\n"
        << "  V             toggle atom view 2D (Bohr shells) / 3D\n"
        << "  A             show / hide 3D atom model (nucleus + shells)\n"
        << "  N             show / hide nucleons in the atom model\n"
        << "  E             show / hide electron shells in the atom model\n"
        << "  I             show / hide ionic crystal (exclusive with atom model)\n"
        << "  Ctrl+O        open molecule file\n"
        << "  + / -         charge of the current atom +1 / -1 (0 -> Fe2+ -> Fe3+ ...)\n"
        << "  Esc           clear selection; quit when nothing is selected\n";
}

// 元素不存在时把可用符号列出来 —— 比只说"没有这个元素"有用得多
void printUnknownElement(const std::string& symbol)
{
    std::cerr << "[error] no such element in the database: " << symbol << "\n";
    std::cerr << "       available: ";
    for (const chemistry::ElementMeta& e : g_elements.elements())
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
        std::cerr << "[error] no such orbital: " << badSpec << "\n";
        std::cerr << "       format is principal n + shape, e.g. 3dz2 / 4p_x / 1s.\n";
        std::cerr << "       n is 1..6 and l <= n-1 (so 1p and 2d do not exist);\n"
                  << "       angular shapes only go up to s / p / d so far.\n";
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

// 整词是否恰好是一个整数（可带 +/- 号）。
// --dump-transition H 2p 3s 里的 "2p" 不能被当成电荷 2 + 垃圾后缀，
// 所以这里要求整词全是数字（sign 除外），与 takeOptionalInt 的宽松规则不同。
bool isPureInt(const std::string& s)
{
    if (s.empty()) return false;
    std::size_t i = 0;
    if (s[0] == '+' || s[0] == '-') i = 1;
    if (i >= s.size()) return false;
    for (; i < s.size(); ++i)
    {
        if (!std::isdigit(static_cast<unsigned char>(s[i]))) return false;
    }
    return true;
}

// 把文本左对齐补到 width 列，至少留一个空格分隔。
std::string padRight(const std::string& text, std::size_t width)
{
    return text.size() < width ? text + std::string(width - text.size(), ' ') : text + ' ';
}

// 离子半径的显示文本：0 → "n/a"（该价态在六配位下没有可靠值）。
std::string ionRadiusText(double pm)
{
    if (pm <= 0.0) return "n/a";
    std::ostringstream s;
    s << pm << " pm";
    return s.str();
}

// 可空数值显示 '-', 否则按默认浮点格式（与 JSON 字面量一致）。
std::string formatOptionalFloat(const std::optional<float>& value)
{
    if (!value.has_value()) return "-";
    std::ostringstream oss;
    oss << *value;
    return oss.str();
}

// --dump <symbol> 的新报告（D33）：静态字段（含 v2 新字段）+ 引擎算出的排布 + 常见离子。
std::string describeElement(const chemistry::ElementMeta& e,
                            const chemistry::ElementDatabase& db)
{
    const chemistry::ElectronConfigEngine engine(db);
    const chemistry::ElectronConfigResult neutral = engine.computeByZ(e.Z);

    std::ostringstream out;
    out << e.nameEn << " (" << e.symbol << ")\n";
    out << "  atomic number : " << e.Z << "\n";
    out << "  neutron count : " << e.neutronCount
        << "   (most common isotope, mass number A = " << e.massNumber() << ")\n";
    out << "  atomic mass   : " << e.atomicMass << "\n";
    out << "  period / group: " << e.period << " / " << e.group << "\n";
    out << "  category      : " << db.categoryOf(e) << "\n";
    out << "  block         : " << e.block << "\n";
    const auto radiusText = [](const std::optional<float>& value)
    {
        return value.has_value() ? formatOptionalFloat(value) + " A" : std::string("-");
    };
    out << "  electronegativity : " << formatOptionalFloat(e.electronegativity) << "\n";
    out << "  covalent radius   : " << radiusText(e.covalentRadius) << "\n";
    out << "  vdw radius        : " << radiusText(e.vdwRadius) << "\n";
    out << "  oxidation states  : ";
    if (e.commonOxidationStates.empty())
    {
        out << "-";
    }
    else
    {
        for (std::size_t k = 0; k < e.commonOxidationStates.size(); ++k)
        {
            if (k > 0) out << ',';
            out << e.commonOxidationStates[k];
        }
    }
    out << "\n";
    out << "  electrons     : " << neutral.totalElectrons << "\n";
    out << "  config        : " << neutral.configText << "\n";
    out << "  shells        : " << chemistry::formatShells(neutral.shellElectrons) << "\n";

    // 能级顺序：和书写顺序不同时才打印，省得读者以为代码写错了
    const std::string energyText = chemistry::formatFillOrder(neutral.subshells);
    if (energyText != neutral.configText)
        out << "  energy order  : " << energyText << "   (fill order, 4s before 3d)\n";

    // 亚层表按书写顺序（n 升序，同 n 按 l）列出，和排布式一致；
    // 引擎结果按 rank（Madelung 顺序）存放，这里排一份副本。
    std::vector<chemistry::SubshellResult> shellOrder = neutral.subshells;
    std::sort(shellOrder.begin(), shellOrder.end(),
              [](const chemistry::SubshellResult& a, const chemistry::SubshellResult& b)
              {
                  if (a.key.n != b.key.n) return a.key.n < b.key.n;
                  return a.key.l < b.key.l;
              });

    out << "  subshells     :\n";
    for (const chemistry::SubshellResult& item : shellOrder)
    {
        const int cap = item.key.capacity();
        std::string bar(static_cast<std::size_t>(item.electrons), '=');
        std::string pad(static_cast<std::size_t>(cap - item.electrons), '.');
        out << "    " << chemistry::subshellName(item.key) << "  " << item.electrons
            << "/" << cap << "  [" << bar << pad << "]\n";
    }

    if (e.commonIons.empty())
    {
        out << "  common ions   : (none)\n";
    }
    else
    {
        out << "  common ions   :\n";
        for (const chemistry::IonInfo& info : e.commonIons)
        {
            const chemistry::ElectronConfigResult ion = engine.computeByZ(e.Z, info.charge);
            const std::string name = chemistry::ionLabel(e.symbol, info.charge);
            out << "    " << padRight(name, 5)
                << padRight(ionRadiusText(info.radiusPm), 9)
                << "electrons=" << ion.totalElectrons
                << "  " << ion.configText
                << "  shells=" << chemistry::formatShells(ion.shellElectrons) << "\n";
        }
    }
    return out.str();
}

// --dump-shells 的文本报告：核 + 壳层 + 每个电子一个 'o'。
std::string describeShells(const chemistry::ElementMeta& e,
                           const chemistry::ElectronConfigEngine& engine, int charge)
{
    const chemistry::ElectronConfigResult ion = engine.computeByZ(e.Z, charge);
    const std::array<int, 8>& shells = ion.shellElectrons;
    const int shellCount = chemistry::highestShell(shells);

    std::ostringstream out;
    out << chemistry::ionLabel(e.symbol, charge) << "  (" << e.nameEn << ")\n";
    out << "  nucleus       : " << e.Z << " p + " << e.neutronCount << " n"
        << "   (A = " << e.massNumber() << ")\n";
    out << "  electrons     : " << ion.totalElectrons << "   charge "
        << (charge > 0 ? "+" : "") << charge << "\n";
    out << "  shells        : " << shellCount << "   ["
        << chemistry::formatShells(shells) << "]\n";
    for (int n = 1; n <= shellCount; ++n)
    {
        const int count = shells[static_cast<std::size_t>(n)];
        out << "    n=" << n << "  " << padRight(std::to_string(count) + "e", 4)
            << std::string(static_cast<std::size_t>(count), 'o') << "\n";
    }
    out << "  config        : " << ion.configText << "\n";
    return out.str();
}

// --dump-transition 的单行输出：from -> to   波长   能量   波段   可见性。
// 没有参考波长时打印 "(no reference wavelength)" 而不是 0 nm ——
// 0 会被读成一个波长值，且 0 nm 本身没有物理意义。
void printTransitionLine(const chemistry::ElementMeta& element, int charge,
                         const chemistry::Subshell& from,
                         const chemistry::Subshell& to,
                         const chemistry::TransitionDatabase& db)
{
    const double nm = chemistry::transitionWavelengthNm(
        element, charge, from.n, from.l, to.n, to.l, db);

    std::cout << "  " << chemistry::subshellName(from) << " -> "
              << chemistry::subshellName(to);
    if (nm <= 0.0)
    {
        std::cout << "   (no reference wavelength)";
        if (!chemistry::isHydrogenLike(element, charge))
            std::cout << "   not in transitions.json";
        std::cout << "\n";
        return;
    }

    const double ev = 1239.841984 / nm;
    std::cout << "   " << std::fixed << std::setprecision(1) << nm << " nm   "
              << std::setprecision(3) << ev << " eV   "
              << chemistry::wavelengthBandName(nm)
              << (chemistry::isVisibleWavelength(nm) ? "   visible" : "   (non-visible)")
              << "\n";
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
    bool        dumpCacheStats = false;   // --dump-cache-stats（第 37 天）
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

    // --dump-transition <符号> [电荷] [from to]（第 26 天）
    std::string dumpTransitionSymbol;
    int         dumpTransitionCharge = 0;
    bool        dumpTransitionBadCharge = false;
    std::string dumpTransitionFrom;   // 空 = 打印 HOMO -> 前 3 个目标亚层的默认表
    std::string dumpTransitionTo;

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
        // W0 原型隐藏开关：不出现在 --help；必须在「未知参数当分子路径」的兜底之前拦截。
        if (arg == "--w0-prototype")
        {
            opt.prototype = true;
            continue;
        }
        // W1-11 临时隐藏回退开关：旧 v0.6.0 独立面板界面（W2-07 删除）。
        if (arg == "--legacy-ui")
        {
            opt.legacyUi = true;
            continue;
        }

        // --dump 排他执行：打印完就退出，不初始化 GLFW，也不需要分子文件
        if (arg == "--dump")
        {
            if (i + 1 >= argc)
            {
                std::cerr << "[error] --dump needs an element symbol, e.g. --dump Fe\n";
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

        if (arg == "--dump-cache-stats")
        {
            dumpCacheStats = true;
            continue;
        }

        if (arg == "--dump-levels")
        {
            if (i + 1 >= argc)
            {
                std::cerr << "[error] --dump-levels needs an element symbol, e.g. --dump-levels Fe\n";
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
                std::cerr << "[error] --dump-shells needs an element symbol, e.g. --dump-shells Fe\n"
                          << "       optional second argument is the charge: --dump-shells Fe 2\n";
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
                std::cerr << "[error] --dump-atom3d needs an element symbol, e.g. --dump-atom3d Fe\n"
                          << "       optional second argument is the charge: --dump-atom3d Fe 2\n";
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
                std::cerr << "[error] --dump-crystal needs a crystal name, e.g. --dump-crystal nacl\n"
                          << "       optional second argument is the repeat 1..3: --dump-crystal nacl 2\n";
                opt.exitNow  = true;
                opt.exitCode = -1;
                return opt;
            }
            dumpCrystalName = argv[++i];
            takeOptionalInt(argc, argv, i, dumpCrystalRepeat, dumpCrystalBadRepeat);
            continue;
        }

        // --dump-transition <符号> [电荷] [from to]（第 26 天）
        if (arg == "--dump-transition")
        {
            if (i + 1 >= argc)
            {
                std::cerr << "[error] --dump-transition needs an element symbol, e.g. --dump-transition H\n"
                          << "       optional: charge, then from and to subshells: "
                             "--dump-transition H 0 2p 3s\n";
                opt.exitNow  = true;
                opt.exitCode = -1;
                return opt;
            }
            dumpTransitionSymbol = argv[++i];

            // 电荷必须是一个完整整数才会被吃掉（"2p" 留给后面的 from）
            if (i + 1 < argc && isPureInt(argv[i + 1]))
            {
                try
                {
                    dumpTransitionCharge = std::stoi(argv[i + 1]);
                }
                catch (const std::exception&)
                {
                    dumpTransitionBadCharge = true;
                }
                ++i;
            }

            // 剩下的两个词是显式的 from / to 亚层名；只给一个时留给后面的校验报错
            if (i + 1 < argc)
            {
                dumpTransitionFrom = argv[++i];
                if (i + 1 < argc) dumpTransitionTo = argv[++i];
            }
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
        opt.explicitFile = true;
    }

    // ---------- 元素数据库 ----------
    // 放在 GLFW 初始化之前：--dump 是纯数据层验证，不需要窗口，
    // 数据和渲染彻底解耦，headless（无显卡/CI）环境也能跑。
    std::string dbError;
    const bool  dbOk = scene::loadElementDatabase(&dbError);
    if (!dbOk)
    {
        std::cerr << "[error] failed to load element database: " << dbError << "\n";
        std::cerr << "       the molecule viewer keeps running, but the Atomotheca panels are unavailable.\n";
    }
    else
    {
        std::cout << "element database: " << g_elements.size() << " elements";
        // 顺带打印氧的排布，一眼确认数据层是通的
        if (const chemistry::ElementMeta* oxygen = g_elements.findBySymbol("O"))
            std::cout << "  |  example O: "
                      << chemistry::ElectronConfigEngine(g_elements)
                             .computeByZ(oxygen->Z)
                             .configText;
        std::cout << std::endl;
    }

    // ---------- 晶体数据库（第 25 天）----------
    // 和元素库一样，在 GLFW 之前加载：--dump-crystal 是纯数据/纯几何验证。
    // 失败不致命：分子查看器照常运行，只是晶体面板与 --dump-crystal 不可用。
    std::string crystalError;
    const bool  crystalOk = scene::loadCrystalDatabase(&crystalError);
    if (!crystalOk)
        std::cerr << "[error] failed to load crystal database: " << crystalError << "\n";

    // ---------- 跃迁参考波长（第 26 天）----------
    // 纯数据层：非类氢元素的跃迁波长靠这份表；类氢体系（H / He+ / Li2+）
    // 走 Rydberg 现算，不依赖它。失败只表示那些元素没有可点的跃迁。
    std::string transitionError;
    if (!scene::loadTransitionDatabase(&transitionError))
        std::cerr << "[error] failed to load transition database: " << transitionError << "\n";

    // ---------- --dump-cache-stats（第 37 天）----------
    // 纯数据层自检：同一个引擎连续 100 次遍历 118 元素，首遍 118 次 miss，
    // 之后全部命中；指针必须始终指向固定数组里的同一个 optional（不扩容）。
    if (dumpCacheStats)
    {
        opt.exitNow = true;
        if (!dbOk) { opt.exitCode = -1; return opt; }

        chemistry::ElectronConfigEngine engine(g_elements);
        const long long elementCount = static_cast<long long>(g_elements.elements().size());
        std::vector<const chemistry::ElectronConfigResult*> firstPtrs(119, nullptr);
        bool pointersStable = true;
        bool allValid = true;

        const auto t0 = std::chrono::steady_clock::now();
        for (int pass = 0; pass < 100; ++pass)
        {
            for (const chemistry::ElementMeta& e : g_elements.elements())
            {
                const chemistry::ElectronConfigResult* p = engine.getCachedByZ(e.Z);
                if (p == nullptr || !p->valid || p->charge != 0 || p->meta.Z != e.Z)
                {
                    allValid = false;
                    continue;
                }
                if (e.Z >= 1 && e.Z < 119)
                {
                    if (firstPtrs[static_cast<std::size_t>(e.Z)] == nullptr)
                        firstPtrs[static_cast<std::size_t>(e.Z)] = p;
                    else if (firstPtrs[static_cast<std::size_t>(e.Z)] != p)
                        pointersStable = false;
                }
            }
        }
        const auto t1 = std::chrono::steady_clock::now();
        const double totalMs = std::chrono::duration<double, std::milli>(t1 - t0).count();
        const chemistry::ElectronConfigCacheStats stats = engine.cacheStats();
        const long long lookups = 100 * elementCount;
        const long long expectedHits = lookups - elementCount;   // 首遍全 miss，其余命中

        std::cout << "cache stats: charge=0 neutral results in 119 preallocated slots\n";
        std::cout << "  100 passes x " << elementCount << " elements = " << lookups << " lookups\n";
        std::cout << "    hits    : " << stats.hits << "\n";
        std::cout << "    misses  : " << stats.misses << "\n";
        std::cout << "    pointers: " << (pointersStable ? "stable" : "CHANGED") << "\n";
        std::cout << "    results : " << (allValid ? "all valid" : "INVALID") << "\n";
        std::cout << "    lookup  : " << std::fixed << std::setprecision(3) << totalMs
                  << " ms total, "
                  << (elementCount > 0 ? totalMs / 100.0 : 0.0)
                  << " ms per pass\n";

        const bool ok = pointersStable && allValid && stats.misses == elementCount &&
                        stats.hits == expectedHits;
        opt.exitCode = ok ? 0 : -1;
        return opt;
    }

    // ---------- --dump ----------
    if (!dumpSymbol.empty())
    {
        opt.exitNow = true;
        if (!dbOk) { opt.exitCode = -1; return opt; }

        const chemistry::ElementMeta* element = scene::findElementLoose(dumpSymbol);
        if (element == nullptr)
        {
            printUnknownElement(dumpSymbol);
            opt.exitCode = -1;
            return opt;
        }

        std::cout << describeElement(*element, g_elements);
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

        const chemistry::ElementMeta* element = scene::findElementLoose(dumpLevelsSymbol);
        if (element == nullptr)
        {
            printUnknownElement(dumpLevelsSymbol);
            opt.exitCode = -1;
            return opt;
        }

        ui::printEnergyDiagramAscii(g_elements, element->Z, 0);
        for (const chemistry::IonInfo& ion : element->commonIons)
            ui::printEnergyDiagramAscii(g_elements, element->Z, ion.charge);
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
            std::cerr << "[error] charge must be an integer, e.g. --dump-shells Fe 2 / --dump-shells O -2\n";
            opt.exitCode = -1;
            return opt;
        }

        const chemistry::ElementMeta* element = scene::findElementLoose(dumpShellsSymbol);
        if (element == nullptr)
        {
            printUnknownElement(dumpShellsSymbol);
            opt.exitCode = -1;
            return opt;
        }

        // 电荷不能剥到「负电子」，也不能超过 D22 定的阴离子上限
        const int charge = dumpShellsCharge;
        if (charge > element->Z || charge < app::MIN_CHARGE)
        {
            std::cerr << "[error] charge " << charge << " for " << element->symbol
                      << " is out of range [" << app::MIN_CHARGE << ", "
                      << element->Z << "]\n";
            opt.exitCode = -1;
            return opt;
        }

        const chemistry::ElectronConfigEngine engine(g_elements);
        const chemistry::ElectronConfigResult probe = engine.computeByZ(element->Z, charge);
        if (!probe.valid)
        {
            std::cerr << "[error] " << probe.error << "\n";
            opt.exitCode = -1;
            return opt;
        }
        std::cout << describeShells(*element, engine, charge);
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
            std::cerr << "[error] charge must be an integer, e.g. --dump-atom3d Fe 2 / --dump-atom3d O -2\n";
            opt.exitCode = -1;
            return opt;
        }

        const chemistry::ElementMeta* element = scene::findElementLoose(dumpAtomSymbol);
        if (element == nullptr)
        {
            printUnknownElement(dumpAtomSymbol);
            opt.exitCode = -1;
            return opt;
        }

        if (dumpAtomCharge > element->Z || dumpAtomCharge < app::MIN_CHARGE)
        {
            std::cerr << "[error] charge " << dumpAtomCharge << " for " << element->symbol
                      << " is out of range [" << app::MIN_CHARGE << ", "
                      << element->Z << "]\n";
            opt.exitCode = -1;
            return opt;
        }

        {
            const chemistry::ElectronConfigResult probe =
                chemistry::ElectronConfigEngine(g_elements).computeByZ(element->Z, dumpAtomCharge);
            if (!probe.valid)
            {
                std::cerr << "[error] " << probe.error << "\n";
                opt.exitCode = -1;
                return opt;
            }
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
            std::cerr << "[error] repeat must be an integer, e.g. --dump-crystal nacl 2\n";
            opt.exitCode = -1;
            return opt;
        }

        const data::Crystal* crystal = g_crystals.find(dumpCrystalName);
        if (crystal == nullptr)
        {
            std::cerr << "[error] no such crystal: " << dumpCrystalName << "\n";
            std::cerr << "       available: ";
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
            std::cerr << "[error] repeat must be 1..3 (got " << repeat
                      << "); 3x3x3 = 216 spheres, anything larger waits for the day 28 crystal library\n";
            opt.exitCode = -1;
            return opt;
        }

        // 元素符号是否存在要在建场景之前查：数据文件里写错一个符号，
        // 报错必须指到 sites[k]，而不是画面上少一颗球。
        std::string speciesError;
        if (!scene::validateCrystalSpecies(*crystal, g_elements, &speciesError))
        {
            std::cerr << "[error] " << crystal->name << ": " << speciesError << "\n";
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

    // ---------- --dump-transition ----------
    // 第 26 天：跃迁示意。不带 from/to 时打印「HOMO -> 前 3 个空亚层」；
    // 带 from/to（如 H 0 2p 3s）时单查一条。纯数据层，不需要窗口。
    if (!dumpTransitionSymbol.empty())
    {
        opt.exitNow = true;
        if (!dbOk) { opt.exitCode = -1; return opt; }

        if (dumpTransitionBadCharge)
        {
            std::cerr << "[error] charge must be an integer, e.g. --dump-transition Fe 2\n";
            opt.exitCode = -1;
            return opt;
        }

        const chemistry::ElementMeta* element = scene::findElementLoose(dumpTransitionSymbol);
        if (element == nullptr)
        {
            printUnknownElement(dumpTransitionSymbol);
            opt.exitCode = -1;
            return opt;
        }

        if (dumpTransitionCharge > element->Z ||
            dumpTransitionCharge < app::MIN_CHARGE)
        {
            std::cerr << "[error] charge " << dumpTransitionCharge << " for " << element->symbol
                      << " is out of range [" << app::MIN_CHARGE << ", "
                      << element->Z << "]\n";
            opt.exitCode = -1;
            return opt;
        }

        const chemistry::ElectronConfigResult ion =
            chemistry::ElectronConfigEngine(g_elements).computeByZ(element->Z, dumpTransitionCharge);
        if (!ion.valid)
        {
            std::cerr << "[error] " << ion.error << "\n";
            opt.exitCode = -1;
            return opt;
        }
        const bool hydrogenLike = chemistry::isHydrogenLike(*element, dumpTransitionCharge);

        // 显式给了 from / to：必须成对，且都是合法亚层名（如 2p / 3s）
        if (!dumpTransitionFrom.empty() || !dumpTransitionTo.empty())
        {
            chemistry::Subshell from, to;
            if (dumpTransitionTo.empty() ||
                !chemistry::parseSubshell(dumpTransitionFrom, &from) ||
                !chemistry::parseSubshell(dumpTransitionTo, &to))
            {
                std::cerr << "[error] expected an optional integer charge and/or two subshell names\n"
                          << "       e.g. --dump-transition H 0 2p 3s   (or just: --dump-transition H)\n"
                          << "       got: '" << dumpTransitionFrom << "' '"
                          << dumpTransitionTo << "'\n"
                          << "       a subshell is n (1..7) + s/p/d/f with l < n; "
                             "1p and 2d do not exist\n";
                opt.exitCode = -1;
                return opt;
            }

            std::cout << chemistry::ionLabel(element->symbol, dumpTransitionCharge) << "  (" << element->nameEn << ")"
                      << (hydrogenLike ? "   hydrogen-like: Rydberg formula"
                                       : "   reference wavelengths from transitions.json")
                      << "\n";
            printTransitionLine(*element, dumpTransitionCharge, from, to, g_transitions);
            opt.exitCode = 0;
            return opt;
        }

        std::cout << chemistry::ionLabel(element->symbol, dumpTransitionCharge) << "  (" << element->nameEn << ")   "
                  << (hydrogenLike ? "hydrogen-like: Rydberg formula"
                                   : "reference wavelengths from transitions.json")
                  << "\n";

        chemistry::Subshell homo;
        if (!chemistry::highestOccupied(ion, &homo))
        {
            std::cout << "  no occupied subshell (0 electrons); nothing to excite\n";
            opt.exitCode = 0;
            return opt;
        }

        const std::vector<chemistry::Subshell> targets = chemistry::excitationTargets(ion, 3);
        for (const chemistry::Subshell& t : targets)
            printTransitionLine(*element, dumpTransitionCharge, homo, t, g_transitions);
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

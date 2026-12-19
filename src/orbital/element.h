// src/orbital/element.h
// Atomotheca 数据层：亚层 / 离子 / 元素 / 元素数据库 的声明。
//
// 分层铁律（AGENTS.md「代码风格」与「架构铁律」）：
//   本文件与 element.cpp 都【不允许】include <glad/glad.h>、<GLFW/glfw3.h>。
//   数据层不碰任何 OpenGL 状态，换渲染后端时这个文件一行都不用改。
//
// 头文件只放声明，实现全部在 element.cpp（铁律 1）。

#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace orbital
{

// ============================================================
//  亚层（subshell）
//  一个亚层用三个量子数就能唯一确定：n、l、电子数。
// ============================================================
struct Subshell
{
    int n         = 1;   // 主量子数：第几电子层，1..7
    int l         = 0;   // 角量子数：0=s  1=p  2=d  3=f
    int electrons = 0;   // 该亚层上住了几个电子
};

// 一个亚层最多装几个电子：2 × (2l + 1)
//   s: 2×(1)=2   p: 2×(3)=6   d: 2×(5)=10   f: 2×(7)=14
int subshellCapacity(int l);

// 0→'s' 1→'p' 2→'d' 3→'f'；超出范围返回 '?'
char subshellLetter(int l);

// 亚层的显示名，例如 n=3、l=2 → "3d"
std::string subshellName(const Subshell& s);

// 第 26 天：subshellName 的反向解析（"2p" → {2,1}）， electrons 置 0。
// 只接受 n + 单个 s/p/d/f 字母，且要求 l < n（1p / 2d 不存在的组合一律返回 false）。
bool parseSubshell(const std::string& text, Subshell* out);

// 该亚层是否"住满"
bool isFull(const Subshell& s);

// ------------------------------------------------------------
//  两种排序，别搞混
// ------------------------------------------------------------
// 书写顺序（Aufbau 填充完之后教科书上的写法）：先按 n，再按 l
//   1s 2s 2p 3s 3p 3d 4s   ← 注意 3d 写在 4s 前面
// 能级顺序（真实的能量高低，Madelung 规则 n+l 小者先填）：
//   1s 2s 2p 3s 3p 4s 3d   ← 注意 4s 能量比 3d 低，所以先填满
// 第 17 天画能级图要用能级顺序，第 16 天显示排布式要用书写顺序。
std::vector<Subshell> sortByShell(std::vector<Subshell> subshells);
std::vector<Subshell> sortByEnergy(std::vector<Subshell> subshells);

// 把亚层列表渲染成排布式，跳过电子数为 0 的亚层：
//   {1s2, 2s2, 2p4} → "1s2 2s2 2p4"
// 纯 ASCII，不含上下标：ImGui 默认字体没有 ¹²³ 这些字形。
// 内部会先按书写顺序排一遍，所以传进来的顺序无所谓。
std::string formatConfig(const std::vector<Subshell>& subshells);

// 同上，但【保持传入顺序】不做排序。
// 传给 sortByEnergy() 的结果，就能得到按能量高低的填充次序（4s 在 3d 之前）。
std::string formatConfigOrdered(const std::vector<Subshell>& subshells);

// 电子总数
int countElectrons(const std::vector<Subshell>& subshells);

// ------------------------------------------------------------
//  按「电子层」聚合（第 23 天）
// ------------------------------------------------------------
// 索引 0 对应 n=1，值是该层的电子总数（不是 2n²，而是亚层求和）：
//   Fe   1s2 2s2 2p6 3s2 3p6 3d6 4s2  → {2, 8, 14, 2}
//   Fe2+ 1s2 2s2 2p6 3s2 3p6 3d6      → {2, 8, 14, 0}
//
// 为什么必须是一个函数：4s 在【填充顺序】上排在 3d 之后，但聚合到「第几层」时
// 它属于第 4 层。2D 玻尔视图（第 23 天）和 3D 电子壳层（第 24 天）如果各算一遍 ——
// 一处按 subshells 求和、一处用 2n² 或按填充次序数 —— 结果必然对不上，
// 而且这种不一致只有肉眼比对两张图才能发现。
std::array<int, 8> electronsByShell(const std::vector<Subshell>& subshells);

// 有电子的最高层号 = 要画几个壳层：Fe → 4，Fe2+ → 3，空排布 → 0。
int highestShell(const std::array<int, 8>& shells);

// 壳层的紧凑写法，跳过尾部空层：{2,8,14,2} → "2 8 14 2"。
std::string formatShells(const std::array<int, 8>& shells);

// Madelung 填充顺序，低能量在前：1s 2s 2p 3s 3p 4s 3d 4p 5s ...
//   (n, l) 对，n 最大到 7。
// 为什么公开：第 17 天画能级图时要回答「填完这一层，下一个填哪里」，
// 而能量顺序不能靠 sortByEnergy 推出来 —— 它只能排已有亚层，
// 排不出「还不存在但存在能量位次」的空层（比如 Ca 的 3d）。
std::vector<std::pair<int, int>> energySequence();

// ============================================================
//  离子
// ============================================================
// 离子的显示名：("Fe", +2) → "Fe2+"；("H", +1) → "H+"（电荷绝对值是 1 时不写数字）。
// 独立成自由函数是因为「只有符号和电荷、还没有亚层」的场合也要拼名字 ——
// 比如校验 JSON 里的电价时，此刻 makeIon() 还没算出排布。
// 声明必须放在 Ion 之前：Ion::label() 在类内直接转调它。
std::string ionLabel(const std::string& symbol, int charge);

struct Ion
{
    int charge = 0;                        // +2 = 失去 2 个电子；-2 = 得到 2 个
    std::vector<Subshell> subshells;       // 按书写顺序排好

    int         electronCount() const { return countElectrons(subshells); }
    std::string configString()  const { return formatConfig(subshells); }
    std::string label(const std::string& symbol) const { return ionLabel(symbol, charge); }
};

// ============================================================
//  常见离子（数据记录）
// ============================================================
// 一条记录 = 「这个元素会形成哪个价态的简单离子、它多大、中文叫什么」。
// 半径用 double 而不是 int：Shannon 表里 Al3+ 53.5、Fe3+ 64.5 这类半数真实存在，
// 用 int 就得在 64 和 65 之间选一个，而任何选择都是编造。
struct IonInfo
{
    int         charge   = 0;      // 电价：+2 = 失 2 个电子，-1 = 得 1 个
    double      radiusPm = 0.0;    // Shannon 1976 六配位高自旋半径（pm）；0 = 该价态无可靠值
    std::string nameZh;            // 中文名，如「亚铁离子」；UI 暂无中文字体，数据先存着
};

// ============================================================
//  元素
// ============================================================
struct Element
{
    std::string symbol;        // 元素符号，如 "Fe"
    std::string name;          // 英文名，如 "Iron"
    std::string nameZh;        // 中文名，如 "铁"（数据层先存着，UI 暂无中文字体）
    int    atomicNumber = 0;   // 原子序数 Z = 质子数 = 中性原子电子数
    int    neutronCount = 0;   // 最常见同位素的中子数（= 质量数 − Z），不是按原子量四舍五入
    double atomicMass   = 0.0; // 相对原子质量
    int    period       = 0;   // 周期（第几行）
    int    group        = 0;   // 族（第几列），1..18
    std::string category;      // "nonmetal" / "noble-gas" / ...
    std::string block;         // "s" / "p" / "d" / "f"：由最后被填充的亚层决定
    std::array<float, 3> cpkColor {{ 1.0f, 1.0f, 1.0f }};

    std::vector<Subshell> subshells;         // 中性原子，书写顺序
    std::vector<IonInfo>  commonIons;        // 常见离子，如 Fe → {Fe2+ 78pm, Fe3+ 64.5pm}

    int         electronCount() const { return countElectrons(subshells); }
    std::string configString()  const { return formatConfig(subshells); }

    // 质量数 A = 质子数 + 中子数。3D 原子核的球数直接用它（D24）。
    int massNumber() const { return atomicNumber + neutronCount; }

    // 能级顺序的副本，第 17 天画能级图用
    std::vector<Subshell> energyOrderedSubshells() const { return sortByEnergy(subshells); }

    // 按电荷推算离子排布。
    //   阳离子：从 n 最大的亚层开始剥电子，n 相同则先剥 l 大的
    //           （Fe: 3d6 4s2 失 3 个 → 先失 4s2，再失 3d 的 1 个 → 3d5）
    //   阴离子：按能级顺序找最后一个没住满的亚层，往里塞
    //           （O: 2p4 得 2 个 → 2p6）
    // 电荷为 0 时返回中性排布。
    Ion makeIon(int charge) const;
};

// ============================================================
//  元素数据库
// ============================================================
class ElementDatabase
{
public:
    // 从 JSON 文件加载。成功返回 true；失败返回 false 并把原因写进 *error。
    // 失败时数据库保持为空，不会留下半份数据。
    bool loadFromFile(const std::string& path, std::string* error);

    void clear();

    // 按符号查（区分大小写，数据文件里就是标准写法）
    const Element* find(const std::string& symbol) const;

    // 按原子序数查
    const Element* findByZ(int atomicNumber) const;

    const std::vector<Element>& elements() const { return elements_; }
    std::size_t                 size()     const { return elements_.size(); }
    bool                        empty()    const { return elements_.empty(); }

private:
    std::vector<Element> elements_;
};

// 生成一份适合打印到控制台的元素报告（--dump 用）。
std::string describe(const Element& e);

// 单个「核 + 壳层」的文本报告（--dump-shells 用）。
//
// 存在的理由和第 17 天给能级图配 ASCII 版一样：2D 玻尔视图在开发环境里画不出来
// （没有 GL 上下文），但「Fe 是 2、8、14、2 四层」这件事是纯数据，
// 用终端输出就能逐字核对，而且 3D 壳层（第 24 天）要显示的是同一份数。
std::string describeShells(const Element& e, int charge);

// ============================================================
//  第 26 天：电子跃迁（示意，不是光谱计算）
// ============================================================
// 一条跃迁记录 = 「电子从 from 亚层跳到 to 亚层时吸收/放出的光子波长」。
//
// 两条来源，只有这两条：
//   1. 类氢体系（净电子数 == 1：H、He+、Li2+ …）用 Rydberg 公式现算 ——
//      只有一个电子时能量只依赖 n 与核电荷 Z，没有电子间排斥要拟合；
//   2. 其他元素查 assets/data/transitions.json —— 每条都写明 note，
//      数据里只收能对上已知谱线的少数示例，不做选择定则、不做多电子耦合。
struct Transition
{
    int         z            = 0;
    int         fromN        = 0;
    int         fromL        = 0;
    int         toN          = 0;
    int         toL          = 0;
    double      wavelengthNm = 0.0;
    std::string note;                // 例：Na D lines 589.0/589.6 nm (schematic)
};

class TransitionDatabase
{
public:
    // 解析 transitions.json。失败不改动已有内容，原因写进 *error（定位到 transitions[k]）。
    bool loadFromFile(const std::string& path, std::string* error);
    void clear();

    // 精确匹配 (z, from, to)，方向必须一致（低能 → 高能）。找不到返回 nullptr。
    const Transition* find(int z, int fromN, int fromL, int toN, int toL) const;

    const std::vector<Transition>& all() const { return list_; }
    std::size_t                    size() const { return list_.size(); }
    bool                           empty() const { return list_.empty(); }

private:
    std::vector<Transition> list_;
};

// 类氢体系：净电子数恰好是 1。H（Z=1, 0 价）、He+（Z=2, +1）、Li2+（Z=3, +2）都算。
bool isHydrogenLike(const Element& e, int charge);

// E_n = -13.6 eV * Z^2 / n^2；dE = E_to - E_from；lambda(nm) = hc / dE。
// 只在 1 <= nFrom < nTo 时有效，否则返回 0。
//   H 的 2p -> 3s：13.6 * (1/4 - 1/9) = 1.8889 eV -> 656.4 nm（H-alpha）。
double hydrogenWavelengthNm(int z, int nFrom, int nTo);

// 统一入口：类氢走 Rydberg，其余查表。返回 0 表示「没有参考波长」。
// from 必须比 to 能量低（吸收方向）；发射用同一条记录，方向只体现在箭头上。
double transitionWavelengthNm(const Element& e, int charge,
                              int fromN, int fromL, int toN, int toL,
                              const TransitionDatabase& db);

// 波长 → 可见光光谱色（380..780 nm）；超出范围返回白色 (1,1,1)，
// 由调用方标注「非可见」。656 nm 必须落在红色区间。
std::array<float, 3> wavelengthToRgb(double nm);
bool        isVisibleWavelength(double nm);
const char* wavelengthBandName(double nm);   // "red" / "ultraviolet" / "infrared" / "n/a"

// 能级图上「现在能点来激发的目标亚层」：
//   最高占据亚层（HOMO）之上，按 Madelung 填充顺序取前 count 个还没有电子的亚层。
//   「没有电子」包括两种情况：亚层行根本不存在，或者行在但 0 个电子（如 Na+ 的 3s）。
// 能级图的虚拟目标行与 --dump-transition 的默认表都走这一个函数，避免两处各排一份。
// 没有电子（如 H+）时返回空。
std::vector<Subshell> excitationTargets(const Ion& ion, int count = 3);

// 最高占据亚层（有电子的亚层里能量最高的那个，按 sortByEnergy 比较）。
// 返回 false 表示一个电子都没有。
bool highestOccupied(const Ion& ion, Subshell* out);

} // namespace orbital

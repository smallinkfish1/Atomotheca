// src/data/crystal.h
// 第 25 天：离子晶体的纯数据模型（分数坐标 + 晶格矢量 + 周期近邻）。
//
// 这一层只做数学：把「晶胞里有几个离子、各自在分数坐标的哪里」
// 翻译成「实际距离是多少、最近邻是谁、球摆在哪个笛卡尔位置」。
// 不碰 GL、不碰 ImGui，【也不 include glm】—— 第 24 天给 data/ 定的规矩。
//
// 为什么不用 glm::vec3：
//   粒子格点（D24 的 nucleus_layout）与晶体位点都是「三个 double」，
//   借 glm 只会让数据层多一个外部依赖，而这里一个矩阵运算都用不到。
//   代价是 scene/ 里要把 Vec3d 转成 glm::vec3 —— 那是一次逐分量赋值，
//   比让 data/ 反向依赖图形库便宜得多。
//
// 为什么这一层值得独立存在：
//   1. `--dump-crystal` 要打印「Na-Cl 最近距离 282 pm、配位数 6」，
//      这两个数必须由同一个函数算，画面和终端才对得上；
//   2. 第 28–33 天要加五種晶胞（CsCl / 金刚石 / 石墨 / 干冰），
//      换的是 JSON，不是代码 —— 前提是这里的抽象足够通用。

#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace data
{

// 三维坐标（pm）。只能做这几件晶体学里真正需要的事。
struct Vec3d
{
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};

Vec3d  operator+(const Vec3d& a, const Vec3d& b);
Vec3d  operator-(const Vec3d& a, const Vec3d& b);
Vec3d  operator*(const Vec3d& v, double k);
double dot(const Vec3d& a, const Vec3d& b);
double length(const Vec3d& v);

// 一个离子位点。
//   frac 是分数坐标：真实位置 = frac.x·a + frac.y·b + frac.z·c
//   用分数坐标而不是 pm，是因为「面心 (0.5,0.5,0)」这种说法与晶胞大小无关，
//   换个晶胞参数（NaCl 564 pm、KCl 629 pm）时数据文件不用改。
struct CrystalSite
{
    std::string element;        // 元素符号，如 "Na"
    Vec3d       frac;           // 三个分量都必须在 [0, 1]
    int         charge = 0;     // 离子电荷，如 +1 / -1
};

struct Crystal
{
    std::string name;           // 命令行/文件名用的短名，如 "nacl"
    std::string nameZh;         // 中文名，如「氯化钠」（UI 暂无中文字体，数据先存着）
    std::string structure;      // 结构类型，如 "rock-salt"，纯显示用

    // 晶格矢量（pm）。第 25 天的最小版只接受三个互相垂直的轴；
    // 斜方/六方要等第 28 天补角度字段（那时 a/b/c 的长度 + α/β/γ 才构成完整晶格）。
    Vec3d a { 1.0, 0.0, 0.0 };
    Vec3d b { 0.0, 1.0, 0.0 };
    Vec3d c { 0.0, 0.0, 1.0 };

    std::vector<CrystalSite> sites;   // 一个晶胞里的位点
    int repeat = 1;                   // 默认复制次数（1 = 只画一个胞）
};

// 分数坐标 → 笛卡尔坐标（pm）。
Vec3d cartesian(const Crystal& crystal, const Vec3d& frac);

// 带整数平移的笛卡尔坐标：frac + (ia, ib, ic)。
// 周期边界下的近邻统计要用它 —— 只看胞内的 8 个位点会得出「Na 只有 3 个 Cl 邻居」，
// 而真实晶体里是 6 个：另外 3 个在相邻胞里。
Vec3d cartesianShifted(const Crystal& crystal, const Vec3d& frac,
                       int ia, int ib, int ic);

// 把 repeat³ 个晶胞展开成位点列表（分数坐标因此可能 ≥ 1）。
// 顺序固定：先 host 位点，再 (ia, ib, ic) 字典序 —— 输出可逐字比对。
std::vector<CrystalSite> replicate(const Crystal& crystal, int repeat);

// 一个近邻壳层里「某种离子有几个」。
// 带电荷而不只是元素符号：同一壳层上可能混着两种离子（CsCl 的次近邻），
// 而报告里要写的是 "Cs+" 这种带价态的名字 —— 让 data 层给出电荷，
// 拼字符串的事留给 scene，免得数据层开始懂「+2 要写成 2+」这种排版规则。
struct NeighborKind
{
    std::string element;     // 元素符号
    int         charge = 0;  // 该位点的电荷
    int         count  = 0;  // 这个壳层上有几个
};

// 一个近邻壳层：距离相同的一圈离子。
struct NeighborShell
{
    double                    distancePm = 0.0;
    int                       count      = 0;   // = 各 kind 的 count 之和
    std::vector<NeighborKind> kinds;
};

// 以第 siteIndex 个位点为中心，按周期边界统计最近的若干壳层。
//
// 「按周期边界」的意思是：把 ±a、±b、±c 三个方向的相邻胞也算进来，
// 所以 NaCl 的 Na⁺ 会得到 6 个 282 pm 的 Cl⁻（而不是胞内可见的 3 个）。
// tolerancePm 用来把「同一壳层」的距离合并成一个（浮点误差下不会恰好相等）。
std::vector<NeighborShell> neighborShells(const Crystal& crystal,
                                          std::size_t siteIndex,
                                          int maxShells,
                                          double tolerancePm = 0.5);

// 三个轴是否两两垂直（最小版 loader 的唯一几何限制）。
// relTolerance 是相对量：|a·b| / (|a||b|) 的上限，与晶胞多大无关。
bool isOrthogonal(const Crystal& crystal, double relTolerance = 1e-3);

} // namespace data

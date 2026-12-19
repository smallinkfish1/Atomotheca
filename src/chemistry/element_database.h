// src/chemistry/element_database.h
// 第 28 天：Atomotheca 新化学引擎的数据层（schema v2）声明。
//
// 分层铁律：
//   本文件与 element_database.cpp 都【不】include <glad/glad.h>、<GLFW/glfw3.h>、
//   ImGui 或 glm。chemistry/ 是纯化学规则层，桌面 / 无窗口测试共用同一份代码。
//
// schema v2 的变化（详见 devlog/generalplan.md）：
//   - 元素数据不再存电子排布（subshells）与分类（category），改由规则引擎推导；
//   - 新增电负性 / 共价半径 / 范德华半径（可为 null）与常见氧化态；
//   - 保留既有字段：atomic_mass / neutron_count / cpk_color / common_ions；
//   - 例外（Cr 3d5 4s1 这类）集中在顶层 exceptions，按 (n, l) 打补丁。

#pragma once

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace chemistry
{

// 常见离子记录（D22 能力保留）：Shannon 六配位半径 + 中文名。
struct IonInfo
{
    int         charge   = 0;      // +2 = 阳离子（失 2 电子）；-2 = 阴离子（得 2 电子）
    double      radiusPm = 0.0;    // Shannon 1976 CN=6 高自旋半径（pm）；0 = 该价态无可靠值
    std::string nameZh;            // 中文名，如「亚铁离子」；只进数据 / 文档，不进 UI
};

// 元素静态属性（schema v2 的内存形态）。
struct ElementMeta
{
    int         Z      = 0;        // 原子序数 = 质子数，1..118
    std::string symbol;            // "Fe"
    std::string nameEn;            // "Iron"
    std::string nameCn;            // "铁"
    int         period = 0;        // 1..7
    int         group  = 0;        // 1..18；f 区按约定填 3（占位，布局不能按 group 查 f 区）
    char        block  = 's';      // 's' | 'p' | 'd' | 'f'

    // 可缺失的数值：JSON 里写 null 解析成 nullopt（缺失 ≠ 0）。
    std::optional<float> electronegativity;  // Pauling 标度
    std::optional<float> covalentRadius;     // Å（Cordero 2008）
    std::optional<float> vdwRadius;          // Å（Bondi 1964 / Alvarez 2013）
    std::vector<int>     commonOxidationStates;  // 升序、去重；可为空

    // ---- 保留的既有字段（D7）----
    double               atomicMass   = 0.0;
    int                  neutronCount = 0;   // 最常见同位素中子数；3D 原子核用
    std::array<float, 3> cpkColor {{ 1.f, 1.f, 1.f }};
    std::vector<IonInfo> commonIons;         // 可空；NaCl 晶体 / 离子半径用

    // 质量数 A = 质子数 + 中子数（3D 原子核按它布置核子）。
    int massNumber() const { return Z + neutronCount; }
};

// 一个亚层（由引擎生成，不再从 JSON 读取）。
// rank = 在 Madelung 填充顺序里的位置（0 起，4s 的 rank 小于 3d）。
struct Subshell
{
    int n    = 0;
    int l    = 0;   // 0=s 1=p 2=d 3=f
    int rank = 0;

    int capacity() const { return 2 * (2 * l + 1); }
};

// 例外补丁：在 Aufbau 填充结果上按 (n, l) 覆盖电子数（不是整体替换）。
// 单独成结构体而不是复用 Subshell：Subshell 的契约里没有电子数字段。
struct ExceptionPatch
{
    int         n         = 0;
    int         l         = 0;
    int         electrons = 0;
    std::string note;      // 可选说明（例如 Lr 排布争议）
};

class ElementDatabase
{
public:
    // 从 schema v2 的 JSON 文件加载并逐字段校验。
    // 成功返回 true 并整体替换已有内容；失败返回 false，原因写进 *error，
    // 报错定位到 elements[i].字段名 或 exceptions[Z][k].字段名，数据库保持原样。
    bool loadFromFile(const std::string& path, std::string* error = nullptr);

    // 按原子序数查；查不到返回 nullptr。
    const ElementMeta* findByZ(int z) const;

    // 按符号查，大小写不敏感（"fe" / "FE" / "Fe" 都能找到）；查不到返回 nullptr。
    const ElementMeta* findBySymbol(const std::string& sym) const;

    // 命令行 / UI 输入解析："O" / "o" / "8" -> 8；失败返回 0。
    int parseInput(const std::string& symbolOrZ) const;

    // 该 Z 的例外补丁列表；没有覆盖时返回空 vector。
    const std::vector<ExceptionPatch>& exceptionsFor(int z) const;

    const std::vector<ElementMeta>& elements() const { return elements_; }
    std::size_t                     size()     const { return elements_.size(); }
    bool                            empty()    const { return elements_.empty(); }

    // 由 block / group / period / Z 推导周期表分类（数据里不再存 category）。
    // 返回值与旧 schema 的 category 字符串保持一致，供周期表着色与详情显示。
    std::string categoryOf(const ElementMeta& element) const;

private:
    // 加载后按 Z 升序存放；exceptions_ 以 Z 为下标（0..118，0 空置）。
    std::vector<ElementMeta>                  elements_;
    std::vector<std::vector<ExceptionPatch>>  exceptions_;
};

// 全局当前数据库（供 computeElectronConfig 等便捷入口使用，见 electron_config.h）。
// 生命期由调用方保证（app 里是全局对象 g_elements）。
void                   setActiveDatabase(const ElementDatabase* db);
const ElementDatabase* activeDatabase();

} // namespace chemistry

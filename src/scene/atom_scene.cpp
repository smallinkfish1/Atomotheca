// src/scene/atom_scene.cpp
// 第 24 天：核 + 电子壳层的几何构建。
//
// 三件事按顺序做：
//   1. 算尺寸（核半径、核子球半径、每层壳半径）
//   2. 把核子摆到 data::buildNucleus() 给的格点上
//   3. 把每层电子摆到对应半径的球面上（Fibonacci 分布，无随机数）
//
// 全程没有 GL、没有 ImGui，所以 `--dump-atom3d` 和窗口里画的是同一份数。

#include "scene/atom_scene.h"

#include "data/nucleus_layout.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace scene
{
namespace
{

constexpr float kPi     = 3.14159265f;
constexpr float kGolden = 0.618033988f;   // 1/φ：球面上错开经度的步长

// ---------- 配色 ----------
// 和 2D 玻尔视图（ui/atom_view_2d.cpp 顶部的 kProton / kElectron*）是同一套：
// 质子红、中子灰、内层电子冷蓝、最外层电子暖黄。
// 这里存成 float RGB 而不是 ImU32，因为数据层不认识 ImGui 的像素格式。
const glm::vec3 kNeutronColor   (0.60f, 0.63f, 0.66f);   // #9AA0A6
const glm::vec3 kElectronInner  (0.43f, 0.67f, 0.94f);
const glm::vec3 kElectronOuter  (1.00f, 0.82f, 0.39f);
const glm::vec3 kShellInner     (0.47f, 0.59f, 0.78f);
const glm::vec3 kShellOuter     (0.90f, 0.78f, 0.43f);

// 核的整体大小 = 最外层壳半径 × 这个系数。
// 取 0.075 是为了和 2D 视图的比例对得上（那边 rNuc / rOuter = 0.055 / 0.40 ≈ 0.14，
// 但 3D 里核是球、壳是球面，核看起来比 2D 的圆点大，所以压到一半左右）。
constexpr float kNucleusFactor = 0.075f;

// ∛A 的压缩：真实半径 Fe/H 差 3.8 倍，等比画会让 H 的核小到看不见。
// 压缩到 1.0 ~ 1.6 倍，文档里写明「非等比」。
constexpr float kCompressMax  = 0.60f;
constexpr float kCompressSpan = 1.0f;    // 基准：A = 1 → 1.0 倍；A = 56 → 1.6 倍

// 电子小球的半径 = 核半径 × 这个系数。
// 0.34 是「比核子明显大、又不至于把壳层塞满」的折中：
// 内层壳半径只有 1.7 倍核半径，电子再大就贴在一起了。
constexpr float kElectronFactor = 0.34f;

glm::vec3 brighten(const std::array<float, 3>& cpk, float t)
{
    const glm::vec3 c(cpk[0], cpk[1], cpk[2]);
    return glm::mix(c, glm::vec3(1.0f), t);
}

} // namespace

AtomScene buildAtomScene(const chemistry::ElementMeta& el, int charge,
                         const AtomSceneParams& params)
{
    AtomScene s;

    // ---------- 电子分布 ----------
    // 唯一来源：chemistry 引擎的电荷修正。2D 视图、周期表详情、--dump-shells 走的都是它，
    // 所以「同一个元素在三个地方层数不同」这种 bug 在结构上就不可能。
    const chemistry::ElectronConfigResult ion = chemistry::computeElectronConfig(el.symbol, charge);
    s.shellElectrons = ion.shellElectrons;
    s.shellCount     = chemistry::highestShell(s.shellElectrons);
    s.protons        = el.Z;
    s.neutrons       = el.neutronCount;
    s.electrons      = ion.totalElectrons;

    const float outer = std::max(params.outerRadius, 1e-3f);
    const int   mass  = std::max(el.massNumber(), 1);

    // ---------- 尺寸 ----------
    // 核半径 ∝ ∛A，再乘一个压缩系数（见文件头）。
    const float ratio = std::cbrt(static_cast<float>(mass));
    const float t     = std::clamp((ratio - 1.0f) /
                                   (std::cbrt(56.0f) - 1.0f), 0.0f, 1.0f);
    s.nucleusRadius = outer * kNucleusFactor *
                      (kCompressSpan + kCompressMax * t);

    // 核子球半径：按 A 的 ∛ 缩小 —— 核子里装的球越多，每个就越小，
    // 这样「重元素的核更密」能看出来，而整体大小仍然遵循 ∛A。
    s.nucleonRadius = s.nucleusRadius * 0.78f *
                      std::cbrt(1.0f / static_cast<float>(mass));
    s.nucleonRadius = std::clamp(s.nucleonRadius,
                                 s.nucleusRadius * 0.14f,
                                 s.nucleusRadius * 0.80f);

    // 层半径：从「核外一点」到最外层等距。
    // 起点不能用核半径本身 —— 那样第 1 层会压在核表面上（2D 视图第一版踩过）。
    const float rFirst = s.nucleusRadius * 1.7f;
    const auto shellRadius = [&](int n)
    {
        if (s.shellCount <= 1) return outer;
        const float u = static_cast<float>(n - 1) / static_cast<float>(s.shellCount - 1);
        return rFirst + (outer - rFirst) * u;
    };

    // ---------- 核 ----------
    if (params.includeNucleus && s.protons + s.neutrons > 0)
    {
        const glm::vec3 protonColor = brighten(el.cpkColor, 0.25f);
        const data::NucleusLayout layout =
            data::buildNucleus(s.protons, s.neutrons);

        s.solids.reserve(layout.sites.size());
        for (const data::NucleonSite& site : layout.sites)
        {
            SphereInstance inst;
            inst.centerRadius = glm::vec4(site.x * s.nucleusRadius,
                                          site.y * s.nucleusRadius,
                                          site.z * s.nucleusRadius,
                                          s.nucleonRadius);
            inst.color = site.proton ? protonColor : kNeutronColor;
            s.solids.push_back(inst);
        }
    }

    // ---------- 壳层与电子 ----------
    if (params.includeShells)
    {
        const float electronRadius = s.nucleusRadius * kElectronFactor;

        for (int n = s.shellCount; n >= 1; --n)     // 从外到内：透明批次要按这个顺序画
        {
            const int   count = s.shellElectrons[static_cast<std::size_t>(n)];
            const bool  outerLayer = (n == s.shellCount);
            const float r = shellRadius(n);

            s.shells.push_back({ r,
                                 outerLayer ? kShellOuter : kShellInner,
                                 count });

            if (count <= 0) continue;

            // 电子摆在哪：Fibonacci 球面（黄金角错开经度），
            // 再按层号加一个相位偏移，相邻两层的电子不会连成一条放射线 ——
            // 和 2D 视图「层间错开 0.25 个步长」是同一个考虑。
            const float step = 2.0f * kPi * kGolden;
            const float base = 0.5f * kPi * static_cast<float>((n - 1) % 4);

            for (int i = 0; i < count; ++i)
            {
                // u ∈ (-1, 1) 是球面的纬度，从北极到南极均分
                const float u  = (static_cast<float>(i) + 0.5f) / static_cast<float>(count);
                const float cy = 1.0f - 2.0f * u;
                const float sr = std::sqrt(std::max(0.0f, 1.0f - cy * cy));
                const float a  = step * static_cast<float>(i) + base;

                SphereInstance inst;
                inst.centerRadius = glm::vec4(r * sr * std::cos(a),
                                              r * cy,
                                              r * sr * std::sin(a),
                                              electronRadius);
                inst.color = outerLayer ? kElectronOuter : kElectronInner;
                s.solids.push_back(inst);
            }
        }
    }

    return s;
}

std::string describeAtomScene(const chemistry::ElementMeta& el, int charge,
                              const AtomSceneParams& params)
{
    const AtomScene s = buildAtomScene(el, charge, params);

    std::ostringstream out;
    out << std::fixed << std::setprecision(3);

    // 只印英文名：nameZh 是数据里的中文字段，控制台按纯 ASCII 输出
    out << chemistry::ionLabel(el.symbol, charge)
        << "  (" << el.nameEn << ")\n";

    const int nucleons = s.protons + s.neutrons;
    out << "  nucleus     : " << nucleons << " spheres ("
        << s.protons << " p + " << s.neutrons << " n)   A = "
        << el.massNumber() << "\n";
    out << "  radii       : nucleus " << s.nucleusRadius
        << "   nucleon " << s.nucleonRadius
        << "   (unit = outermost shell)\n";

    out << "  shells      : " << s.shellCount
        << "   [" << chemistry::formatShells(s.shellElectrons) << "]\n";
    for (int n = 1; n <= s.shellCount; ++n)
    {
        const int count = s.shellElectrons[static_cast<std::size_t>(n)];
        const int idx   = s.shellCount - n;   // shells 是从外到内压进去的，反过来数

        out << "    n=" << n << "   " << count << "e";
        if (idx >= 0 && idx < static_cast<int>(s.shells.size()))
            out << "   r " << s.shells[static_cast<std::size_t>(idx)].radius;
        out << "\n";
    }

    // 两个批次的 draw call 数。这是第 24 天「批处理生效」的唯一可核对证据：
    // 核子 + 电子全部塞进同一份实例缓冲 → 1 次；壳层每层两趟（背面 + 正面）。
    out << "  opaque      : " << s.solids.size() << " instances ("
        << nucleons << " nucleons + " << s.electrons << " electrons) -> 1 draw call\n";
    out << "  transparent : " << s.shells.size() << " shells x 2 passes -> "
        << s.shells.size() * 2 << " draw calls\n";
    out << "  note        : Bohr-style schematic, shells are sphere surfaces, not orbits\n";

    return out.str();
}

} // namespace scene

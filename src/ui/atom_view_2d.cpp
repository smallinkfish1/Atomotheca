// src/ui/atom_view_2d.cpp
// 第 23 天：2D 玻尔视图的实现。
//
// 全部用 ImDrawList 画：同心圆 + 圆周上的电子点 + 中心密堆的质子点。
// 不建 VAO、不传 VBO、不开混合 —— 所以「切 2D / 3D 不重建网格」
// 不是靠小心翼翼地维护，而是结构上就没有可重建的东西。
//
// 几何全部由 (side, Z, 每层电子数) 决定，没有随机数：
// 同一个元素每次打开都是同一张图，截图对比才有意义。

#include "ui/atom_view_2d.h"

#include "app/app_state.h"

#include <imgui.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <utility>

namespace ui
{
namespace
{

constexpr float kPi = 3.14159265f;

// ---------- 配色 ----------
// 电子按「是否最外层」分两色：最外层（价电子）用暖色，内层用冷色。
// 这不是装饰 —— 化学上「最外层几个」才是这张图想说的重点。
const ImU32 kNucleusGlow = IM_COL32(120, 34, 34, 90);    // 核背后的柔光
const ImU32 kProton      = IM_COL32(232, 72, 72, 235);
const ImU32 kRingInner   = IM_COL32(120, 150, 200, 105);
const ImU32 kRingOuter   = IM_COL32(230, 200, 110, 130);
const ImU32 kElectronIn  = IM_COL32(110, 170, 240, 235);
const ImU32 kElectronOut = IM_COL32(255, 208, 100, 245);

// 质子点最多摆这么多个；超过就退化成「一个实心圆 + Z 字样」。
// 当前数据到 Kr（Z=36），所以 40 这个上限不会触发 —— 但第 5 周期扩库时
// 会直接接上，不用回来改这个分支。
constexpr int kMaxProtons = 40;

struct NucleusLayout
{
    std::array<ImVec2, kMaxProtons> points {};   // 六方格点坐标，单位是「点距」
    int   count   = 0;
    float spacing = 0.0f;                        // 一个格距对应多少像素
};

// 把 protons 个质子摆进半径 radius 的圆里（六方密堆）。
//
// 做法：先摊开一张六方格点阵、按到中心的距离排序，再取前 protons 个。
// 于是核永远「从中心往外一层层长」，且完全确定（不含随机数）。
// 用固定数组而不是 vector：这个函数每帧都跑，几十个 8 字节的点写在栈上
// 比每帧一次堆分配便宜得多 —— Web 上尤其如此。
NucleusLayout layoutNucleus(int protons, float radius)
{
    NucleusLayout out;
    if (protons <= 0) return out;

    constexpr int kGridSide = 6;                                   // 每边 6 格
    constexpr int kGridN    = (2 * kGridSide + 1) * (2 * kGridSide + 1);

    std::array<std::pair<float, ImVec2>, kGridN> grid {};
    const float h = 0.8660254f;          // sqrt(3)/2，六方格的纵向间距

    int n = 0;
    for (int j = -kGridSide; j <= kGridSide; ++j)
    {
        for (int i = -kGridSide; i <= kGridSide; ++i)
        {
            const float x = static_cast<float>(i) + 0.5f * static_cast<float>(j);
            const float y = static_cast<float>(j) * h;
            grid[static_cast<std::size_t>(n++)] =
                { std::sqrt(x * x + y * y), ImVec2(x, y) };
        }
    }

    // 排序键带 (y, x) 兜底：纯按距离排时等距点之间的顺序由实现决定，
    // 换编译器/标准库就可能换顺序，核的朝向跟着变 —— 截图对比时就说不清了。
    std::sort(grid.begin(), grid.begin() + n,
              [](const std::pair<float, ImVec2>& a, const std::pair<float, ImVec2>& b)
              {
                  if (a.first != b.first) return a.first < b.first;
                  if (a.second.y != b.second.y) return a.second.y < b.second.y;
                  return a.second.x < b.second.x;
              });

    const int take = std::min(protons, kMaxProtons);
    if (take > n) return out;            // 理论上不会发生，防越界

    // 让最外那个格点落在 radius 的 86% 处：点本身还有半径，留 14% 的边。
    // 距离 0 的格点（第 1 个）会让分母变 0，所以取 max(1.0)。
    const float outerDist = std::max(1.0f, grid[static_cast<std::size_t>(take - 1)].first);
    out.spacing = radius * 0.86f / outerDist;
    out.count   = take;
    for (int k = 0; k < take; ++k)
        out.points[static_cast<std::size_t>(k)] = grid[static_cast<std::size_t>(k)].second;
    return out;
}

// 在第 k 层圆周上放 count 个电子，返回「点间距」以便算点大小。
void drawShell(ImDrawList* dl, ImVec2 center, float radius, int count,
               float phaseStep, ImU32 ringColor, ImU32 dotColor, float ringThickness)
{
    dl->AddCircle(center, radius, ringColor, 72, ringThickness);
    if (count <= 0) return;

    const float step = 2.0f * kPi / static_cast<float>(count);

    // 从 90° 起画，但整体偏开 0.5~0.75 个步长：
    // 保证正上方那一点【没有】电子，右上角才腾得出来写「这一层几个」。
    const float base = kPi * 0.5f + step * phaseStep;

    // 点直径不超过点间距的 60%，否则相邻电子会粘成一圈实线。
    const float dotR = std::clamp((2.0f * kPi * radius / static_cast<float>(count)) * 0.30f,
                                  1.4f, 4.5f);

    for (int i = 0; i < count; ++i)
    {
        const float a = base + step * static_cast<float>(i);
        const ImVec2 p(center.x + std::cos(a) * radius, center.y - std::sin(a) * radius);
        dl->AddCircleFilled(p, dotR, dotColor, 12);
    }
}

} // namespace

// ============================================================
//  W1-07：共用内容（在给定 rect 内绘制 2D 玻尔视图；不建窗口）
// ============================================================
namespace
{
void drawAtom2DContent(const app::Rect& rect, const chemistry::ElementDatabase& db,
                       app::AtomState& atom, float side)
{
    if (rect.w <= 0.0f || rect.h <= 0.0f) return;
    ImGui::SetCursorScreenPos(ImVec2(rect.x, rect.y));
    ImGui::PushClipRect(ImVec2(rect.x, rect.y), ImVec2(rect.x + rect.w, rect.y + rect.h), true);

    // ---------- 视图切换 ----------
    // 鼠标也能切，不必记 V 键。点 3D 就是「关掉这张图」——
    // 第 24 天之前，3D 侧还没有专属画面，所以这里不做别的。
    int mode = (atom.view == app::ViewMode::Atom2D) ? 0 : 1;
    if (ImGui::RadioButton("2D", &mode, 0)) atom.view = app::ViewMode::Atom2D;
    ImGui::SameLine();
    if (ImGui::RadioButton("3D", &mode, 1)) atom.view = app::ViewMode::Atom3D;
    ImGui::SameLine();
    ImGui::TextDisabled("(V)");

    if (atom.view != app::ViewMode::Atom2D)
    {
        ImGui::PopClipRect();
        return;
    }

    if (db.empty())
    {
        ImGui::TextDisabled("Element database not loaded.");
        ImGui::PopClipRect();
        return;
    }

    const chemistry::ElementMeta* el = db.findByZ(atom.z);
    if (el == nullptr) el = &db.elements().front();   // 数据换过、Z 失效时的兜底

    // ---------- 画布 ----------
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    ImGui::Dummy(ImVec2(side, side));
    ImDrawList* dl = ImGui::GetWindowDrawList();

    // 圆心略偏左：右侧要留一列「这层几个电子」的标签。
    const ImVec2 center(origin.x + side * 0.46f, origin.y + side * 0.50f);

    const float rNuc   = side * 0.055f;
    const float rOuter = side * 0.40f;

    // 壳层电子数：和 3D 壳层（第 24 天）、--dump-shells 共用同一个聚合函数。
    // 第 26 天：正在跃迁（吸收阶段）时，把 1 个电子从 from 层挪到 to 层 ——
    // 屏幕上就是「2D 壳层电子跳层」。基态数组本身不动，只改这份副本。
    // D37：中性取共享引擎缓存指针（零拷贝）；离子现算一份临时结果。
    chemistry::ElectronConfigResult ionValue;
    const chemistry::ElectronConfigResult* ionPtr = nullptr;
    if (atom.charge == 0)
        ionPtr = g_configEngine.getCachedByZ(el->Z);
    else
    {
        ionValue = g_configEngine.computeByZ(el->Z, atom.charge);
        ionPtr   = &ionValue;
    }
    if (ionPtr == nullptr)   // 兜底：数据换过时退回现算
    {
        ionValue = g_configEngine.computeByZ(el->Z, atom.charge);
        ionPtr   = &ionValue;
    }
    const std::array<int, 8> baseShells = ionPtr->shellElectrons;
    const std::array<int, 8> shells =
        app::displayedShells(baseShells, atom.z, atom.charge);
    const int shellCount = chemistry::highestShell(shells);

    // 跃迁进行中：目标层（电子跳上去的那一层）用光子色画电子，
    // 让「跳到哪一层」一眼看得出来。不可见光的光子色是白色。
    const bool  excitedNow = app::excitationOn(atom.z, atom.charge);
    const bool  jumping    = excitedNow &&
                             app::excitationPhase(atom.z, atom.charge) ==
                                 app::TransitionPhase::Absorb;
    const std::array<float, 3> photonRgb =
        chemistry::wavelengthToRgb(excitedNow ? g_excitation.wavelengthNm : 0.0);
    const ImU32 photonCol = IM_COL32(static_cast<int>(photonRgb[0] * 255.0f + 0.5f),
                                     static_cast<int>(photonRgb[1] * 255.0f + 0.5f),
                                     static_cast<int>(photonRgb[2] * 255.0f + 0.5f), 255);

    // 层半径：从「核外一点」到外圈等距分布。
    //
    // 起点不能用 rNuc：那样第 1 层的圆正好压在核边缘上，2 个 1s 电子会骑在质子上，
    // 圆本身也被核的柔光盖掉（第一版就是这个效果，截图上第一层完全看不见）。
    // 课本上常画成 n² 比例（2、8、18…），但那样最外层会被挤到几乎贴边、
    // 电子点密到数不清 —— 这张图要表达的是「第几层、每层几个」，
    // 不是真实半径比例，所以取等距。
    const float rFirst = rNuc * 1.7f;
    const auto shellRadius = [&](int n)
    {
        if (shellCount <= 1) return rOuter;
        const float t = static_cast<float>(n - 1) / static_cast<float>(shellCount - 1);
        return rFirst + (rOuter - rFirst) * t;
    };

    // ---------- 核 ----------
    dl->AddCircleFilled(center, rNuc * 1.18f, kNucleusGlow, 40);

    if (el->Z > kMaxProtons)
    {
        // 退化分支：质子太多，点会糊成一团，改成实心圆 + Z 字样。
        dl->AddCircleFilled(center, rNuc, kProton, 40);
        char zText[16];
        std::snprintf(zText, sizeof(zText), "%d", el->Z);
        const ImVec2 ts = ImGui::CalcTextSize(zText);
        dl->AddText(ImVec2(center.x - ts.x * 0.5f, center.y - ts.y * 0.5f),
                    IM_COL32(255, 245, 245, 255), zText);
    }
    else
    {
        const NucleusLayout nuc = layoutNucleus(el->Z, rNuc);
        const float dotR = std::clamp(nuc.spacing * 0.42f, 0.9f, rNuc * 0.50f);
        for (int k = 0; k < nuc.count; ++k)
        {
            const ImVec2& p = nuc.points[static_cast<std::size_t>(k)];
            dl->AddCircleFilled(ImVec2(center.x + p.x * nuc.spacing,
                                       center.y + p.y * nuc.spacing),
                                dotR, kProton, 10);
        }
    }

    // ---------- 壳层与电子 ----------
    for (int n = 1; n <= shellCount; ++n)
    {
        const int   count  = shells[static_cast<std::size_t>(n)];
        const bool  outer  = (n == shellCount);
        const float radius = shellRadius(n);

        // 第 26 天：跳上去的那个电子（to 层）连圆环一起用光子色高亮
        const bool  lit = jumping && n == g_excitation.toN;
        const ImU32 ringCol = lit ? photonCol : (outer ? kRingOuter : kRingInner);
        const ImU32 dotCol  = lit ? photonCol : (outer ? kElectronOut : kElectronIn);

        // 层间错开 0.25 个步长：相邻两层电子不会连成一条放射线。
        drawShell(dl, center, radius, count,
                  0.5f + 0.25f * static_cast<float>((n - 1) % 4),
                  ringCol, dotCol,
                  lit ? 2.0f : (outer ? 1.6f : 1.0f));

        // 层标签：沿 45° 对角线贴在圆外侧。
        // 不放在「包围盒角上」（cx + r, cy − r）—— 那离圆有 0.41r 的距离，
        // 层数一多看起来就是一列浮在空中的数字，不知道属于哪个圆。
        char label[16];
        std::snprintf(label, sizeof(label), "%d", count);
        const ImVec2 ts = ImGui::CalcTextSize(label);
        const float  diag = 0.7071068f;
        dl->AddText(ImVec2(center.x + (radius + 10.0f) * diag,
                           center.y - (radius + 10.0f) * diag - ts.y * 0.5f),
                    outer ? kRingOuter : IM_COL32(150, 175, 215, 200), label);
    }

    // ---------- 数据行 ----------
    // 这几行和 `--dump-shells` 打印的是同一份数：屏幕上这几个数字若和终端
    // 输出不一致，说明两条路径里有一处没走 electronsByShell()。
    ImGui::TextColored(ImVec4(0.62f, 0.85f, 1.0f, 1.0f), "%s   %d e-",
                       chemistry::ionLabel(el->symbol, atom.charge).c_str(),
                       atom.electronCount());
    ImGui::Text("Z %d   A %d   (%d p + %d n)",
                el->Z, el->massNumber(), el->Z, el->neutronCount);
    ImGui::TextDisabled("shells %s", chemistry::formatShells(shells).c_str());

    // 第 26 天：跃迁提示（和能级图、3D 壳层看的是同一个 g_excitation）
    if (excitedNow)
    {
        ImGui::TextColored(ImVec4(photonRgb[0], photonRgb[1], photonRgb[2], 1.0f),
                           "%s  %s -> %s   %.1f nm   %s%s",
                           app::excitationPhase(atom.z, atom.charge) ==
                                   app::TransitionPhase::Absorb
                               ? "excited"
                               : "falling",
                           chemistry::subshellName(
                               chemistry::Subshell{ g_excitation.fromN, g_excitation.fromL, 0 }).c_str(),
                           chemistry::subshellName(
                               chemistry::Subshell{ g_excitation.toN, g_excitation.toL, 0 }).c_str(),
                           g_excitation.wavelengthNm,
                           chemistry::wavelengthBandName(g_excitation.wavelengthNm),
                           chemistry::isVisibleWavelength(g_excitation.wavelengthNm)
                               ? ""
                               : "  (non-visible)");
    }

    ImGui::Separator();
    // 电荷 0 时不打 "+0"：中性原子没有「正零价」这回事
    if (atom.charge == 0)
        ImGui::TextDisabled("+/- charge (0, neutral)   V toggles");
    else
        ImGui::TextDisabled("+/- charge (%+d)   V toggles", atom.charge);

    // 第 24 天：3D 侧现在有东西可看了，这里直接把入口写出来 ——
    // 否则用户切到 3D 只会看到分子，不知道原子模型藏在 A 键后面。
    ImGui::TextDisabled("A toggles the 3D model (nucleus + shells)");

    ImGui::PopClipRect();
}
} // namespace

// ============================================================
//  W1-07：Schematic2D 编辑器入口
// ============================================================
void drawSchematic2DEditor(const app::Rect& rect, EditorInstanceState& instance,
                           const EditorDrawEnv& env)
{
    (void)instance;   // 无实例私有状态：元素/电荷/视角都在共享 AtomState
    if (rect.w <= 0.0f || rect.h <= 0.0f) return;
    if (!env.elements || !env.atom)
    {
        ImGui::TextDisabled("2D schematic: data unavailable.");
        return;
    }
    // 画布边长按区域矩形适配（legacy 窗口用屏幕公式，保持不变）。
    const float side = std::clamp(std::min(rect.w - 16.0f, rect.h * 0.60f), 110.0f, 330.0f);
    drawAtom2DContent(rect, *env.elements, *env.atom, side);
    if (env.atom->view != app::ViewMode::Atom2D)
        ImGui::TextDisabled("Switch to 2D view (V) to show the schematic.");
}

// ============================================================
//  旧窗口 wrapper（W1 期间仍供 legacy 路径使用；内容与 drawSchematic2DEditor 共用）
// ============================================================
void drawAtomView2D(const chemistry::ElementDatabase& db, app::AtomState& atom)
{
    const ImGuiIO& io = ImGui::GetIO();

    // 画布边长跟着屏幕走：默认 1100×700 下是 280，最小 190（再小就数不清电子）。
    const float side = std::clamp(std::min(io.DisplaySize.x, io.DisplaySize.y) * 0.40f,
                                  190.0f, 330.0f);

    // 首选位置：右下角。周期表默认就在右侧，所以 2D 图正好落在它下方 ——
    // 「上面点元素、下面看壳层」是同一个动作的两个步骤，放在一起才顺手。
    // 只设 FirstUseEver：用户拖到别处之后不要再抢回来。
    const float estW = side + 24.0f;
    const float estH = side + 110.0f;
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x - estW - 12.0f,
                                   io.DisplaySize.y - estH - 12.0f),
                            ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowBgAlpha(0.92f);

    if (!ImGui::Begin("Atom (2D)", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGui::End();
        return;
    }

    const ImVec2 contentPos = ImGui::GetCursorScreenPos();
    const ImVec2 contentAvail = ImGui::GetContentRegionAvail();
    const app::Rect contentRect{contentPos.x, contentPos.y,
                                std::max(0.0f, contentAvail.x), std::max(0.0f, contentAvail.y)};
    drawAtom2DContent(contentRect, db, atom, side);

    ImGui::End();
}

} // namespace ui

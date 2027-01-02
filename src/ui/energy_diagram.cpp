// src/ui/energy_diagram.cpp
// 第 17 天：2D 能级图实现。
// 第 26 天：可点击激发 —— 虚拟目标行、虚线/实线箭头、光子波长与颜色。
// 第 39 天：删掉本文件自己的洪特分配（splitElectrons 与 paired / single），
//           每个方框的 ↑ / ↓ 直接读引擎 SubshellResult::orbitals 的 OrbitalState。
// 第 40 天：f 区 7 个框按同一套布局排开；画布放进可滚动子窗口（BeginChild），
//           切换元素 / 电荷后滚到最高占据亚层附近。
//
// 三件事：把亚层按能量排成一列、在每个亚层里画轨道方框、按引擎给的轨道自旋画箭头。
// 电子排布一律来自 chemistry/ —— 这里不重新算一遍化学，只负责「怎么画」。

#include "ui/energy_diagram.h"

#include "app/app_state.h"

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <utility>

namespace ui
{
namespace
{

// ---------- 尺寸 ----------
constexpr float kRowH     = 30.0f;                    // 一行（一个亚层）的高度
constexpr float kBoxW     = 16.0f;                    // 一个轨道方框
constexpr float kBoxGap   = 4.0f;
constexpr float kLabelW   = 38.0f;                    // 左侧 "3d" 标签列
constexpr float kPadX     = 12.0f;
constexpr int   kWidestL  = 3;                        // D40：f 层 7 个框是最宽的（s1 / p3 / d5 / f7）
constexpr int   kMaxBoxes = 2 * kWidestL + 1;

const ImU32 kSpinUp   = IM_COL32(64, 132, 220, 255);  // ↑ 自旋 +1/2
const ImU32 kSpinDown = IM_COL32(224, 112, 64, 255);  // ↓ 自旋 -1/2

// 第 39 天：占位 / 虚拟目标行没有引擎结果，给它们造 2l+1 个空轨道
// （ml 从 -l 到 +l，与引擎 fillOrbitals 的顺序一致）。
// 这样画框（boxCount = orbitals.size()）与鼠标命中都只认同一套结构，不用另记轨道数。
chemistry::SubshellResult emptySubshell(const chemistry::Subshell& key)
{
    chemistry::SubshellResult r;
    r.key       = key;
    r.electrons = 0;
    const int m = 2 * key.l + 1;
    r.orbitals.resize(static_cast<std::size_t>(m));
    for (int k = 0; k < m; ++k)
        r.orbitals[static_cast<std::size_t>(k)].ml = k - key.l;
    return r;
}

// 第 39 天：吸收阶段的瞬时画面。只改「显示用拷贝」里的自旋标记，不重算排布：
//   失电子（HOMO 行）：去掉最后一个成对轨道的自旋向下箭头；没有成对轨道就去掉最后一个向上箭头；
//   得电子（空目标行）：目标行一定是 0 电子空层，直接把激发的那个电子画在第一个轨道上（spinUp）。
void removeDisplayedElectron(std::vector<chemistry::OrbitalState>& orbitals)
{
    for (auto it = orbitals.rbegin(); it != orbitals.rend(); ++it)
    {
        if (it->spinDown) { it->spinDown = false; return; }
    }
    for (auto it = orbitals.rbegin(); it != orbitals.rend(); ++it)
    {
        if (it->spinUp) { it->spinUp = false; return; }
    }
}

void addDisplayedElectron(std::vector<chemistry::OrbitalState>& orbitals)
{
    if (!orbitals.empty()) orbitals.front().spinUp = true;
}

// 画一个自旋箭头：一根竖线 + 顶端三角。
//   up = true  → ↑（base 在下方，尖端朝上）
//   up = false → ↓（base 在上方，尖端朝下）
// 为什么不用字符 "↑"：ImGui 默认字体只有 ASCII，U+2191 会显示成方块。
void drawArrow(ImDrawList* dl, ImVec2 base, float height, ImU32 color, bool up)
{
    const float dir = up ? -1.0f : 1.0f;
    const ImVec2 tip(base.x, base.y + dir * height);
    dl->AddLine(base, tip, color, 1.6f);

    const float head = height * 0.35f;
    const float half = height * 0.25f;
    dl->AddTriangleFilled(tip,
                          ImVec2(tip.x - half, tip.y - dir * head),
                          ImVec2(tip.x + half, tip.y - dir * head),
                          color);
}

// 第 26 天：跃迁箭头（吸收 = 虚线，发射 = 实线）。
// 和自旋箭头不同，这条是「路径」而不是「占位」：线从起点指向终点，箭头头部在终点。
void drawTransitionArrow(ImDrawList* dl, ImVec2 a, ImVec2 b, ImU32 color, bool dashed)
{
    const ImVec2 d(b.x - a.x, b.y - a.y);
    const float  len = std::sqrt(d.x * d.x + d.y * d.y);
    if (len < 1e-3f) return;

    const ImVec2 u(d.x / len, d.y / len);              // 单位方向（a → b）
    const ImVec2 n(-u.y, u.x);                         // 垂直方向，用来画箭头头部
    const float  headLen  = 9.0f;
    const ImVec2 shaftEnd(b.x - u.x * headLen, b.y - u.y * headLen);
    const float  shaftLen = len - headLen;

    if (dashed)
    {
        // 虚线：5 px 实 / 4 px 空。方向靠箭头头部，不靠线型。
        const float dash = 5.0f;
        const float gap  = 4.0f;
        for (float t = 0.0f; t < shaftLen; t += dash + gap)
        {
            const float t2 = std::min(t + dash, shaftLen);
            if (t2 <= t) break;
            dl->AddLine(ImVec2(a.x + u.x * t, a.y + u.y * t),
                        ImVec2(a.x + u.x * t2, a.y + u.y * t2), color, 2.2f);
        }
    }
    else
    {
        dl->AddLine(a, shaftEnd, color, 2.2f);
    }

    const ImVec2 base(b.x - u.x * headLen, b.y - u.y * headLen);
    dl->AddTriangleFilled(b,
                          ImVec2(base.x + n.x * 4.5f, base.y + n.y * 4.5f),
                          ImVec2(base.x - n.x * 4.5f, base.y - n.y * 4.5f),
                          color);
}

// 把 [0,1] 的 RGB 打包成 ImU32（光子颜色来自 wavelengthToRgb，不可见光为白）
ImU32 packRgb(const std::array<float, 3>& rgb)
{
    const auto c = [](float v)
    {
        return static_cast<int>(std::clamp(v, 0.0f, 1.0f) * 255.0f + 0.5f);
    };
    return IM_COL32(c(rgb[0]), c(rgb[1]), c(rgb[2]), 255);
}

} // namespace

// ============================================================
//  缓存
// ============================================================
void EnergyDiagramState::refresh(const chemistry::ElectronConfigEngine& engine,
                                 const chemistry::ElementMeta& element, int charge)
{
    // 只有元素或电荷变了才重建。每帧重建等于每帧复制一遍 vector，
    // 是技术债里记着的那条「按值返回 vector」的具体来源。
    if (cachedZ == element.Z && cachedCharge == charge)
        return;

    cachedZ      = element.Z;
    cachedCharge = charge;
    lastHint.clear();
    lastHintTime = -1.0;
    scrollToHomoFrames = 2;   // D40：重建后滚到 HOMO 附近（两帧让新内容的 ScrollMax 先生效）

    // D37：中性结果直接取共享引擎的缓存指针（不再拷贝整份结果）；离子现算一份临时结果。
    chemistry::ElectronConfigResult ionValue;
    const chemistry::ElectronConfigResult* ionPtr = nullptr;
    if (charge == 0)
    {
        ionPtr = engine.getCachedByZ(element.Z);
    }
    else
    {
        ionValue = engine.computeByZ(element.Z, charge);
        ionPtr   = &ionValue;
    }
    if (ionPtr == nullptr)
    {
        ionValue = engine.computeByZ(element.Z, charge);
        ionPtr   = &ionValue;
    }
    const chemistry::ElectronConfigResult& ion = *ionPtr;
    rows.clear();
    if (!ion.valid) return;   // 电荷非法（|charge| > 8 等）：不画能级图，由周期表详情提示错误

    // 已有亚层按能量高低排好（低能量的在前），直接铺成行。
    // 引擎结果已按 rank（Madelung 顺序）升序，4s 在 3d 之前。
    // 注意这里包含「电子数为 0 的亚层」：Fe2+ 的 4s 就是 0 个电子，
    // 它仍然占一个能量位次，抹掉反而看不出「4s 先失去」这件事。
    for (const chemistry::SubshellResult& item : ion.subshells)
    {
        LevelRow r;
        r.subshell = item;   // key + electrons + orbitals（每轨道 OrbitalState）整份来自引擎
        rows.push_back(std::move(r));
    }

    // ---- 补一个「下一个填这里」的空层 ----
    //
    // 只有【所有已占据的亚层都满了】才补。
    // 反例（曾经写错过）：Fe 的 3d 是 6/10，下一个电子仍然进 3d，
    // 这时候标一个空的 4p 是化学错误 —— 4p 要等 3d 满了才轮到。
    // 同理 H+（1s 空了）下一个该填的是 1s，不该凭空冒出 2s。
    bool allFull = true;
    for (const LevelRow& r : rows)
    {
        if (r.subshell.electrons < r.subshell.key.capacity()) { allFull = false; break; }
    }

    if (allFull)
    {
        for (const chemistry::Subshell& nl : chemistry::aufbauSubshells())
        {
            const bool exists = std::any_of(
                ion.subshells.begin(), ion.subshells.end(),
                [&nl](const chemistry::SubshellResult& s)
                { return s.key.n == nl.n && s.key.l == nl.l; });
            if (exists) continue;

            // 填充是连续的，第一个空缺的层一定比现有层能量都高，直接追加到末尾
            LevelRow r;
            r.subshell    = emptySubshell(nl);
            r.placeholder = true;
            rows.push_back(std::move(r));
            break;
        }
    }

    // ---- 第 26 天：可点击的激发目标行 ----
    // 规则只有一条（和 --dump-transition 默认表共用 chemistry::excitationTargets）：
    // 最高占据亚层之上，按 Madelung 顺序取前 3 个还没有的亚层。它们都是空格。
    // 不补这些行的话 H 的能级图只有 1s 一行，没有任何方框可点。
    for (const chemistry::Subshell& t : chemistry::excitationTargets(ion, 3))
    {
        bool exists = false;
        for (const LevelRow& r : rows)
        {
            if (r.subshell.key.n == t.n && r.subshell.key.l == t.l) { exists = true; break; }
        }
        if (exists) continue;          // 「下一个填这里」的占位行可能已经占了同一个位次

        LevelRow r;
        r.subshell      = emptySubshell(t);
        r.virtualTarget = true;
        rows.push_back(std::move(r));
    }

    // D40：纵向位置严格按 rank 升序（低能量在下、高能量在上）。
    // 占位行 / 虚拟目标行是按规则补进来的，可能落在已有亚层之间
    // （例如 Pd 例外 5s 空、4d 满时，5s 占位（rank 8）在 4d（rank 9）之前），
    // 不能假设它们追加在末尾，统一按 rank 稳定排序。
    std::stable_sort(rows.begin(), rows.end(),
                     [](const LevelRow& a, const LevelRow& b)
                     { return a.subshell.key.rank < b.subshell.key.rank; });
}

// ============================================================
//  共用内容（W1-06）：把能级图画到 rect 内；不建窗口
// ============================================================
namespace
{
void drawEnergyContent(const app::Rect& rect,
                       const chemistry::ElementDatabase& db,
                       const chemistry::ElectronConfigEngine& engine,
                       int atomicNumber, int charge,
                       float maxViewH,
                       EnergyDiagramState& state)
{
    if (rect.w <= 0.0f || rect.h <= 0.0f) return;
    const chemistry::ElementMeta* el = db.findByZ(atomicNumber);
    if (el == nullptr) return;                     // 调用方已保证数据库非空时传入有效 Z；兜底

    state.refresh(engine, *el, charge);

    const int rowCount = static_cast<int>(state.rows.size());
    if (rowCount == 0) return;

    // 内容裁剪到编辑器矩形：不溢出到相邻区域。
    ImGui::SetCursorScreenPos(ImVec2(rect.x, rect.y));
    ImGui::PushClipRect(ImVec2(rect.x, rect.y), ImVec2(rect.x + rect.w, rect.y + rect.h), true);

    const float now   = static_cast<float>(ImGui::GetTime());
    const float gridW = kMaxBoxes * (kBoxW + kBoxGap);
    // 右侧留 80px：放 "10/10" 计数列 + 跃迁箭头。
    const float contentW = kLabelW + gridW + 80.0f;

    // D40：行数随元素变化（1s 一行 → f 区 19 行 + 3 个目标行），
    // 把行画布放进固定高度子窗口，由子窗口提供纵向滚动条；高度受编辑器 rect 限制。
    const ImGuiStyle& style = ImGui::GetStyle();
    const float childW = std::min(contentW + style.ScrollbarSize + style.WindowPadding.x * 2.0f + 4.0f, rect.w);
    const float canvasH = rowCount * kRowH;
    const float viewH   = std::min(canvasH, maxViewH);

    // ---------- 标题 ----------
    // 强调色和周期表面板保持一致（应用固定 StyleColorsDark，见 main.cpp）。
    // 两个面板挨着显示，标题颜色不一样会显得像两个程序。
    ImGui::TextColored(ImVec4(0.62f, 0.85f, 1.0f, 1.0f), "%s   %s",
                       el->symbol.c_str(), el->nameEn.c_str());
    if (charge == 0)
        ImGui::TextDisabled("Z=%d   neutral atom", el->Z);
    else
        ImGui::TextDisabled("Z=%d   charge %+d", el->Z, charge);

    ImGui::TextDisabled("energy increases upward");
    ImGui::Spacing();

    // ---------- 第 26 天：当前跃迁状态 ----------
    const bool exciting = app::excitationOn(el->Z, charge);
    const app::TransitionPhase phase =
        app::excitationPhase(el->Z, charge);

    const double photonNm = exciting ? g_excitation.wavelengthNm : 0.0;
    const std::array<float, 3> photonRgb = chemistry::wavelengthToRgb(photonNm);
    const ImU32 photonCol = packRgb(photonRgb);

    int fromRow = -1;
    int toRow   = -1;
    int homoRow = -1;
    for (int i = 0; i < rowCount; ++i)
    {
        const LevelRow& r = state.rows[static_cast<std::size_t>(i)];
        if (r.subshell.electrons > 0) homoRow = i;   // 行按能量升序，最后一个有电子的就是 HOMO
        if (exciting && r.subshell.key.n == g_excitation.fromN &&
            r.subshell.key.l == g_excitation.fromL)
            fromRow = i;
        if (exciting && r.subshell.key.n == g_excitation.toN &&
            r.subshell.key.l == g_excitation.toL)
            toRow = i;
    }

    // ---------- 画布（D40：可滚动子窗口） ----------
    // 最多 19 行（19 个可能的亚层：Og 占满，U 是 18 个有电子亚层 + 7p 目标），
    // 800×600 下放不下，
    // 用 BeginChild 限定可见高度（viewH）并自动出纵向滚动条；
    // 画布本身仍是一个整块 InvisibleButton：既能拿 hover，又不用为每个方框生成 ID。
    // 鼠标落在哪一行靠坐标反算（行高固定，算得出来，不必逐行判矩形）。
    ImGui::BeginChild("##levels", ImVec2(childW, viewH), ImGuiChildFlags_Border);

    if (state.scrollToHomoFrames > 0)
    {
        // 把 HOMO 行居中显示（夹在 [0, 最大滚动] 内）；没有电子（如 H+）则回到顶部。
        const int homoIdx = std::max(homoRow, 0);
        const float centered = (rowCount - 1 - homoIdx) * kRowH + kRowH * 0.5f - viewH * 0.5f;
        const float targetY  = std::clamp(centered, 0.0f, std::max(0.0f, canvasH - viewH));
        ImGui::SetScrollY(targetY);
        --state.scrollToHomoFrames;
    }

    const ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton("##canvas", ImVec2(contentW, canvasH));

    const bool   hovered = ImGui::IsItemHovered();
    const ImVec2 mouse   = ImGui::GetIO().MousePos;

    int hoverRow = -1;                             // 0 = 最低能量那一行
    int hoverBox = -1;                             // 命中的方框下标（-1 = 不在方框上）
    if (hovered)
    {
        const int fromTop = static_cast<int>((mouse.y - canvasPos.y) / kRowH);
        if (fromTop >= 0 && fromTop < rowCount)
            hoverRow = rowCount - 1 - fromTop;     // rows[0] 画在最下面

        if (hoverRow >= 0)
        {
            const LevelRow& hr = state.rows[static_cast<std::size_t>(hoverRow)];
            const float relX = mouse.x - (canvasPos.x + kLabelW);
            if (relX >= 0.0f)
            {
                const int   col   = static_cast<int>(relX / (kBoxW + kBoxGap));
                const float inBox = relX - static_cast<float>(col) * (kBoxW + kBoxGap);
                if (col >= 0 && col < static_cast<int>(hr.subshell.orbitals.size()) &&
                    inBox <= kBoxW)
                    hoverBox = col;
            }
        }
    }

    // 空方框 + 在 HOMO 上方 = 可以点来激发（「只允许单电子跃迁」：源永远是 HOMO）
    const bool clickable = hovered && homoRow >= 0 && hoverRow > homoRow && hoverBox >= 0;

    // 悬停的可点击方框：先把这次跃迁算出来（点击和 tooltip 用同一个结果）
    double hoverNm = 0.0;
    if (clickable)
    {
        const chemistry::Subshell& fromSub =
            state.rows[static_cast<std::size_t>(homoRow)].subshell.key;
        const chemistry::Subshell& toSub =
            state.rows[static_cast<std::size_t>(hoverRow)].subshell.key;
        hoverNm = chemistry::transitionWavelengthNm(*el, charge,
                                                  fromSub.n, fromSub.l,
                                                  toSub.n, toSub.l, g_transitions);
    }

    if (clickable && ImGui::IsItemClicked())
    {
        const chemistry::Subshell& fromSub =
            state.rows[static_cast<std::size_t>(homoRow)].subshell.key;
        const chemistry::Subshell& toSub =
            state.rows[static_cast<std::size_t>(hoverRow)].subshell.key;
        if (hoverNm > 0.0)
        {
            // 新跃迁替换旧跃迁（不叠加）：见 app/excitation.h
            app::startExcitation(el->Z, charge,
                                 fromSub.n, fromSub.l, toSub.n, toSub.l,
                                 hoverNm, static_cast<double>(now));
        }
        else
        {
            // 查不到参考波长就不硬编一个：说清楚缺什么，比画一条假箭头诚实
            state.lastHint = "no reference wavelength for " +
                             chemistry::subshellName(fromSub) + " -> " +
                             chemistry::subshellName(toSub) +
                             " (not in transitions.json)";
            state.lastHintTime = now;
        }
    }

    ImDrawList*  dl     = ImGui::GetWindowDrawList();
    const ImU32  dimInk = ImGui::GetColorU32(ImGuiCol_TextDisabled);
    const ImU32  ink    = ImGui::GetColorU32(ImGuiCol_Text);
    const ImU32  frame  = ImGui::GetColorU32(ImGuiCol_Border);
    const ImU32  slotBg = ImGui::GetColorU32(ImGuiCol_FrameBg, 0.55f);
    const ImU32  hlBg   = ImGui::GetColorU32(ImGuiCol_Header, 0.18f);
    const ImU32  excBg  = IM_COL32(90, 200, 255, 36);

    const float boxH   = kRowH - 12.0f;
    const float countX = canvasPos.x + kLabelW + gridW + 10.0f;
    const float arrowX = canvasPos.x + kLabelW + gridW + 62.0f;

    for (int i = 0; i < rowCount; ++i)
    {
        const LevelRow& row = state.rows[static_cast<std::size_t>(i)];
        // 能量高的画在上面：i 越大 → 越靠近画布顶部
        const float rowTop = canvasPos.y + (rowCount - 1 - i) * kRowH;
        // 目标是虚拟行时，吸收阶段要把它当正常行画（电子真的显示在那儿了）；
        // 否则行会一直是「空框」而右侧计数却写着 1/6。
        const bool  dim    = (row.placeholder || row.virtualTarget) &&
                             !(exciting && phase == app::TransitionPhase::Absorb && i == toRow);

        if (i == hoverRow)
            dl->AddRectFilled(ImVec2(canvasPos.x, rowTop),
                              ImVec2(canvasPos.x + contentW, rowTop + kRowH),
                              hlBg, 3.0f);

        // 正在演示的跃迁：起点行与终点行染一层底色（吸收时终点更亮；发射时起点让位）
        if (exciting && !dim && (i == fromRow || i == toRow))
        {
            ImU32 bg = excBg;
            if (phase == app::TransitionPhase::Absorb && i == fromRow)
                bg = IM_COL32(120, 120, 140, 24);
            if (phase == app::TransitionPhase::Emit && i == toRow)
                bg = IM_COL32(120, 120, 140, 24);
            dl->AddRectFilled(ImVec2(canvasPos.x, rowTop),
                              ImVec2(canvasPos.x + contentW, rowTop + kRowH), bg, 3.0f);
        }

        // ---- 亚层名（4s / 3d …） ----
        const std::string name = chemistry::subshellName(row.subshell.key);
        const ImVec2      ts   = ImGui::CalcTextSize(name.c_str());
        dl->AddText(ImVec2(canvasPos.x + 6.0f, rowTop + (kRowH - ts.y) * 0.5f),
                    dim ? dimInk : ink, name.c_str());

        // ---- 这一行此刻显示几个电子（吸收阶段：from 少 1、to 多 1） ----
        int rowE = row.subshell.electrons;
        if (exciting && phase == app::TransitionPhase::Absorb)
        {
            if (i == fromRow) --rowE;
            else if (i == toRow) ++rowE;
        }
        rowE = std::max(0, rowE);

        // ---- 轨道方框 ----
        // 第 39 天：箭头逐轨道读 OrbitalState（spinUp / spinDown），不再自己排电子。
        // 吸收阶段的瞬时画面只拷贝这两行的 orbitals 并改自旋标记，引擎结果本身不动。
        const int boxCount = static_cast<int>(row.subshell.orbitals.size());
        std::vector<chemistry::OrbitalState>        displayOrbitals;
        const std::vector<chemistry::OrbitalState>* orbitals = &row.subshell.orbitals;
        if (exciting && phase == app::TransitionPhase::Absorb &&
            (i == fromRow || i == toRow))
        {
            displayOrbitals = row.subshell.orbitals;
            if (i == fromRow) removeDisplayedElectron(displayOrbitals);
            else              addDisplayedElectron(displayOrbitals);
            orbitals = &displayOrbitals;
        }

        const float boxTop = rowTop + (kRowH - boxH) * 0.5f;
        const float x0     = canvasPos.x + kLabelW;

        for (int k = 0; k < boxCount; ++k)
        {
            const float  bx = x0 + k * (kBoxW + kBoxGap);
            const ImVec2 a(bx, boxTop);
            const ImVec2 b(bx + kBoxW, boxTop + boxH);
            const bool   hot = (i == hoverRow && k == hoverBox && clickable);

            if (!dim)
                dl->AddRectFilled(a, b, hot ? IM_COL32(90, 200, 255, 60) : slotBg, 2.0f);
            dl->AddRect(a, b, dim ? frame : (hot ? photonCol : dimInk), 2.0f);

            if (dim) continue;                     // 空层（占位 / 虚拟目标）不放电子

            const chemistry::OrbitalState& orbital =
                (*orbitals)[static_cast<std::size_t>(k)];
            const float cx = bx + kBoxW * 0.5f;
            if (orbital.spinUp && orbital.spinDown)
            {
                // 一对自旋方向相反：↑ 靠左、↓ 靠右，两个箭头并排
                drawArrow(dl, ImVec2(cx - 3.5f, boxTop + boxH - 3.0f), boxH - 6.0f,
                          kSpinUp, true);
                drawArrow(dl, ImVec2(cx + 3.5f, boxTop + 3.0f), boxH - 6.0f,
                          kSpinDown, false);
            }
            else if (orbital.spinUp)
            {
                drawArrow(dl, ImVec2(cx, boxTop + boxH - 3.0f), boxH - 6.0f,
                          kSpinUp, true);
            }
            else if (orbital.spinDown)
            {
                // 契约上不会出现「只向下」（单测拦截）；真出现也照实画，不悄悄丢电子
                drawArrow(dl, ImVec2(cx, boxTop + 3.0f), boxH - 6.0f,
                          kSpinDown, false);
            }
        }

        // ---- 右侧电子计数 ----
        char count[16];
        std::snprintf(count, sizeof(count), "%d/%d", rowE, row.subshell.key.capacity());
        const ImVec2 cs = ImGui::CalcTextSize(count);
        dl->AddText(ImVec2(countX, rowTop + (kRowH - cs.y) * 0.5f),
                    dim ? dimInk : ImGui::GetColorU32(ImGuiCol_Text), count);
    }

    // ---------- 第 26 天：跃迁箭头 ----------
    // 吸收：从 HOMO 行指向目标行（向上虚线）
    // 发射：从目标行指回 HOMO 行（向下实线）
    if (exciting && fromRow >= 0 && toRow >= 0)
    {
        const float yFrom = canvasPos.y + (rowCount - 1 - fromRow) * kRowH + kRowH * 0.5f;
        const float yTo   = canvasPos.y + (rowCount - 1 - toRow) * kRowH + kRowH * 0.5f;

        if (phase == app::TransitionPhase::Absorb)
            drawTransitionArrow(dl, ImVec2(arrowX, yFrom), ImVec2(arrowX, yTo), photonCol, true);
        else
            drawTransitionArrow(dl, ImVec2(arrowX, yTo), ImVec2(arrowX, yFrom), photonCol, false);
    }

    // ---------- 悬停说明 ----------
    if (hoverRow >= 0)
    {
        const LevelRow& row  = state.rows[static_cast<std::size_t>(hoverRow)];
        const std::string name = chemistry::subshellName(row.subshell.key);
        const int boxCount = static_cast<int>(row.subshell.orbitals.size());

        if (clickable)
        {
            const chemistry::Subshell& fromSub =
                state.rows[static_cast<std::size_t>(homoRow)].subshell.key;
            if (hoverNm > 0.0)
            {
                const bool visible = chemistry::isVisibleWavelength(hoverNm);
                ImGui::SetTooltip("click to excite  %s -> %s\n%.1f nm   %s%s",
                                  chemistry::subshellName(fromSub).c_str(), name.c_str(),
                                  hoverNm, chemistry::wavelengthBandName(hoverNm),
                                  visible ? "" : "   (non-visible)");
            }
            else
            {
                ImGui::SetTooltip("click to excite  %s -> %s\nno reference wavelength (not in transitions.json)",
                                  chemistry::subshellName(fromSub).c_str(), name.c_str());
            }
        }
        else if (row.placeholder || row.virtualTarget)
        {
            ImGui::SetTooltip("%s is empty here\nthis is the next subshell to fill", name.c_str());
        }
        else
        {
            ImGui::SetTooltip("%s   %d / %d electrons\n%d orbital(s)",
                              name.c_str(), row.subshell.electrons,
                              row.subshell.key.capacity(), boxCount);
        }
    }

    ImGui::EndChild();

    // ---------- 光子 / 提示 ----------
    ImGui::Spacing();
    ImGui::Separator();

    if (exciting && fromRow >= 0 && toRow >= 0)
    {
        const std::string fromName =
            chemistry::subshellName(state.rows[static_cast<std::size_t>(fromRow)].subshell.key);
        const std::string toName =
            chemistry::subshellName(state.rows[static_cast<std::size_t>(toRow)].subshell.key);

        ImGui::ColorButton("##photon", ImVec4(photonRgb[0], photonRgb[1], photonRgb[2], 1.0f),
                           ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_NoDragDrop,
                           ImVec2(16.0f, 16.0f));
        ImGui::SameLine();

        const bool   visible = chemistry::isVisibleWavelength(photonNm);
        const double eV      = (photonNm > 0.0) ? (1239.841984 / photonNm) : 0.0;

        if (phase == app::TransitionPhase::Absorb)
            ImGui::TextColored(ImVec4(photonRgb[0], photonRgb[1], photonRgb[2], 1.0f),
                               "ABSORB  %s -> %s   %.3f eV   %.1f nm   %s%s",
                               fromName.c_str(), toName.c_str(), eV, photonNm,
                               chemistry::wavelengthBandName(photonNm),
                               visible ? "" : "   (non-visible)");
        else
            ImGui::TextColored(ImVec4(photonRgb[0], photonRgb[1], photonRgb[2], 1.0f),
                               "EMIT    %s -> %s   %.3f eV   %.1f nm   %s%s",
                               toName.c_str(), fromName.c_str(), eV, photonNm,
                               chemistry::wavelengthBandName(photonNm),
                               visible ? "" : "   (non-visible)");
    }
    else
    {
        ImGui::TextDisabled("click an empty box above the electron to excite one electron");
        ImGui::TextDisabled("Rydberg for H / He+ / Li2+; others from transitions.json");
    }

    if (!state.lastHint.empty() &&
        (now - static_cast<float>(state.lastHintTime)) < 4.0f)
    {
        ImGui::TextColored(ImVec4(1.0f, 0.55f, 0.35f, 1.0f), "%s", state.lastHint.c_str());
    }

    // ---------- 图例 ----------
    ImGui::Spacing();
    ImGui::Separator();
    // 不用 "↑↓" 字符：默认字体没有这些字形，会显示成方块
    ImGui::TextDisabled("two arrows in a box = pair");
    ImGui::TextDisabled("one arrow = unpaired electron");
    ImGui::TextDisabled("dim box = next to fill / click above to excite");
    ImGui::TextDisabled("dashed arrow = absorb   solid arrow = emit");
    ImGui::TextDisabled("follows table selection");

    ImGui::PopClipRect();
}
} // namespace

// ============================================================
//  W1-06：新工作台编辑器入口（在给定 rect 内绘制）
// ============================================================
void drawEnergyEditor(const app::Rect& rect, EditorInstanceState& instance,
                      const EditorDrawEnv& env)
{
    (void)instance;   // 行缓存/提示按元素与电荷共享；多实例独立滚动状态留 W2 细化
    const chemistry::ElementDatabase* dbPtr = env.elements;
    const chemistry::ElectronConfigEngine* enginePtr = env.engine;
    const app::AtomState* atomPtr = env.atom;
    if (!dbPtr || !enginePtr || !atomPtr)
    {
        ImGui::TextDisabled("Energy: data unavailable.");
        return;
    }
    // 会话级状态：行缓存只在（Z, charge）变化时重建，与选中同步；旧 wrapper 自有 state。
    static EnergyDiagramState editorState;
    const float maxViewH = std::clamp(rect.h * 0.55f, 140.0f, 420.0f);
    drawEnergyContent(rect, *dbPtr, *enginePtr, atomPtr->z, atomPtr->charge, maxViewH, editorState);
}

// ============================================================
//  旧窗口 wrapper（W1 期间仍供 legacy 路径使用；内容与 drawEnergyEditor 共用）
// ============================================================
void drawEnergyDiagram(const chemistry::ElementDatabase& db,
                       const chemistry::ElectronConfigEngine& engine,
                       int atomicNumber, int charge,
                       EnergyDiagramState& state)
{
    if (!state.visible) return;

    const chemistry::ElementMeta* el = db.findByZ(atomicNumber);
    if (el == nullptr) return;                         // main 已保证只在数据库非空时调用
    // 与旧行为一致：无行（电荷非法等）时不显示空窗口。
    state.refresh(engine, *el, charge);
    if (state.rows.empty()) return;

    // 保留旧窗口外观：位置固定、宽度按内容、高度自适应。
    const float gridW = kMaxBoxes * (kBoxW + kBoxGap);
    const float contentW = kLabelW + gridW + 80.0f;
    const ImGuiStyle& style = ImGui::GetStyle();
    const float childW = contentW + style.ScrollbarSize + style.WindowPadding.x * 2.0f + 4.0f;
    const float winW   = childW + style.WindowPadding.x * 2.0f + 4.0f;

    // 放在左侧控制面板右边、周期表左边；屏幕窄时会重叠，但用户可以拖开
    ImGui::SetNextWindowPos(ImVec2(360.0f, 60.0f), ImGuiCond_FirstUseEver);
    // 宽度固定（f 区 7 框够用），高度每帧自动适配当前子窗口高度（元素切换时不会截断）
    ImGui::SetNextWindowSize(ImVec2(winW, 0.0f), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.92f);

    if (!ImGui::Begin("Energy Levels", &state.visible))
    {
        ImGui::End();
        return;
    }

    const ImVec2 contentPos = ImGui::GetCursorScreenPos();
    const ImVec2 contentAvail = ImGui::GetContentRegionAvail();
    const app::Rect contentRect{contentPos.x, contentPos.y,
                                std::max(0.0f, contentAvail.x), std::max(0.0f, contentAvail.y)};
    // 旧窗口维持原高度公式（屏高 45%，160–420 px），保证 legacy 外观不变。
    const float maxViewH = std::clamp(ImGui::GetIO().DisplaySize.y * 0.45f, 160.0f, 420.0f);
    drawEnergyContent(contentRect, db, engine, atomicNumber, charge, maxViewH, state);

    ImGui::End();
}

// ============================================================
//  ASCII 版（--dump-levels）
// ============================================================
void printEnergyDiagramAscii(const chemistry::ElementDatabase& db,
                             int atomicNumber, int charge)
{
    const chemistry::ElementMeta* el = db.findByZ(atomicNumber);
    if (el == nullptr)
    {
        std::printf("no element with atomic number %d in the database\n", atomicNumber);
        return;
    }

    EnergyDiagramState state;
    const chemistry::ElectronConfigEngine engine(db);
    state.refresh(engine, *el, charge);

    std::printf("%s  %s   Z=%d", el->symbol.c_str(), el->nameEn.c_str(), el->Z);
    if (charge != 0) std::printf("   charge %+d", charge);
    std::printf("\n\n");

    std::printf("  energy ^\n");
    std::printf("         |\n");

    // D40：补齐宽度按本图最宽的亚层算（无 f 时仍是 5 个框 = 20 字符，输出与 D39 逐字一致；
    // 有 f 时 7 个框 = 28 字符，所有行对齐）。不能写死 kMaxBoxes：那样 s/p/d 元素会多出空格。
    int padBoxes = 5;
    for (const LevelRow& row : state.rows)
        padBoxes = std::max(padBoxes, static_cast<int>(row.subshell.orbitals.size()));

    // 从高能量往低能量打印：文本从上到下即能量从高到低。
    // 所以 4s 的行必须出现在 3d 之后 —— 这就是本日要验证的东西。
    for (int i = static_cast<int>(state.rows.size()) - 1; i >= 0; --i)
    {
        const LevelRow& row  = state.rows[i];
        const chemistry::SubshellResult& ss = row.subshell;
        const std::string name = chemistry::subshellName(ss.key);

        std::printf("  %-3s    ", name.c_str());

        // 第 39 天：方框里的箭头逐轨道读引擎 OrbitalState（spinUp / spinDown），
        // 不再用 paired / single 自己推。
        int printed = 0;
        const bool showElectrons = !row.placeholder && !row.virtualTarget;
        for (const chemistry::OrbitalState& orbital : ss.orbitals)
        {
            if (showElectrons && orbital.spinUp && orbital.spinDown)
                std::printf("[^v]");
            else if (showElectrons && orbital.spinUp)
                std::printf("[^ ]");
            else
                std::printf("[  ]");
            printed += 4;
        }
        // 补到本图最宽那一行，让右侧计数对齐
        for (; printed < padBoxes * 4; ++printed) std::printf(" ");

        std::printf("  %d/%d", ss.electrons, ss.key.capacity());
        if (row.placeholder)        std::printf("   (next to fill)");
        else if (row.virtualTarget) std::printf("   (excitation target)");
        std::printf("\n");
    }

    std::printf("         |\n");
    std::printf("\nlegend: [^v]=electron pair   [^ ]=single electron   [  ]=empty orbital   ^=spin up   v=spin down\n");
    std::printf("click a target row above the highest occupied subshell to excite one electron (UI);\n");
    std::printf("wavelengths: Rydberg for H / He+ / Li2+, transitions.json for everything else.\n");
}

} // namespace ui

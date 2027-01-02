// src/ui/orbital_panel.cpp
// 第 19 天：轨道形状的控制项（9 个形状，改下拉框）。
// 第 41 天：亚层下拉来自引擎 ElectronConfigResult::subshells（默认价层 / All subshells）；
//           形状下拉按选中亚层的 l 过滤（s / p / d）；选到 f 时提示
//           "f shape not implemented yet"（f 形状尚无网格）。

#include "orbital_panel.h"

#include "app/app_state.h"

#include <imgui.h>

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

namespace ui
{
namespace
{

// ShapeKind -> 角量子数 l（s=0 / p=1 / d=2）。
int shapeL(orbital::ShapeKind kind)
{
    switch (kind)
    {
    case orbital::ShapeKind::S:
        return 0;
    case orbital::ShapeKind::Px:
    case orbital::ShapeKind::Py:
    case orbital::ShapeKind::Pz:
        return 1;
    default:
        return 2;
    }
}

orbital::ShapeKind defaultShapeForL(int l)
{
    switch (l)
    {
    case 0:
        return orbital::ShapeKind::S;
    case 1:
        return orbital::ShapeKind::Pz;
    case 2:
        return orbital::ShapeKind::Dz2;
    default:
        return orbital::ShapeKind::S;
    }
}

// 第 41 天：价层判据（只看引擎给的 electrons，不自己数电子）：
//   - 最大占据主壳层 n：若该壳层有 d/f 占据，则只列该层的 d/f
//     （Fe2+ / Fe3+ 只列 3d，不把 3s2 / 3p6 当价层）；否则列该层的 s/p
//     （Fe 列 4s，O 列 2s / 2p，U 列 7s）；
//   - 更低 n 上部分填充的 d/f（Fe 的 3d6、Gd 的 4f7、U 的 5f3 / 6d1）；
//   - 紧邻外层的 d/f（n == maxN - 1）即使填满也列（Cu 3d10、Zn 3d10、Au 5d10），
//     但更内层填满的 d/f 不算（Hg 的 4f14 不列）。
bool isValenceSubshell(const chemistry::SubshellResult& s, int maxN,
                       bool hasDFAtMaxN)
{
    if (s.electrons <= 0) return false;
    const bool df = (s.key.l == 2 || s.key.l == 3);
    if (s.key.n == maxN)
        return hasDFAtMaxN ? df : true;
    if (!df) return false;
    return s.electrons < s.key.capacity() || s.key.n == maxN - 1;
}

// 下拉项标签："3d (6 e-)"（ASCII；ImGui 默认字体只有 ASCII）。
std::string subshellLabel(const chemistry::SubshellResult& s)
{
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%s (%d e-)",
                  chemistry::subshellName(s.key.n, s.key.l).c_str(),
                  s.electrons);
    return std::string(buf);
}

} // namespace

void drawOrbitalControls(OrbitalState& state,
                         const chemistry::ElectronConfigEngine& engine,
                         int z, int charge)
{
    if (!ImGui::CollapsingHeader("ORBITAL SHAPE  (O)", ImGuiTreeNodeFlags_DefaultOpen))
        return;

    ImGui::Checkbox("Show in 3D view", &state.visible);

    // ---- 第 41 天：从引擎结果整理亚层列表 ----
    // D37：中性直接取共享引擎缓存指针；离子现算到局部变量（只在本函数内活着）。
    chemistry::ElectronConfigResult ionValue;
    const chemistry::ElectronConfigResult* config = nullptr;
    if (charge == 0)
        config = engine.getCachedByZ(z);
    if (config == nullptr)
    {
        ionValue = engine.computeByZ(z, charge);
        config   = &ionValue;
    }
    const bool hasConfig = (config != nullptr && config->valid);

    // 最大占据主壳层及其上是否有 d/f 占据（价层判据用）。
    int maxN = 0;
    bool hasDFAtMaxN = false;
    if (hasConfig)
    {
        for (const chemistry::SubshellResult& s : config->subshells)
        {
            if (s.electrons <= 0) continue;
            if (s.key.n > maxN)
            {
                maxN        = s.key.n;
                hasDFAtMaxN = (s.key.l == 2 || s.key.l == 3);
            }
            else if (s.key.n == maxN && (s.key.l == 2 || s.key.l == 3))
            {
                hasDFAtMaxN = true;
            }
        }
    }

    // 先画开关再建列表：取消勾选 All subshells 的当帧就能把列表收回价层。
    ImGui::BeginDisabled(!hasConfig || maxN == 0);
    ImGui::Checkbox("All subshells", &state.allSubshells);
    ImGui::EndDisabled();

    struct Candidate
    {
        const chemistry::SubshellResult* subshell;
        bool valence;
    };
    std::vector<Candidate> candidates;
    if (hasConfig && maxN > 0)
    {
        for (const chemistry::SubshellResult& s : config->subshells)
        {
            if (s.electrons <= 0) continue;   // 阳离子被剥空的亚层不列（能级图里仍保留）
            const bool valence = isValenceSubshell(s, maxN, hasDFAtMaxN);
            if (!valence && !state.allSubshells) continue;
            candidates.push_back({&s, valence});
        }
        // 按 n 升序、同 n 按 l 升序（与排布式书写顺序一致：Fe 的 3d 在 4s 前）。
        std::sort(candidates.begin(), candidates.end(),
                  [](const Candidate& a, const Candidate& b)
                  {
                      if (a.subshell->key.n != b.subshell->key.n)
                          return a.subshell->key.n < b.subshell->key.n;
                      return a.subshell->key.l < b.subshell->key.l;
                  });
    }

    // ---- 校验当前选择：不存在就回退到价层第一个 ----
    const chemistry::SubshellResult* selected = nullptr;
    if (!candidates.empty())
    {
        for (const Candidate& c : candidates)
        {
            if (c.subshell->key.n == state.selectedN &&
                c.subshell->key.l == state.selectedL)
            {
                selected = c.subshell;
                break;
            }
        }

        if (selected == nullptr)
        {
            // 换元素 / 换电荷后原来选的亚层不再存在，或收起 All 后它不在列表里。
            // 回退到价层第一个；优先能画的 s/p/d，避免 U 这类元素一上来落在 5f。
            const Candidate* fallback = nullptr;
            for (const Candidate& c : candidates)
            {
                if (!c.valence) continue;
                if (c.subshell->key.l <= 2)
                {
                    fallback = &c;
                    break;
                }
                if (fallback == nullptr) fallback = &c;
            }
            if (fallback == nullptr) fallback = &candidates.front();
            state.selectedN = fallback->subshell->key.n;
            state.selectedL = fallback->subshell->key.l;
            selected        = fallback->subshell;
        }
    }
    else
    {
        // 没有可列亚层（无数据 / invalid / H+ 这样 0 电子）：清掉旧选择，
        // 面板退回旧的九种形状选择。
        state.selectedN = 0;
        state.selectedL = 0;
    }

    if (!candidates.empty())
    {
        const std::string preview =
            (selected != nullptr) ? subshellLabel(*selected) : std::string();
        if (ImGui::BeginCombo("Subshell", preview.c_str()))
        {
            for (const Candidate& c : candidates)
            {
                const bool isSel = (c.subshell->key.n == state.selectedN &&
                                    c.subshell->key.l == state.selectedL);
                const std::string label = subshellLabel(*c.subshell);
                if (ImGui::Selectable(label.c_str(), isSel))
                {
                    state.selectedN = c.subshell->key.n;
                    state.selectedL = c.subshell->key.l;
                    selected        = c.subshell;
                }
                // 键盘上下键滚动下拉框时，焦点要跟着当前项走
                if (isSel) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
    }
    else
    {
        ImGui::TextDisabled(hasConfig ? "No occupied subshells" : "No element data");
    }

    // 第 41 天：选中亚层决定角量子数 l；形状下拉只列同一 l 的形状。
    // 没选中亚层（无数据等）时沿用旧行为：九种形状全列。
    const bool restrictShape = (!candidates.empty() && selected != nullptr);
    int shapeFilterL = -1;
    if (restrictShape)
    {
        shapeFilterL = state.selectedL;
        if (shapeFilterL <= 2 && shapeL(state.kind) != shapeFilterL)
            state.kind = defaultShapeForL(shapeFilterL);
    }

    if (restrictShape && shapeFilterL == 3)
    {
        // f 形状还没有网格（见 backlog「f 轨道形状」）；只提示，不画形。
        ImGui::TextColored(ImVec4(1.0f, 0.72f, 0.35f, 1.0f),
                           "f shape not implemented yet");
        ImGui::TextDisabled("choose an s / p / d subshell to view its shape");
        return;
    }

    // 第 18 天是一排单选按钮，4 个刚好放得下；9 个会把面板挤成两行还超宽，
    // 所以改成下拉框。颜色仍然取自 orbital::shapeColor —— 面板里的名字和
    // 场景里的颜色是同一份数据，不会出现"面板写红、场景画蓝"。
    if (ImGui::BeginCombo("Shape", orbital::shapeName(state.kind)))
    {
        for (int i = 0; i < orbital::SHAPE_COUNT; ++i)
        {
            const orbital::ShapeKind k = static_cast<orbital::ShapeKind>(i);
            if (shapeFilterL >= 0 && shapeL(k) != shapeFilterL) continue;
            const orbital::Rgb c      = orbital::shapeColor(k);
            const bool         isSel  = (state.kind == k);

            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(c.r, c.g, c.b, 1.0f));
            if (ImGui::Selectable(orbital::shapeName(k), isSel))
                state.kind = k;
            ImGui::PopStyleColor();

            // 键盘上下键滚动下拉框时，焦点要跟着当前项走
            if (isSel)
                ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }

    // 角向部分的一句话公式，和 --dump-orbital 打印的是同一个来源
    ImGui::TextDisabled("angular part: %s", orbital::shapeFormula(state.kind));
    ImGui::TextDisabled("drawn at molecule centre");

    if (state.visible)
    {
        ImGui::SliderFloat("Opacity", &state.alpha, 0.05f, 0.900f, "%.2f");
        ImGui::Checkbox("Hide molecule", &state.hideMolecule);
    }
    else
    {
        ImGui::TextDisabled("press O to show it in the 3D view");
    }
}

// ============================================================
//  W1-07：Orbital 编辑器入口（在给定 rect 内绘制）
// ============================================================
void drawOrbitalEditor(const app::Rect& rect, EditorInstanceState& instance,
                       const EditorDrawEnv& env)
{
    (void)instance;   // 轨道状态在共享 g_orbital（与 legacy 面板同一份）
    if (rect.w <= 0.0f || rect.h <= 0.0f) return;
    if (!env.engine || !env.atom)
    {
        ImGui::TextDisabled("Orbital: data unavailable.");
        return;
    }
    ImGui::SetCursorScreenPos(ImVec2(rect.x, rect.y));
    ImGui::PushClipRect(ImVec2(rect.x, rect.y), ImVec2(rect.x + rect.w, rect.y + rect.h), true);
    drawOrbitalControls(g_orbital, *env.engine, env.atom->z, env.atom->charge);
    ImGui::PopClipRect();
}

} // namespace ui

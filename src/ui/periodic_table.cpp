// src/ui/periodic_table.cpp
// 第 16 天：元素周期表面板实现。
// 第 34 天：118 格布局（主表 18×7 + 镧系/锕系两行），按分类着色，尺寸随窗口自适应。
//
// 这层只做三件事：把元素按布局摆到网格里、响应点击、显示详情。
// 电子排布、离子推算一律调 chemistry/ 的接口，不在这里重新算一遍 ——
// 同一份化学逻辑存在两处，早晚会不一致。

#include "ui/periodic_table.h"
#include "ui/periodic_table_layout.h"

#include <imgui.h>

#include <algorithm>
#include <array>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

namespace ui
{
namespace
{

// ---------- 尺寸 ----------
// 18 族是固定列数；行数 = 7 周期 + f 区两行（行号约定见 periodic_table_layout.h）。
constexpr float kHeaderH = 14.0f;   // 顶部「族号」那一行的最小高度，实际取字体行高与它的较大者

// 底色由 categoryOf() 派生（不再直接用 CPK 配色）：同一分类一眼能分块。
// 颜色选「中等深浅 + 靠 luminance 自动换字色」，保证浅色底用深字、深色底用白字。
// 分类名来自 ElementDatabase::categoryOf()（全 ASCII）。
std::array<float, 3> categoryRgb(const std::string& category)
{
    if (category == "alkali-metal")          return {{ 0.84f, 0.40f, 0.34f }};
    if (category == "alkaline-earth-metal")  return {{ 0.90f, 0.64f, 0.28f }};
    if (category == "transition-metal")      return {{ 0.35f, 0.55f, 0.80f }};
    if (category == "post-transition-metal") return {{ 0.30f, 0.68f, 0.62f }};
    if (category == "metalloid")             return {{ 0.52f, 0.70f, 0.36f }};
    if (category == "nonmetal")              return {{ 0.30f, 0.70f, 0.45f }};
    if (category == "halogen")               return {{ 0.85f, 0.80f, 0.32f }};
    if (category == "noble-gas")             return {{ 0.62f, 0.44f, 0.82f }};
    if (category == "lanthanide")            return {{ 0.78f, 0.46f, 0.62f }};
    if (category == "actinide")              return {{ 0.62f, 0.34f, 0.48f }};
    return {{ 0.50f, 0.50f, 0.55f }};
}

// 文字颜色按底色亮度反转：深色底白字、浅色底深字。
ImU32 inkOn(const std::array<float, 3>& c)
{
    const float lum = 0.299f * c[0] + 0.587f * c[1] + 0.114f * c[2];
    return (lum > 0.55f) ? IM_COL32(20, 20, 26, 255)
                         : IM_COL32(245, 245, 250, 255);
}

// 在矩形中心画文字，宽度超过 maxWidth 时按比例缩小字号（窄窗口的占位字 / 双字符符号）。
void drawTextFitted(ImDrawList* dl, const char* text, float centerX, float centerY,
                    float maxWidth, ImU32 col)
{
    ImFont*      font = ImGui::GetFont();
    float        size = ImGui::GetFontSize();
    const ImVec2 base = ImGui::CalcTextSize(text);
    if (maxWidth > 0.0f && base.x > maxWidth && base.x > 0.0f)
        size = std::max(1.0f, size * (maxWidth / base.x));
    const ImVec2 sz = font->CalcTextSizeA(size, FLT_MAX, 0.0f, text);
    dl->AddText(font, size, ImVec2(centerX - sz.x * 0.5f, centerY - sz.y * 0.5f), col, text);
}

// 左上角小字（原子序数）：同样超宽时缩字号，保证 20 px 窄格里的三位数也能放下。
void drawTextLeftFitted(ImDrawList* dl, const char* text, float x, float y,
                        float maxWidth, ImU32 col)
{
    ImFont*      font = ImGui::GetFont();
    float        size = ImGui::GetFontSize();
    const ImVec2 base = ImGui::CalcTextSize(text);
    if (maxWidth > 0.0f && base.x > maxWidth && base.x > 0.0f)
        size = std::max(1.0f, size * (maxWidth / base.x));
    dl->AddText(font, size, ImVec2(x, y), col, text);
}

void drawTextCenteredRaw(ImDrawList* dl, const char* text, float centerX, float y,
                         ImU32 col)
{
    const ImVec2 ts = ImGui::CalcTextSize(text);
    dl->AddText(ImVec2(centerX - ts.x * 0.5f, y), col, text);
}

int maxPeriod(const chemistry::ElementDatabase& db)
{
    int period = 0;
    for (const chemistry::ElementMeta& e : db.elements())
        period = std::max(period, e.period);
    return period;
}

} // namespace

// ============================================================
//  W1-05：新工作台编辑器入口（在给定 rect 内绘制）
// ============================================================
void drawPeriodicEditor(const app::Rect& rect, EditorInstanceState& instance,
                        const EditorDrawEnv& env)
{
    (void)instance;   // 周期表无实例私有状态：选中元素/电荷在共享 AtomState 里
    if (rect.w <= 0.0f || rect.h <= 0.0f) return;

    // 内容裁剪到编辑器矩形：不溢出到相邻区域。
    ImGui::SetCursorScreenPos(ImVec2(rect.x, rect.y));
    ImGui::PushClipRect(ImVec2(rect.x, rect.y), ImVec2(rect.x + rect.w, rect.y + rect.h), true);

    const chemistry::ElementDatabase* dbPtr = env.elements;
    const chemistry::ElectronConfigEngine* enginePtr = env.engine;
    app::AtomState* atomPtr = env.atom;
    if (!dbPtr || !enginePtr || !atomPtr)
    {
        ImGui::TextDisabled("Periodic: data unavailable.");
        ImGui::PopClipRect();
        return;
    }
    const chemistry::ElementDatabase& db = *dbPtr;
    const chemistry::ElectronConfigEngine& engine = *enginePtr;
    app::AtomState& atom = *atomPtr;
    if (db.empty())
    {
        ImGui::TextDisabled("Element database not loaded.");
        ImGui::PopClipRect();
        return;
    }

    ImDrawList* dl = ImGui::GetWindowDrawList();
    const int   rows = maxPeriod(db);

    const float contentW = rect.w;   // W1-05：按给定 rect 宽度布局（不再读窗口内容区）
    const float cellW = std::clamp(
        (contentW - kLabelColWidth) / static_cast<float>(kTableGroups) - kCellGapWidth,
        kCellMinWidth, kCellMaxWidth);

    // ---------- 族号表头 ----------
    // 每格用 Dummy 占位、再在矩形正中手写数字，而不是用 Text：
    // Text 的对齐受字体行高影响，和下方格子的坐标算不到一块去；
    // 而 AddText 用同一套格坐标，表头数字必然和列对齐。
    //
    // 行首那个 1px 宽的 Dummy 是必须的：SameLine() 要有一个「上一格」才能定位。
    //
    // 高度不直接用 kHeaderH：14px 是默认字体下的下限，换字体或 HiDPI 缩放后
    // 字会比格子高、被挤出顶部。取「常量」与「实际行高」的较大者才算稳。
    const float headerH = std::max(kHeaderH, ImGui::GetTextLineHeight());

    ImGui::Dummy(ImVec2(1.0f, headerH));
    const ImU32 headerInk = ImGui::GetColorU32(ImGuiCol_TextDisabled);
    for (int g = 1; g <= kTableGroups; ++g)
    {
        if (g == 1) ImGui::SameLine(kLabelColWidth, 0.0f);
        else        ImGui::SameLine(0.0f, kCellGapWidth);

        ImGui::Dummy(ImVec2(cellW, headerH));
        const ImVec2 a = ImGui::GetItemRectMin();
        const ImVec2 b = ImGui::GetItemRectMax();

        char gText[4];
        std::snprintf(gText, sizeof(gText), "%d", g);
        drawTextCenteredRaw(dl, gText, (a.x + b.x) * 0.5f,
                            a.y + (headerH - ImGui::GetTextLineHeight()) * 0.5f, headerInk);
    }

    // ---------- 单个元素格 ----------
    const auto drawElementCell = [&](const chemistry::ElementMeta& el)
    {
        ImGui::PushID(el.Z);
        ImGui::InvisibleButton("##cell", ImVec2(cellW, kCellHeight));

        const ImVec2 a       = ImGui::GetItemRectMin();
        const ImVec2 b       = ImGui::GetItemRectMax();
        const bool   hovered = ImGui::IsItemHovered();
        const bool   isSel   = (el.Z == atom.z);

        if (ImGui::IsItemClicked())
            atom.select(el.Z);   // 换元素 → 电荷自动回中性

        const std::string          category = db.categoryOf(el);
        const std::array<float, 3> c        = categoryRgb(category);
        const float                alpha    = isSel ? 0.95f : (hovered ? 0.86f : 0.72f);
        dl->AddRectFilled(a, b, ImGui::GetColorU32(ImVec4(c[0], c[1], c[2], alpha)), 3.0f);

        const ImU32 border = isSel
              ? IM_COL32(255, 214, 90, 255)
              : IM_COL32(255, 255, 255, hovered ? 140 : 45);
        dl->AddRect(a, b, border, 3.0f, 0, isSel ? 2.0f : 1.0f);

        const ImU32 ink = inkOn(c);

        // 窄格（< 20 px）只显示符号；否则左上角原子序数 + 中间偏下符号。
        const bool showZ = (cellW >= 20.0f);
        if (showZ)
        {
            char zText[8];
            std::snprintf(zText, sizeof(zText), "%d", el.Z);
            drawTextLeftFitted(dl, zText, a.x + 3.0f, a.y + 1.5f, cellW - 6.0f, ink);
        }

        const float symbolCenterY = showZ ? (a.y + kCellHeight * 0.66f)
                                          : (a.y + kCellHeight * 0.5f);
        drawTextFitted(dl, el.symbol.c_str(), a.x + cellW * 0.5f, symbolCenterY,
                       cellW - 2.0f, ink);

        if (hovered)
            ImGui::SetTooltip("%s  %s\nZ = %d   period %d   %c block\n%s",
                              el.symbol.c_str(), el.nameEn.c_str(),
                              el.Z, el.period, el.block, category.c_str());

        ImGui::PopID();
    };

    // ---------- 主表：7 周期 × 18 族 ----------
    for (int p = 1; p <= rows; ++p)
    {
        ImGui::TextDisabled("%d", p);

        for (int g = 1; g <= kTableGroups; ++g)
        {
            // 第一格从固定列宽开始，各行才能严格对齐
            if (g == 1) ImGui::SameLine(kLabelColWidth, 0.0f);
            else        ImGui::SameLine(0.0f, kCellGapWidth);

            // 第 6/7 周期第 3 列：f 区占位格「57-71」「89-103」，点击选中该系第一个元素
            if (isFBlockPlaceholder(p, g))
            {
                const int firstZ = fBlockPlaceholderFirstZ(p, g);
                ImGui::PushID(p * 100 + g);
                ImGui::InvisibleButton("##fblock", ImVec2(cellW, kCellHeight));
                const ImVec2 a       = ImGui::GetItemRectMin();
                const ImVec2 b       = ImGui::GetItemRectMax();
                const bool   hovered = ImGui::IsItemHovered();

                const char* label    = (p == 6) ? "57-71" : "89-103";
                const char* category = (p == 6) ? "lanthanide" : "actinide";
                const std::array<float, 3> c = categoryRgb(category);
                dl->AddRectFilled(a, b,
                                  ImGui::GetColorU32(ImVec4(c[0], c[1], c[2], hovered ? 0.55f : 0.35f)),
                                  3.0f);
                dl->AddRect(a, b, IM_COL32(255, 255, 255, hovered ? 140 : 60), 3.0f);

                // 5-6 个 ASCII 字符在 32 px 格里放不下，按可用宽自动缩字号
                drawTextFitted(dl, label, (a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f,
                               cellW - 3.0f, IM_COL32(235, 235, 245, 255));

                if (hovered)
                    ImGui::SetTooltip("%s  Z = %d-%d\nclick to select",
                                      (p == 6) ? "lanthanides" : "actinides",
                                      firstZ, fBlockLastZForRow(fBlockRowForZ(firstZ)));

                if (ImGui::IsItemClicked())
                {
                    if (const chemistry::ElementMeta* first = db.findByZ(firstZ))
                        atom.select(first->Z);
                }
                ImGui::PopID();
                continue;
            }

            const chemistry::ElementMeta* el = tableElementAt(db, p, g);
            if (el != nullptr)
            {
                drawElementCell(*el);
                continue;
            }

            // 位置上根本没有元素：留白，只占布局宽度
            if (!mainCellExists(p, g))
            {
                ImGui::Dummy(ImVec2(cellW, kCellHeight));
                continue;
            }

            // 真实存在但没收录：淡框占位 + 悬停说明
            ImGui::PushID(p * 100 + g);
            ImGui::InvisibleButton("##noData", ImVec2(cellW, kCellHeight));
            const ImVec2 a = ImGui::GetItemRectMin();
            const ImVec2 b = ImGui::GetItemRectMax();
            dl->AddRect(a, b, IM_COL32(130, 135, 150, 70), 3.0f);
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("period %d, group %d\nnot in database", p, g);
            ImGui::PopID();
        }
    }

    // ---------- f 区两行：镧系 57-71 / 锕系 89-103 ----------
    // 都从第 3 列起 15 格；第 1、2 列（以及第 18 列）留空，与主表列对齐。
    for (int r = kMainPeriods + 1; r <= kTableRows; ++r)
    {
        char rowLabel[8];
        std::snprintf(rowLabel, sizeof(rowLabel), "%d*", r - kFBlockRows);
        ImGui::TextDisabled("%s", rowLabel);

        for (int g = 1; g <= kTableGroups; ++g)
        {
            if (g == 1) ImGui::SameLine(kLabelColWidth, 0.0f);
            else        ImGui::SameLine(0.0f, kCellGapWidth);

            const chemistry::ElementMeta* el = tableElementAt(db, r, g);
            if (el != nullptr)
                drawElementCell(*el);
            else
                ImGui::Dummy(ImVec2(cellW, kCellHeight));
        }
    }

    // ---------- 收录统计 ----------
    // 一行小字，用来确认「数据补到哪了」：118 个元素全部收录，7 个周期 + f 区两行。
    ImGui::Spacing();
    ImGui::TextDisabled("%d elements  -  periods 1-%d  -  f-block rows 57-71 / 89-103",
                        static_cast<int>(db.elements().size()), rows);

    // ---------- 选中元素详情（D35：完整静态属性 + 氧化态按钮）----------
    ImGui::Separator();

    const chemistry::ElementMeta* sel = db.findByZ(atom.z);
    if (sel == nullptr)                    // 数据文件换过、Z 失效时兜底
        sel = &db.elements().front();

    // 可空数值统一显示 "-"（ASCII 下对应「—」，ImGui 默认字体只有 ASCII 字形）。
    const auto optText = [](const std::optional<float>& value) -> std::string
    {
        if (!value.has_value() || !std::isfinite(*value)) return "-";
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%g", static_cast<double>(*value));
        return buf;
    };
    const auto radiusText = [&](const std::optional<float>& value) -> std::string
    {
        return value.has_value() ? optText(value) + " A" : std::string("-");
    };
    const auto oxText = [](const std::vector<int>& states) -> std::string
    {
        if (states.empty()) return "-";
        std::string text;
        for (std::size_t k = 0; k < states.size(); ++k)
        {
            if (k > 0) text += ", ";
            text += std::to_string(states[k]);
        }
        return text;
    };

    ImGui::TextColored(ImVec4(0.62f, 0.85f, 1.0f, 1.0f), "%s   %s",
                       sel->symbol.c_str(), sel->nameEn.c_str());
    ImGui::Text("Z %d    mass %.3f    neutrons %d", sel->Z, sel->atomicMass, sel->neutronCount);
    ImGui::Text("period %d    group %d    block %c    %s",
                sel->period, sel->group, sel->block, db.categoryOf(*sel).c_str());
    ImGui::Text("electronegativity  %s   (Pauling)", optText(sel->electronegativity).c_str());
    ImGui::Text("covalent radius    %s", radiusText(sel->covalentRadius).c_str());
    ImGui::Text("vdw radius         %s", radiusText(sel->vdwRadius).c_str());
    ImGui::Text("oxidation states   %s", oxText(sel->commonOxidationStates).c_str());
    ImGui::Spacing();

    // 氧化态按钮：Atom + common_oxidation_states（升序去重）。
    // 选中态由 atom.charge 反查，不另存索引；+/- 改到列表外的电荷时一个都不亮。
    const std::vector<int>& oxStates = sel->commonOxidationStates;
    int currentOx = -1;   // 0 = Atom；k+1 = oxStates[k]
    if (atom.charge == 0)
    {
        currentOx = 0;
    }
    else
    {
        for (std::size_t k = 0; k < oxStates.size(); ++k)
        {
            if (oxStates[k] == atom.charge)
            {
                currentOx = static_cast<int>(k) + 1;
                break;
            }
        }
    }

    ImGui::TextDisabled("Common oxidation states (ionic schematic)");
    if (ImGui::RadioButton("Atom", currentOx == 0))
        atom.charge = 0;
    if (oxStates.empty())
    {
        ImGui::SameLine();
        ImGui::TextDisabled("(none listed)");
    }
    for (std::size_t k = 0; k < oxStates.size(); ++k)
    {
        ImGui::SameLine();
        const std::string label = chemistry::ionLabel(sel->symbol, oxStates[k]);
        if (ImGui::RadioButton(label.c_str(), currentOx == static_cast<int>(k) + 1))
            atom.charge = oxStates[k];
    }
    ImGui::Spacing();

    // 排布式、壳层、电子数全部来自引擎结果；面板只负责显示，不拼接字符串。
    // D37：中性原子取共享引擎的缓存指针（零拷贝）；只有离子才现算一份临时结果。
    chemistry::ElectronConfigResult ionValue;
    const chemistry::ElectronConfigResult* ionPtr = nullptr;
    if (atom.charge == 0)
    {
        ionPtr = engine.getCachedByZ(sel->Z);
    }
    else
    {
        ionValue = engine.computeByZ(sel->Z, atom.charge);
        ionPtr   = &ionValue;
    }
    if (ionPtr == nullptr)   // 理论上不会发生：sel 来自同一个数据库；兜底防崩溃
    {
        ionValue = engine.computeByZ(sel->Z, atom.charge);
        ionPtr   = &ionValue;
    }
    const chemistry::ElectronConfigResult& ion = *ionPtr;
    if (!ion.valid)
    {
        ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.45f, 1.0f), "invalid: %s", ion.error.c_str());
        ImGui::TextDisabled("electrons %d    charge %+d", atom.electronCount(), atom.charge);
    }
    else
    {
        if (atom.charge == 0)
        {
            ImGui::Text("electrons %d", ion.totalElectrons);
        }
        else
        {
            // 中性原子不显示 "charge +0" —— 那会让读者以为「+0」是个特殊状态
            ImGui::Text("electrons %d    charge %+d", ion.totalElectrons, atom.charge);
        }
        ImGui::TextWrapped("%s", ion.configText.c_str());

        // 填充次序和书写顺序不同时才多打一行，否则读者会以为算错了
        if (atom.charge == 0)
        {
            const std::string fill = chemistry::formatFillOrder(ion.subshells);
            if (fill != ion.configText)
                ImGui::TextDisabled("fill order  %s", fill.c_str());
        }

        // 半径 0 表示「六配位下没有可靠值」，此时不显示 ——
        // 打「0 pm」比留空更糟，读者会以为这个离子小到没有体积。
        if (const chemistry::IonInfo* info = atom.registeredIon(*sel))
        {
            if (info->radiusPm > 0.0)
                ImGui::Text("ionic radius  %g pm   (Shannon 1976, CN=6)", info->radiusPm);
        }

        // 壳层分布：和 2D 视图、3D 壳层、--dump-shells 是同一个聚合函数
        ImGui::Text("shells  %s", chemistry::formatShells(ion.shellElectrons).c_str());
    }

    // 键位就写在这里：选完元素之后最想做的三件事（看 2D、看 3D 核、换电价）
    ImGui::Separator();
    ImGui::TextDisabled("V  2D / 3D view        A  3D atom model");
    ImGui::TextDisabled("+/-  change charge     N / E  nucleus / shells");

    ImGui::PopClipRect();
}

// ============================================================
//  旧窗口 wrapper（W1 期间仍供 legacy 路径使用；内容与 drawPeriodicEditor 共用）
// ============================================================
void drawPeriodicTable(const chemistry::ElementDatabase& db,
                       const chemistry::ElectronConfigEngine& engine,
                       app::AtomState& atom,
                       PeriodicTableState& state)
{
    if (!state.visible) return;

    const ImGuiIO& io = ImGui::GetIO();

    // 窗口宽度由「屏幕能给多少」推出默认格子宽度：1280/800 下 32 px，
    // 640 下约 30 px，更窄时继续缩到 20 px 以下（只显示符号）再改用横向滚动。
    const float defaultCellW = cellWidthForDisplay(io.DisplaySize.x);
    const float winW = std::min(tableWindowWidth(defaultCellW),
                                std::max(200.0f, io.DisplaySize.x - 8.0f));

    // 默认贴着右边放，避开左侧 340px 的控制面板。
    // 屏幕太窄时（比如 Web 上的小窗口）退回到左上角，至少还能拖动。
    float posX = io.DisplaySize.x - winW - 16.0f;
    if (posX < 360.0f) posX = 10.0f;
    const float maxPosX = std::max(4.0f, io.DisplaySize.x - winW - 4.0f);
    if (posX > maxPosX) posX = maxPosX;

    ImGui::SetNextWindowPos(ImVec2(posX, 60.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(winW, 0.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowBgAlpha(0.92f);

    // 窗口被拖窄时格子跟内容区一起缩；缩到最小仍然放不下就出横向滚动条。
    if (!ImGui::Begin("Periodic Table", &state.visible, ImGuiWindowFlags_HorizontalScrollbar))
    {
        ImGui::End();
        return;
    }

    const ImVec2 contentPos = ImGui::GetCursorScreenPos();
    const ImVec2 contentAvail = ImGui::GetContentRegionAvail();
    EditorDrawEnv env;
    env.winW = io.DisplaySize.x;
    env.winH = io.DisplaySize.y;
    env.elements = &db;
    env.engine = &engine;
    env.atom = &atom;
    EditorInstanceState instance;
    const app::Rect contentRect{contentPos.x, contentPos.y,
                                std::max(0.0f, contentAvail.x), std::max(0.0f, contentAvail.y)};
    drawPeriodicEditor(contentRect, instance, env);

    ImGui::End();
}

// ============================================================
//  ASCII 版（--dump-table）
// ============================================================
void printPeriodicTableAscii(const chemistry::ElementDatabase& db)
{
    if (db.empty())
    {
        std::printf("element database is empty\n");
        return;
    }

    // 每格 4 字符宽：有元素印符号、真存在但没收录印 '.'、占位格印 '*'、不存在印空格。
    // 表头是族号，行首是周期号；f 区两行单独放在主表下面，行首 6* / 7*。
    std::printf("\n    ");
    for (int g = 1; g <= kTableGroups; ++g)
        std::printf(" %-2d ", g);
    std::printf("\n");

    const int rows = std::min(maxPeriod(db), kMainPeriods);
    for (int p = 1; p <= rows; ++p)
    {
        std::printf("%-2d  ", p);

        for (int g = 1; g <= kTableGroups; ++g)
        {
            if (isFBlockPlaceholder(p, g) && tableElementAt(db, p, g) == nullptr)
            {
                std::printf(" %-2s ", "*");
                continue;
            }

            const chemistry::ElementMeta* el = tableElementAt(db, p, g);
            if (el != nullptr)
                std::printf(" %-2s ", el->symbol.c_str());
            else if (mainCellExists(p, g))
                std::printf(" %-2s ", ".");
            else
                std::printf("    ");
        }
        std::printf("\n");
    }

    // f 区两行（只在数据里确实有 f 区元素时打印）
    bool hasFBlock = false;
    for (const chemistry::ElementMeta& e : db.elements())
    {
        if (e.block == 'f' && tableSlotOf(e).row > kMainPeriods)
        {
            hasFBlock = true;
            break;
        }
    }
    if (hasFBlock)
    {
        std::printf("\n");
        for (int r = kMainPeriods + 1; r <= kTableRows; ++r)
        {
            char rowLabel[8];
            std::snprintf(rowLabel, sizeof(rowLabel), "%d*  ", r - kFBlockRows);
            std::printf("%s", rowLabel);

            for (int g = 1; g <= kTableGroups; ++g)
            {
                const chemistry::ElementMeta* el = tableElementAt(db, r, g);
                if (el != nullptr)
                    std::printf(" %-2s ", el->symbol.c_str());
                else
                    std::printf("    ");
            }
            std::printf("\n");
        }
    }

    std::printf("\nlegend: symbol=in database   . =exists but not in database   "
                "* =f-block placeholder (6* / 7* rows below)   blank=no element there\n");
}

} // namespace ui

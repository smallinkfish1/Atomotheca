// src/ui/workspace_host.cpp
// W0 最小工作台宿主（T2-02）：验证「单全屏 NoDecoration 主窗口 + 绝对定位子区域 + 分隔条 + 区域菜单」。
// 行为范围见 docs/development/TASK_PACKAGES.md T2-02；不做主题/图标/字体/旧面板迁移。
#include "ui/workspace_host.h"

#include <imgui.h>

#include <algorithm>
#include <cstring>

namespace ui
{

namespace
{

struct PrototypeState
{
    app::AreaTree tree;            // 默认单叶 View3D（id=1）
    bool draggingSplitter = false;
    app::AreaId dragSplitId = app::kInvalidAreaId;
    char textBuffer[64] = "focus test";
};

// 文件级静态单实例：原型状态的唯一拥有者（进程内跨帧存活，不写 app_state.h 全局）。
PrototypeState g_proto;

const char* editorLabel(app::EditorType t)
{
    switch (t)
    {
    case app::EditorType::View3D:     return "3D Viewport";
    case app::EditorType::Properties: return "Properties";
    case app::EditorType::Empty:      return "Empty";
    case app::EditorType::Outliner:   return "Outliner";
    case app::EditorType::Periodic:   return "Periodic Table";
    case app::EditorType::Energy:     return "Energy Levels";
    case app::EditorType::Schematic2D:return "2D Schematic";
    case app::EditorType::Library:    return "Library";
    case app::EditorType::Output:     return "Output";
    case app::EditorType::Preferences:return "Preferences";
    case app::EditorType::Edit:       return "Edit";
    default:                          return "None";
    }
}

// 与 app/layout.cpp 相同的切分公式：用于拖动分隔条时反推父节点矩形与比例。
void splitSizes(float length, float ratio, float minSize, float& a, float& splitter, float& b)
{
    const float usable = std::max(0.0f, length - app::kSplitterSize);
    if (usable >= 2.0f * minSize)
    {
        a = minSize + (usable - 2.0f * minSize) * ratio;
        b = usable - a;
    }
    else
    {
        a = usable * ratio;
        b = usable - a;
    }
    splitter = std::min(app::kSplitterSize, std::max(0.0f, length));
}

bool findNodeRect(const app::AreaNode& node, const app::Rect& rect, app::AreaId target, app::Rect* out)
{
    if (node.id == target) { *out = rect; return true; }
    if (node.leaf) return false;
    const bool horiz = node.axis == app::SplitAxis::Horizontal;
    float a = 0.0f, s = 0.0f, b = 0.0f;
    splitSizes(horiz ? rect.w : rect.h, node.ratio, horiz ? app::kMinEditorW : app::kMinEditorH, a, s, b);
    app::Rect first, second;
    if (horiz)
    {
        first = {rect.x, rect.y, a, rect.h};
        second = {rect.x + a + s, rect.y, b, rect.h};
    }
    else
    {
        first = {rect.x, rect.y, rect.w, a};
        second = {rect.x, rect.y + a + s, rect.w, b};
    }
    return findNodeRect(*node.first, first, target, out) ||
           findNodeRect(*node.second, second, target, out);
}

// 拖动分隔条：把鼠标沿轴位置换算成 ratio 并 setRatio（clamp 由 layout 负责）。
void dragSplitter(const app::Rect& client, app::AreaId splitId, const ImVec2& mouse)
{
    const app::AreaNode* node = g_proto.tree.findNode(splitId);
    if (!node || node->leaf || !g_proto.tree.root()) return;
    app::Rect parent;
    if (!findNodeRect(*g_proto.tree.root(), client, splitId, &parent)) return;

    const bool horiz = node->axis == app::SplitAxis::Horizontal;
    const float length = horiz ? parent.w : parent.h;
    const float minSize = horiz ? app::kMinEditorW : app::kMinEditorH;
    const float usable = std::max(0.0f, length - app::kSplitterSize);
    const float along = (horiz ? mouse.x : mouse.y) - (horiz ? parent.x : parent.y) - app::kSplitterSize * 0.5f;
    float ratio = node->ratio;
    if (usable >= 2.0f * minSize)
        ratio = (along - minSize) / (usable - 2.0f * minSize);
    else if (usable > 0.0f)
        ratio = along / usable;
    g_proto.tree.setRatio(splitId, ratio);
}

void drawAreaMenu(const app::AreaNode& area)
{
    if (!ImGui::BeginPopup("##w0_area_menu")) return;
    const bool canSplit = g_proto.tree.leafCount() < app::kMaxAreas;
    // 单 View3D 策略（host 层）：从 View3D 拆出的新区域固定为 Properties。
    const app::EditorType newType = (area.editor == app::EditorType::View3D || area.editor == app::EditorType::Empty)
                                        ? app::EditorType::Properties
                                        : area.editor;
    if (ImGui::MenuItem("Split Horizontal", nullptr, false, canSplit))
        g_proto.tree.split(area.id, app::SplitAxis::Horizontal, newType);
    if (ImGui::MenuItem("Split Vertical", nullptr, false, canSplit))
        g_proto.tree.split(area.id, app::SplitAxis::Vertical, newType);
    ImGui::Separator();
    if (ImGui::MenuItem("Close Area", nullptr, false, g_proto.tree.leafCount() > 1))
        g_proto.tree.close(area.id);
    ImGui::EndPopup();
}

} // namespace

bool drawWorkspacePrototype(app::Rect* outViewport)
{
    bool hasViewport = false;

    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(vp->Pos);
    ImGui::SetNextWindowSize(vp->Size);
    ImGui::SetNextWindowBgAlpha(1.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    const ImGuiWindowFlags hostFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                                       ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings |
                                       ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNav;
    const bool hostOpen = ImGui::Begin("##w0_host", nullptr, hostFlags);
    ImGui::PopStyleVar(3);
    if (!hostOpen)
    {
        ImGui::End();
        return false;
    }

    // 顶部 28 px 顶栏（文字占位，W1 再换成菜单/工作区标签）。
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 5.0f));
    ImGui::BeginChild("##w0_topbar", ImVec2(0.0f, 28.0f), false, ImGuiWindowFlags_NoScrollbar);
    ImGui::TextUnformatted("Atomotheca   W0 prototype   (--w0-prototype)");
    ImGui::EndChild();
    ImGui::PopStyleVar();

    // 主体：用 layout 纯逻辑把剩余区域切成叶子卡片。
    const ImVec2 bodyPos = ImGui::GetCursorScreenPos();
    const ImVec2 bodyAvail = ImGui::GetContentRegionAvail();
    const app::Rect client{bodyPos.x, bodyPos.y, std::max(0.0f, bodyAvail.x), std::max(0.0f, bodyAvail.y)};
    const app::LayoutRects rects = app::computeRects(g_proto.tree, client);

    bool treeChanged = false;
    for (const app::AreaRect& ar : rects.areas)
    {
        const app::AreaNode* node = g_proto.tree.findArea(ar.id);
        if (!node) continue;
        const app::EditorType ed = node->editor;

        ImGui::SetCursorScreenPos(ImVec2(ar.rect.x, ar.rect.y));
        ImGui::PushID(static_cast<int>(ar.id));
        const ImGuiWindowFlags areaFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
        ImGui::BeginChild("##w0_area", ImVec2(ar.rect.w, ar.rect.h), true, areaFlags);

        // 区域头：编辑器名 + 菜单按钮（Split / Close）。
        ImGui::TextUnformatted(editorLabel(ed));
        ImGui::SameLine();
        if (ImGui::SmallButton("Menu")) ImGui::OpenPopup("##w0_area_menu");
        drawAreaMenu(*node);
        ImGui::Separator();

        if (ed == app::EditorType::View3D)
        {
            const ImVec2 p = ImGui::GetCursorScreenPos();
            const ImVec2 a = ImGui::GetContentRegionAvail();
            if (a.x > 0.0f && a.y > 0.0f)
            {
                hasViewport = true;
                if (outViewport) *outViewport = {p.x, p.y, a.x, a.y};
            }
            ImGui::TextUnformatted("3D Viewport placeholder (GL scene comes in T2-03)");
        }
        else if (ed == app::EditorType::Properties)
        {
            ImGui::TextUnformatted("Properties (placeholder)");
            ImGui::InputText("##w0_text", g_proto.textBuffer, sizeof(g_proto.textBuffer));
            ImGui::TextUnformatted("Temporary InputText for focus isolation test.");
        }
        else
        {
            ImGui::TextUnformatted("(empty area)");
        }

        // 区分「本帧菜单改了树」：叶子数或 id 集合变化时下一帧重算，不继续画旧 rects。
        if (g_proto.tree.findArea(ar.id) != node) treeChanged = true;

        ImGui::EndChild();
        ImGui::PopID();
        if (treeChanged) break;
    }

    if (!treeChanged)
    {
        // 分隔条：4 px 间隙里放 InvisibleButton 接收拖动。
        for (const app::SplitterRect& sp : rects.splitters)
        {
            const app::AreaNode* sn = g_proto.tree.findNode(sp.id);
            if (!sn || sn->leaf) continue;
            ImGui::SetCursorScreenPos(ImVec2(sp.rect.x, sp.rect.y));
            ImGui::PushID(static_cast<int>(sp.id) + 100000);
            ImGui::InvisibleButton("##w0_splitter", ImVec2(sp.rect.w, sp.rect.h));
            const bool hovered = ImGui::IsItemHovered();
            const bool active = ImGui::IsItemActive();
            if (hovered || active)
                ImGui::SetMouseCursor(sn->axis == app::SplitAxis::Horizontal ? ImGuiMouseCursor_ResizeEW
                                                                              : ImGuiMouseCursor_ResizeNS);
            if (ImGui::IsItemActivated())
            {
                g_proto.draggingSplitter = true;
                g_proto.dragSplitId = sp.id;
            }
            if (g_proto.draggingSplitter && g_proto.dragSplitId == sp.id)
            {
                if (active)
                    dragSplitter(client, sp.id, ImGui::GetIO().MousePos);
                else
                {
                    g_proto.draggingSplitter = false;
                    g_proto.dragSplitId = app::kInvalidAreaId;
                }
            }
            ImGui::PopID();
        }
    }

    // 原型模式由宿主接管键盘：压住冻结 input.cpp 的旧快捷键（InputText 仍照常收字符）。
    // ImGui 在下一帧 NewFrame 前不会重算该值，GLFW 回调读到的就是这里写入的 true。
    ImGui::GetIO().WantCaptureKeyboard = true;

    ImGui::End();
    return hasViewport;
}

} // namespace ui

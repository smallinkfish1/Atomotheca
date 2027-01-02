// src/ui/workspace_host.cpp
// W0 最小工作台宿主（T2-02）：验证「单全屏 NoDecoration 主窗口 + 绝对定位子区域 + 分隔条 + 区域菜单」。
// 行为范围见 docs/development/TASK_PACKAGES.md T2-02；不做主题/图标/字体/旧面板迁移。
#include "ui/workspace_host.h"

#include "app/app_state.h"
#include "app/camera.h"
#include "app/scene.h"
#include "picking.h"
#include "ui/viewport_rect.h"

#include <imgui.h>

#include <algorithm>
#include <cstring>

namespace ui
{

namespace
{

struct PrototypeState
{
    app::AreaTree tree;            // 默认两栏：左 3D Viewport（约 60%）+ 右 Properties 占位
    bool draggingSplitter = false;
    app::AreaId dragSplitId = app::kInvalidAreaId;
    bool menuOpen = false;         // 本帧是否打开着区域菜单（打开时视口输入不生效）
    bool hasViewport = false;
    app::Rect viewportRect{};      // 本帧 View3D 内容矩形（逻辑像素，屏幕坐标）
    bool lmbCandidate = false;     // 左键在视口内按下，等待抬起判定点击/拖动
    ImVec2 lmbPress{0.0f, 0.0f};
    char textBuffer[64] = "focus test";

    // T2-02 初版漏了默认双栏（只有单叶 View3D，右侧 Properties/InputText 看不到）。
    // W0 验收反馈后修正：默认拆成 左 View3D + 右 Properties，比例 0.6。
    PrototypeState()
    {
        const app::AreaId right = tree.split(1, app::SplitAxis::Horizontal, app::EditorType::Properties);
        (void)right;
        if (const app::AreaNode* root = tree.root())
            tree.setRatio(root->id, 0.6f);
    }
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

// 视口内左键拾取：与旧 input.cpp 的 doPick 同语义，但用视口局部坐标与视口宽高比投影。
void hostPick(const app::Rect& vp, float localX, float localY, bool additive)
{
    if (vp.w <= 0.0f || vp.h <= 0.0f) return;
    if (g_app.molecule.atoms.empty()) return;
    if (scene::moleculeHidden()) return;

    const float aspect = vp.w / vp.h;
    const glm::mat4 view = camera::viewAt(camera::position());
    const glm::mat4 projection = camera::projection(aspect);
    const picking::Ray ray = picking::makeRay(localX, localY, vp.w, vp.h, view, projection);

    int   hitIndex = -1;
    float nearestT = 1e30f;
    for (int i = 0; i < static_cast<int>(g_app.molecule.atoms.size()); ++i)
    {
        const Atom& atom = g_app.molecule.atoms[i];
        const float t = picking::raySphere(ray, scene::atomWorldPos(atom), scene::displayRadius(atom));
        if (t > 0.0f && t < nearestT)
        {
            nearestT = t;
            hitIndex = i;
        }
    }
    if (hitIndex < 0)
    {
        if (!additive) g_selected.clear();
        return;
    }
    if (!additive)
    {
        g_selected.clear();
        g_selected.push_back(hitIndex);
        return;
    }
    auto it = std::find(g_selected.begin(), g_selected.end(), hitIndex);
    if (it != g_selected.end())
        g_selected.erase(it);
    else
    {
        if (g_selected.size() >= MAX_SELECTION)
            g_selected.erase(g_selected.begin());
        g_selected.push_back(hitIndex);
    }
}

// 视口输入路由（仅原型、鼠标在 View3D 矩形内且不在拖分隔条/菜单弹窗时生效）。
// 旧 input.cpp 的回调被 WantCaptureMouse / WantCaptureKeyboard 压住，视口交互全部走 ImGui IO。
void handleViewportInput()
{
    if (!g_proto.hasViewport)
    {
        g_proto.lmbCandidate = false;
        return;
    }
    if (g_proto.draggingSplitter || g_proto.menuOpen)
    {
        g_proto.lmbCandidate = false;
        return;
    }
    ImGuiIO& io = ImGui::GetIO();
    const app::Rect vp = g_proto.viewportRect;
    float lx = 0.0f, ly = 0.0f;
    const bool inside = viewportLocalPoint(vp, io.MousePos.x, io.MousePos.y, &lx, &ly);

    // 中键拖动环绕：与旧 mouse_callback 的符号一致（x 右移增 yaw，y 上移增 pitch）。
    if (inside && ImGui::IsMouseDown(ImGuiMouseButton_Middle))
    {
        g_yaw   += io.MouseDelta.x * SENSITIVITY;
        g_pitch += -io.MouseDelta.y * SENSITIVITY;
        g_pitch = std::clamp(g_pitch, -PITCH_LIMIT, PITCH_LIMIT);
    }
    // 滚轮缩放：沿用旧 scroll_callback 的 0.12 系数与 g_radiusMin/Max。
    if (inside && io.MouseWheel != 0.0f)
    {
        g_radius *= (1.0f - io.MouseWheel * 0.12f);
        g_radius = std::clamp(g_radius, g_radiusMin, g_radiusMax);
    }
    // 左键点击拾取：按下与抬起都在视口内、位移 <= CLICK_THRESHOLD 才算点击（拖动不算）。
    if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
    {
        g_proto.lmbCandidate = inside;
        g_proto.lmbPress = io.MousePos;
    }
    if (ImGui::IsMouseReleased(ImGuiMouseButton_Left) && g_proto.lmbCandidate)
    {
        g_proto.lmbCandidate = false;
        const float dx = io.MousePos.x - g_proto.lmbPress.x;
        const float dy = io.MousePos.y - g_proto.lmbPress.y;
        if (inside && dx * dx + dy * dy <= CLICK_THRESHOLD * CLICK_THRESHOLD)
            hostPick(vp, lx, ly, io.KeyShift);
    }
}

void drawAreaMenu(const app::AreaNode& area)
{
    if (!ImGui::BeginPopup("##w0_area_menu")) return;
    g_proto.menuOpen = true;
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
    g_proto.menuOpen = false;
    g_proto.hasViewport = false;

    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(vp->Pos);
    ImGui::SetNextWindowSize(vp->Size);
    // 宿主窗口底色透明：3D 场景先画在帧缓冲里，再叠 ImGui；若不透明会把视口区盖掉。
    // 区域子窗口各自带不透明 ChildBg，3D 区域的 ChildBg 单独设为透明。
    ImGui::SetNextWindowBgAlpha(0.0f);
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
        // View3D 子窗口背景透明，露出下面的 3D 场景（其余编辑器的 ChildBg 保持不透明）。
        if (ed == app::EditorType::View3D)
            ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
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
                g_proto.hasViewport = true;
                g_proto.viewportRect = {p.x, p.y, a.x, a.y};
                if (outViewport) *outViewport = g_proto.viewportRect;
            }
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
        if (ed == app::EditorType::View3D)
            ImGui::PopStyleColor();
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

    if (!treeChanged)
        handleViewportInput();

    // 原型模式由宿主接管键盘：压住冻结 input.cpp 的旧快捷键（InputText 仍照常收字符）。
    // ImGui 在下一帧 NewFrame 前不会重算该值，GLFW 回调读到的就是这里写入的 true。
    // 菜单/弹窗/InputText 的 Esc 由 ImGui 自己处理（关弹窗/退焦点），不会关窗口。
    ImGui::GetIO().WantCaptureKeyboard = true;

    ImGui::End();
    return hasViewport;
}

} // namespace ui

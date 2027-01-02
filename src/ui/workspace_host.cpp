// src/ui/workspace_host.cpp
// W1-04：完整工作台宿主。
// 依赖 ui/workspace_model（工作区/区域/实例状态）、ui/editor_registry（编辑器元数据与绘制分派）、
// ui/theme_min（最小 6 色主题）、ui/viewport_rect（视口局部坐标）。
// 3D 场景本体仍由 main 的 render::drawView 绘制；这里只负责 ImGui 壳、区域菜单与视口输入路由。
#include "ui/workspace_host.h"

#include "app/app_state.h"
#include "app/camera.h"
#include "app/scene.h"
#include "picking.h"
#include "orbital/cloud.h"
#include "ui/atom_view_2d.h"
#include "ui/cloud_panel.h"
#include "ui/control_panel.h"
#include "ui/editor_registry.h"
#include "ui/energy_diagram.h"
#include "ui/library_editor.h"
#include "ui/orbital_panel.h"
#include "ui/periodic_table.h"
#include "ui/splash.h"
#include "ui/theme_min.h"
#include "ui/viewport_rect.h"
#include "ui/workspace_model.h"

#include <imgui.h>

#include <algorithm>
#include <cstring>

namespace ui
{

namespace
{

struct HostState
{
    WorkspaceModel model;          // 3 个工作区 + 预留 Edit；每区 tree + instances
    bool draggingSplitter = false;
    app::AreaId dragSplitId = app::kInvalidAreaId;
    bool menuOpen = false;         // 本帧是否打开着区域菜单（打开时视口输入不生效）
    bool hasViewport = false;
    app::Rect viewportRect{};      // 本帧 View3D 内容矩形（逻辑像素，屏幕坐标）
    bool lmbCandidate = false;     // 左键在视口内按下，等待抬起判定点击/拖动
    ImVec2 lmbPress{0.0f, 0.0f};
    bool mmbCandidate = false;     // 中键必须从视口内按下才环绕（防止别处按住拖进来误转）
    bool splashInitialized = false; // W1-10：启动首帧按参数决定是否打开 Splash
    bool splashOpen = false;

    // W1-09：三工作区预置布局由 workspace_model 提供（Atom: View3D 0.65 + Properties 等）。
    HostState()
    {
        model.applyPresetLayouts();
        // W1-05..W1-07：已迁移编辑器的绘制入口绑定到 registry 表（其余仍为 nullptr → 占位）。
        setEditorDrawFn(app::EditorType::Periodic, &drawPeriodicEditor);
        setEditorDrawFn(app::EditorType::Energy, &drawEnergyEditor);
        setEditorDrawFn(app::EditorType::Properties, &drawPropertiesEditor);
        setEditorDrawFn(app::EditorType::Schematic2D, &drawSchematic2DEditor);
        setEditorDrawFn(app::EditorType::Library, &drawLibraryEditor);
        // 注：Orbital / Cloud 不是独立 EditorType（固定 10 类之内无此项），
        // 它们是 Properties 内的区块（drawOrbitalBlock / drawCloudBlock）；
        // drawOrbitalEditor / drawCloudEditor 留给 W2 的 Properties 分页复用。
    }
};

// 文件级静态单实例：宿主状态的唯一拥有者（进程内跨帧存活，不写 app_state.h 全局）。
HostState g_host;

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
void dragSplitter(WorkspaceState& ws, const app::Rect& client, app::AreaId splitId, const ImVec2& mouse)
{
    const app::AreaNode* node = ws.tree.findNode(splitId);
    if (!node || node->leaf || !ws.tree.root()) return;
    app::Rect parent;
    if (!findNodeRect(*ws.tree.root(), client, splitId, &parent)) return;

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
    ws.tree.setRatio(splitId, ratio);
}

// 供菜单灰显：目标叶子的兄弟是否也是叶子（Join Areas 仅此时可用，与 AreaTree::join 语义一致）。
bool isJoinableSibling(const app::AreaNode* node, app::AreaId target)
{
    if (!node || node->leaf) return false;
    if (node->first && node->first->leaf && node->first->id == target)
        return node->second && node->second->leaf;
    if (node->second && node->second->leaf && node->second->id == target)
        return node->first && node->first->leaf;
    return isJoinableSibling(node->first.get(), target) ||
           isJoinableSibling(node->second.get(), target);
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

// 视口输入路由（鼠标在 View3D 矩形内且不在拖分隔条/菜单弹窗时生效）。
// 旧 input.cpp 的回调被 WantCaptureMouse / WantCaptureKeyboard 压住，视口交互全部走 ImGui IO。
void handleViewportInput()
{
    if (!g_host.hasViewport)
    {
        g_host.lmbCandidate = false;
        g_host.mmbCandidate = false;
        return;
    }
    if (g_host.draggingSplitter || g_host.menuOpen)
    {
        g_host.lmbCandidate = false;
        g_host.mmbCandidate = false;
        return;
    }
    ImGuiIO& io = ImGui::GetIO();
    const app::Rect vp = g_host.viewportRect;
    float lx = 0.0f, ly = 0.0f;
    const bool inside = viewportLocalPoint(vp, io.MousePos.x, io.MousePos.y, &lx, &ly);

    // 中键拖动环绕：必须从视口内按下；符号与旧 mouse_callback 一致（x 右移增 yaw，y 上移增 pitch）。
    if (ImGui::IsMouseClicked(ImGuiMouseButton_Middle))
        g_host.mmbCandidate = inside;
    if (!ImGui::IsMouseDown(ImGuiMouseButton_Middle))
        g_host.mmbCandidate = false;
    if (inside && g_host.mmbCandidate && ImGui::IsMouseDown(ImGuiMouseButton_Middle))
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
        g_host.lmbCandidate = inside;
        g_host.lmbPress = io.MousePos;
    }
    if (ImGui::IsMouseReleased(ImGuiMouseButton_Left) && g_host.lmbCandidate)
    {
        g_host.lmbCandidate = false;
        const float dx = io.MousePos.x - g_host.lmbPress.x;
        const float dy = io.MousePos.y - g_host.lmbPress.y;
        if (inside && dx * dx + dy * dy <= CLICK_THRESHOLD * CLICK_THRESHOLD)
            hostPick(vp, lx, ly, io.KeyShift);
    }
}

// 区域菜单：Split / Join / Change Editor / Close。树变更时置 changed=true（本帧停止画旧 rects）。
// 用值参数（areaId / areaEditor）而不是节点指针：菜单项改树会销毁/改写节点，避免悬空引用。
void drawAreaMenu(app::AreaId areaId, app::EditorType areaEditor, bool& changed)
{
    if (!ImGui::BeginPopup("##area_menu")) return;
    g_host.menuOpen = true;
    WorkspaceModel& model = g_host.model;

    const bool canSplit = model.leafCount() < app::kMaxAreas;
    // 单 View3D 策略（host 层）：从 View3D / Empty 拆出的新区域固定为 Properties；
    // 其他编辑器拆出同类型实例（Q8：除 View3D 外允许多实例）。
    const app::EditorType splitType = (areaEditor == app::EditorType::View3D ||
                                       areaEditor == app::EditorType::Empty)
                                          ? app::EditorType::Properties
                                          : areaEditor;
    if (ImGui::MenuItem("Split Horizontal", nullptr, false, canSplit))
    {
        const app::AreaId fresh = model.split(areaId, app::SplitAxis::Horizontal, splitType);
        if (fresh != app::kInvalidAreaId)
        {
            model.setActiveArea(fresh);
            changed = true;
        }
    }
    if (!changed && ImGui::MenuItem("Split Vertical", nullptr, false, canSplit))
    {
        const app::AreaId fresh = model.split(areaId, app::SplitAxis::Vertical, splitType);
        if (fresh != app::kInvalidAreaId)
        {
            model.setActiveArea(fresh);
            changed = true;
        }
    }
    ImGui::Separator();

    const bool canJoin = !changed && isJoinableSibling(model.current().tree.root(), areaId);
    if (ImGui::MenuItem("Join Areas", nullptr, false, canJoin))
    {
        if (model.join(areaId)) changed = true;
    }

    if (!changed && ImGui::BeginMenu("Change Editor"))
    {
        const EditorMeta* table = editorTable();
        const app::AreaId existingView = model.findView3D();
        for (int i = 0; i < kEditorKindCount; ++i)
        {
            const EditorMeta& meta = table[i];
            if (!meta.available)
            {
                // Edit 预留（阶段 G）：灰显不可选。
                ImGui::MenuItem(meta.name, nullptr, false, false);
                continue;
            }
            // 单 View3D 策略：当前工作区已有别的 View3D 叶子时，本区域不可切到 View3D。
            const bool isView = meta.type == app::EditorType::View3D;
            const bool anotherView = isView && existingView != app::kInvalidAreaId && existingView != areaId;
            const bool isCurrent = areaEditor == meta.type;
            if (!changed && ImGui::MenuItem(meta.name, nullptr, isCurrent, !anotherView && !isCurrent))
            {
                if (model.setEditorType(areaId, meta.type)) changed = true;
            }
        }
        ImGui::EndMenu();
    }
    ImGui::Separator();

    if (!changed && ImGui::MenuItem("Close Area", nullptr, false, model.leafCount() > 1))
    {
        if (model.close(areaId)) changed = true;
    }
    ImGui::EndPopup();
}

// 顶栏：Atomotheca + 工作区标签（Atom / Periodic / Energy 可切，Edit 灰显）。
void drawTopBar()
{
    WorkspaceModel& model = g_host.model;
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 4.0f));
    ImGui::BeginChild("##topbar", ImVec2(0.0f, 28.0f), false, ImGuiWindowFlags_NoScrollbar);
    ImGui::TextUnformatted("Atomotheca");
    for (int i = 0; i < kWorkspaceCount; ++i)
    {
        const WorkspaceId id = static_cast<WorkspaceId>(i);
        ImGui::SameLine();
        const bool enabled = isWorkspaceEnabled(id);
        if (!enabled) ImGui::BeginDisabled();
        const char* name = workspaceName(id);
        const bool selected = model.currentWorkspace() == id;
        const float width = ImGui::CalcTextSize(name).x + 14.0f;
        if (ImGui::Selectable(name, selected, 0, ImVec2(width, 0.0f)))
        {
            if (enabled) model.switchWorkspace(id);
        }
        if (!enabled) ImGui::EndDisabled();
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();
}

} // namespace

bool drawWorkspaceHost(app::Rect* outViewport, const orbital::CloudStats* cloudStats,
                       bool showSplashOnStart)
{
    if (!g_host.splashInitialized)
    {
        g_host.splashInitialized = true;
        g_host.splashOpen = showSplashOnStart;
    }

    bool hasViewport = false;
    g_host.menuOpen = false;
    g_host.hasViewport = false;

    WorkspaceModel& model = g_host.model;
    WorkspaceState& ws = model.current();

    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(vp->Pos);
    ImGui::SetNextWindowSize(vp->Size);
    // 宿主窗口底色透明：3D 场景先画在帧缓冲里，再叠 ImGui；若不透明会把视口区盖掉。
    // 区域子窗口各自带不透明面板底色，View3D 子窗口单独设为透明。
    ImGui::SetNextWindowBgAlpha(0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    const ImGuiWindowFlags hostFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                                       ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings |
                                       ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNav;
    const bool hostOpen = ImGui::Begin("##w1_host", nullptr, hostFlags);
    ImGui::PopStyleVar(3);
    if (!hostOpen)
    {
        ImGui::End();
        return false;
    }

    drawTopBar();

    // 主体：用 layout 纯逻辑把剩余区域切成叶子卡片。
    const ImVec2 bodyPos = ImGui::GetCursorScreenPos();
    const ImVec2 bodyAvail = ImGui::GetContentRegionAvail();
    const app::Rect client{bodyPos.x, bodyPos.y, std::max(0.0f, bodyAvail.x), std::max(0.0f, bodyAvail.y)};
    const app::LayoutRects rects = app::computeRects(ws.tree, client);

    EditorDrawEnv env;
    env.winW = bodyAvail.x;
    env.winH = bodyAvail.y;
    const ImGuiIO& io = ImGui::GetIO();
    env.uiScale = (io.DisplayFramebufferScale.x > 0.0f) ? io.DisplayFramebufferScale.x : 1.0f;
    // W1-05..W1-07：共享会话数据指针（从 app_state 取，不新增全局）+ 渲染层云统计。
    env.elements = &g_elements;
    env.engine = &g_configEngine;
    env.atom = &g_atom;
    env.cloudStats = cloudStats;

    bool treeChanged = false;
    for (const app::AreaRect& ar : rects.areas)
    {
        const app::AreaNode* node = ws.tree.findArea(ar.id);
        if (!node) continue;
        // 后面菜单可能改树（split 会原地改写节点、close 会销毁节点），所以先把值拷出来。
        const app::AreaId areaId = ar.id;
        const app::EditorType ed = node->editor;
        const EditorMeta* meta = editorMeta(ed);
        const bool isActive = model.activeArea() == ar.id;

        ImGui::SetCursorScreenPos(ImVec2(ar.rect.x, ar.rect.y));
        ImGui::PushID(static_cast<int>(ar.id));
        const ImGuiWindowFlags areaFlags = (ed == app::EditorType::View3D)
                                               ? (ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)
                                               : 0;
        if (ed == app::EditorType::View3D)
        {
            // View3D 子窗口背景透明，露出下面的 3D 场景。
            ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        }
        else
        {
            ImGui::PushStyleColor(ImGuiCol_ChildBg,
                                  ImVec4(kThemeMin.panel.r, kThemeMin.panel.g, kThemeMin.panel.b, 1.0f));
        }
        if (isActive)
            ImGui::PushStyleColor(ImGuiCol_Border,
                                  ImVec4(kThemeMin.selected.r, kThemeMin.selected.g, kThemeMin.selected.b, 1.0f));
        ImGui::BeginChild("##area", ImVec2(ar.rect.w, ar.rect.h), true, areaFlags);

        // 区域头：Menu 按钮 + 编辑器名（Selectable 显示活动态，点击激活区域）。
        if (ImGui::SmallButton("Menu"))
        {
            ImGui::OpenPopup("##area_menu");
            model.setActiveArea(ar.id);
        }
        ImGui::SameLine();
        const char* areaName = meta ? meta->name : "Empty";
        if (ImGui::Selectable(areaName, isActive, 0, ImVec2(0.0f, 0.0f)))
            model.setActiveArea(ar.id);
        drawAreaMenu(areaId, ed, treeChanged);
        ImGui::Separator();

        // 本帧菜单改了树：不再画旧 rects 下的内容（下一帧重算）；也不碰可能已失效的节点。
        if (!treeChanged)
        {
            // 区域内容：View3D 记录内容矩形（3D 由 main 的 render::drawView 画）；
            // 其余编辑器优先走 editor_registry 的绘制入口，未迁移（nullptr）时画占位。
            if (ed == app::EditorType::View3D)
            {
                const ImVec2 p = ImGui::GetCursorScreenPos();
                const ImVec2 a = ImGui::GetContentRegionAvail();
                if (a.x > 0.0f && a.y > 0.0f)
                {
                    const bool firstView = !hasViewport;
                    hasViewport = true;
                    g_host.hasViewport = true;
                    g_host.viewportRect = {p.x, p.y, a.x, a.y};
                    // 多个 View3D（模型允许、host UI 不允许）时以活动区域为准。
                    if (outViewport && (isActive || firstView)) *outViewport = g_host.viewportRect;
                }
            }
            else if (EditorInstanceState* inst = model.instance(areaId))
            {
                const EditorDrawFn draw = editorDrawFn(ed);
                if (draw)
                {
                    const ImVec2 p = ImGui::GetCursorScreenPos();
                    const ImVec2 a = ImGui::GetContentRegionAvail();
                    const app::Rect content{p.x, p.y, std::max(0.0f, a.x), std::max(0.0f, a.y)};
                    draw(content, *inst, env);
                }
                else
                {
                    ImGui::TextUnformatted("(placeholder)");
                }
            }
            else
            {
                ImGui::TextUnformatted("(empty area)");
            }
            if (ws.tree.findArea(areaId) == nullptr) treeChanged = true;
        }

        ImGui::EndChild();
        if (isActive) ImGui::PopStyleColor();
        ImGui::PopStyleColor();   // ChildBg
        ImGui::PopID();
        if (treeChanged) break;
    }

    if (!treeChanged)
    {
        // 分隔条：4 px 间隙里放 InvisibleButton 接收拖动。
        for (const app::SplitterRect& sp : rects.splitters)
        {
            const app::AreaNode* sn = ws.tree.findNode(sp.id);
            if (!sn || sn->leaf) continue;
            ImGui::SetCursorScreenPos(ImVec2(sp.rect.x, sp.rect.y));
            ImGui::PushID(static_cast<int>(sp.id) + 100000);
            ImGui::InvisibleButton("##splitter", ImVec2(sp.rect.w, sp.rect.h));
            const bool hovered = ImGui::IsItemHovered();
            const bool active = ImGui::IsItemActive();
            if (hovered || active)
                ImGui::SetMouseCursor(sn->axis == app::SplitAxis::Horizontal ? ImGuiMouseCursor_ResizeEW
                                                                              : ImGuiMouseCursor_ResizeNS);
            if (ImGui::IsItemActivated())
            {
                g_host.draggingSplitter = true;
                g_host.dragSplitId = sp.id;
            }
            if (g_host.draggingSplitter && g_host.dragSplitId == sp.id)
            {
                if (active)
                    dragSplitter(ws, client, sp.id, ImGui::GetIO().MousePos);
                else
                {
                    g_host.draggingSplitter = false;
                    g_host.dragSplitId = app::kInvalidAreaId;
                }
            }
            ImGui::PopID();
        }
    }

    if (!treeChanged && !g_host.splashOpen)
        handleViewportInput();

    // 工作台由宿主接管键盘：压住冻结 input.cpp 的旧快捷键（InputText 仍照常收字符）。
    // ImGui 在下一帧 NewFrame 前不会重算该值，GLFW 回调读到的就是这里写入的 true。
    // 菜单/弹窗/InputText 的 Esc 由 ImGui 自己处理（关弹窗/退焦点），不会关窗口。
    ImGui::GetIO().WantCaptureKeyboard = true;

    ImGui::End();

    // W1-10：Splash 浮层最后画（在最上层）；打开期间不响应视口输入。
    if (g_host.splashOpen)
    {
        const app::Rect windowRect{vp->Pos.x, vp->Pos.y, vp->Size.x, vp->Size.y};
        if (!drawSplashOverlay(windowRect))
            g_host.splashOpen = false;
    }
    return hasViewport;
}

} // namespace ui

// tests/test_workspace_model.cpp
// W1-02：ui/workspace_model 工作区模型的无窗口单测（CTest 组 workspace）。
// 只链 src/ui/workspace_model.cpp + src/app/layout.cpp，不链 ImGui / GLFW / glad / GL。
#include "ui/workspace_model.h"
#include "check.h"

#include <string>

namespace
{

using app::AreaId;
using app::EditorType;
using app::SplitAxis;
using ui::WorkspaceId;
using ui::WorkspaceModel;
using ui::WorkspaceState;

constexpr WorkspaceId W_ATOM = WorkspaceId::Atom;
constexpr WorkspaceId W_PERIODIC = WorkspaceId::Periodic;
constexpr WorkspaceId W_ENERGY = WorkspaceId::Energy;
constexpr WorkspaceId W_EDIT = WorkspaceId::Edit;

void testDefaults()
{
    WorkspaceModel m;
    CHECK(m.checkInvariants());
    CHECK(m.currentWorkspace() == W_ATOM);
    CHECK_EQ(static_cast<int>(ui::kWorkspaceCount), 4);
    CHECK_EQ(ui::kActiveWorkspaceCount, 3);

    CHECK(std::string(ui::workspaceName(W_ATOM)) == "Atom");
    CHECK(std::string(ui::workspaceName(W_PERIODIC)) == "Periodic");
    CHECK(std::string(ui::workspaceName(W_ENERGY)) == "Energy");
    CHECK(std::string(ui::workspaceName(W_EDIT)) == "Edit");

    CHECK(ui::isWorkspaceEnabled(W_ATOM));
    CHECK(ui::isWorkspaceEnabled(W_PERIODIC));
    CHECK(ui::isWorkspaceEnabled(W_ENERGY));
    CHECK(!ui::isWorkspaceEnabled(W_EDIT));

    CHECK(ui::defaultWorkspaceEditor(W_ATOM) == EditorType::View3D);
    CHECK(ui::defaultWorkspaceEditor(W_PERIODIC) == EditorType::Periodic);
    CHECK(ui::defaultWorkspaceEditor(W_ENERGY) == EditorType::Energy);
    CHECK(ui::defaultWorkspaceEditor(W_EDIT) == EditorType::Empty);

    // 每个工作区：单叶、id=1、active=1、类型 = 各自默认；实例与叶子一一对应。
    for (int i = 0; i < ui::kWorkspaceCount; ++i)
    {
        const WorkspaceId id = static_cast<WorkspaceId>(i);
        const WorkspaceState& ws = m.workspace(id);
        CHECK(ws.tree.root() != nullptr);
        CHECK(ws.tree.root()->leaf);
        CHECK_EQ(ws.tree.leafCount(), 1);
        CHECK_EQ(ws.tree.activeAreaId(), AreaId{1});
        CHECK(ws.tree.root()->editor == ui::defaultWorkspaceEditor(id));
        CHECK_EQ(static_cast<int>(ws.instances.size()), 1);
        CHECK(ws.instances.count(1) == 1);
        CHECK(ws.instances.at(1).type == ui::defaultWorkspaceEditor(id));
    }
    CHECK(m.instance(1) != nullptr);
    if (const ui::EditorInstanceState* st = m.instance(1))
        CHECK(st->type == EditorType::View3D);
    CHECK(m.instance(9999) == nullptr);
    CHECK_EQ(m.leafCount(), 1);
    CHECK_EQ(m.activeArea(), AreaId{1});
    CHECK_EQ(m.findView3D(), AreaId{1});
    CHECK(m.outputLog().empty());
}

void testSwitchWorkspace()
{
    WorkspaceModel m;

    // Atom：拆成两叶、改右叶类型、改实例状态、active 指向右叶。
    const AreaId right = m.split(1, SplitAxis::Horizontal, EditorType::Properties);
    CHECK(right != app::kInvalidAreaId);
    CHECK(m.setEditorType(right, EditorType::Output));
    CHECK(m.instance(right) != nullptr);
    if (ui::EditorInstanceState* st = m.instance(right))
    {
        st->propertiesTab = 2;
        st->scrollY = 5.0f;
    }
    CHECK(m.setActiveArea(right));
    CHECK_EQ(m.activeArea(), right);

    // 切到 Periodic：应是独立默认状态（单叶 Periodic）。
    CHECK(m.switchWorkspace(W_PERIODIC));
    CHECK(m.currentWorkspace() == W_PERIODIC);
    CHECK_EQ(m.leafCount(), 1);
    CHECK_EQ(m.activeArea(), AreaId{1});
    CHECK(m.instance(1) != nullptr);
    if (const ui::EditorInstanceState* st = m.instance(1))
        CHECK(st->type == EditorType::Periodic);
    CHECK(m.instance(right) == nullptr);   // Atom 的实例不在 Periodic 里
    const AreaId pright = m.split(1, SplitAxis::Vertical, EditorType::Properties);
    CHECK(pright != app::kInvalidAreaId);
    CHECK(m.setActiveArea(pright));
    if (ui::EditorInstanceState* st = m.instance(pright))
        st->scrollY = 7.0f;

    // Edit 预留：拒绝切换，current 不变。
    CHECK(!m.switchWorkspace(W_EDIT));
    CHECK(m.currentWorkspace() == W_PERIODIC);

    // 切回 Atom：树 / 实例 / active 原样保留。
    CHECK(m.switchWorkspace(W_ATOM));
    CHECK_EQ(m.leafCount(), 2);
    CHECK_EQ(m.activeArea(), right);
    CHECK(m.instance(right) != nullptr);
    if (const ui::EditorInstanceState* st = m.instance(right))
    {
        CHECK(st->type == EditorType::Output);
        CHECK_EQ(st->propertiesTab, 2);
        CHECK_NEAR(st->scrollY, 5.0f, 1e-6);
    }
    CHECK(m.instance(1) != nullptr);
    CHECK(m.findView3D() == AreaId{1});

    // 再切 Periodic：Periodic 的状态也保留。
    CHECK(m.switchWorkspace(W_PERIODIC));
    CHECK_EQ(m.leafCount(), 2);
    CHECK_EQ(m.activeArea(), pright);
    if (const ui::EditorInstanceState* st = m.instance(pright))
    {
        CHECK(st->type == EditorType::Properties);
        CHECK_NEAR(st->scrollY, 7.0f, 1e-6);
    }

    // Energy 未被碰过：仍是单叶 Energy。
    CHECK(m.switchWorkspace(W_ENERGY));
    CHECK_EQ(m.leafCount(), 1);
    CHECK(m.instance(1) != nullptr);
    if (const ui::EditorInstanceState* st = m.instance(1))
        CHECK(st->type == EditorType::Energy);

    CHECK(m.checkInvariants());
}

void testSplitSync()
{
    WorkspaceModel m;
    const AreaId b = m.split(1, SplitAxis::Horizontal, EditorType::Properties);
    CHECK(b != app::kInvalidAreaId);
    CHECK_EQ(m.leafCount(), 2);
    CHECK_EQ(static_cast<int>(m.current().instances.size()), 2);
    CHECK(m.instance(1) != nullptr && m.instance(b) != nullptr);
    if (const ui::EditorInstanceState* a = m.instance(1))
        CHECK(a->type == EditorType::View3D);
    if (const ui::EditorInstanceState* r = m.instance(b))
        CHECK(r->type == EditorType::Properties);
    CHECK_EQ(m.activeArea(), AreaId{1});   // split 不改 active
    CHECK(m.checkInvariants());

    // 非法 split：叶子/区域数/实例都不变。
    const AreaId splitId = m.current().tree.root()->id;
    CHECK_EQ(m.split(9999, SplitAxis::Horizontal, EditorType::Output), app::kInvalidAreaId);
    CHECK_EQ(m.split(splitId, SplitAxis::Horizontal, EditorType::Output), app::kInvalidAreaId);
    CHECK_EQ(m.leafCount(), 2);
    CHECK_EQ(static_cast<int>(m.current().instances.size()), 2);

    // 已有实例状态在后续 split 后保留。
    if (ui::EditorInstanceState* r = m.instance(b))
        r->propertiesTab = 4;
    const AreaId c = m.split(b, SplitAxis::Vertical, EditorType::Output);
    CHECK(c != app::kInvalidAreaId);
    CHECK_EQ(m.leafCount(), 3);
    CHECK_EQ(static_cast<int>(m.current().instances.size()), 3);
    CHECK(m.instance(b) != nullptr && m.instance(c) != nullptr);
    if (const ui::EditorInstanceState* r = m.instance(b))
    {
        CHECK(r->type == EditorType::Properties);  // 原叶子保持原类型
        CHECK_EQ(r->propertiesTab, 4);             // 状态保留
    }
    if (const ui::EditorInstanceState* o = m.instance(c))
        CHECK(o->type == EditorType::Output);
    CHECK(m.checkInvariants());
}

void testSetEditorType()
{
    WorkspaceModel m;
    const AreaId b = m.split(1, SplitAxis::Horizontal, EditorType::Properties);
    CHECK(b != app::kInvalidAreaId);

    if (ui::EditorInstanceState* st = m.instance(b))
    {
        st->propertiesTab = 3;
        st->scrollY = 8.0f;
    }
    // 换类型：实例类型更新、状态重置。
    CHECK(m.setEditorType(b, EditorType::Output));
    CHECK(m.instance(b) != nullptr);
    if (const ui::EditorInstanceState* st = m.instance(b))
    {
        CHECK(st->type == EditorType::Output);
        CHECK_EQ(st->propertiesTab, 0);
        CHECK_NEAR(st->scrollY, 0.0f, 1e-6);
    }
    // 同类型：no-op，状态保留。
    if (ui::EditorInstanceState* st = m.instance(b))
    {
        st->propertiesTab = 4;
        st->scrollY = 9.0f;
    }
    CHECK(m.setEditorType(b, EditorType::Output));
    if (const ui::EditorInstanceState* st = m.instance(b))
    {
        CHECK(st->type == EditorType::Output);
        CHECK_EQ(st->propertiesTab, 4);
        CHECK_NEAR(st->scrollY, 9.0f, 1e-6);
    }
    // 未知 id / 分隔节点 id：拒绝且树与实例不变。
    const AreaId splitId = m.current().tree.root()->id;
    CHECK(!m.setEditorType(9999, EditorType::Empty));
    CHECK(!m.setEditorType(splitId, EditorType::Empty));
    CHECK_EQ(m.leafCount(), 2);
    CHECK_EQ(static_cast<int>(m.current().instances.size()), 2);
    CHECK(m.instance(1) != nullptr);
    if (const ui::EditorInstanceState* a = m.instance(1))
        CHECK(a->type == EditorType::View3D);
    CHECK(m.checkInvariants());
}

void testCloseJoinSync()
{
    WorkspaceModel m;
    const AreaId b = m.split(1, SplitAxis::Horizontal, EditorType::Properties);
    const AreaId c = m.split(b, SplitAxis::Vertical, EditorType::Output);
    CHECK_EQ(m.leafCount(), 3);
    CHECK_EQ(static_cast<int>(m.current().instances.size()), 3);

    // close：叶子与其实例一起消失，其余实例保留。
    CHECK(m.close(c));
    CHECK_EQ(m.leafCount(), 2);
    CHECK_EQ(static_cast<int>(m.current().instances.size()), 2);
    CHECK(m.instance(c) == nullptr);
    CHECK(m.instance(1) != nullptr && m.instance(b) != nullptr);
    if (const ui::EditorInstanceState* st = m.instance(b))
        CHECK(st->type == EditorType::Properties);
    CHECK_EQ(m.activeArea(), AreaId{1});
    CHECK(m.checkInvariants());

    // join 两兄弟叶子：保留目标实例，销毁兄弟实例。
    CHECK(m.join(1));
    CHECK_EQ(m.leafCount(), 1);
    CHECK_EQ(static_cast<int>(m.current().instances.size()), 1);
    CHECK(m.instance(1) != nullptr && m.instance(b) == nullptr);
    if (const ui::EditorInstanceState* st = m.instance(1))
        CHECK(st->type == EditorType::View3D);
    CHECK(m.checkInvariants());

    // 最后一个区域：close / join / 未知 id 全部拒绝，模型不变。
    CHECK(!m.close(1));
    CHECK(!m.join(1));
    CHECK(!m.close(9999));
    CHECK(!m.join(9999));
    CHECK_EQ(m.leafCount(), 1);
    CHECK_EQ(static_cast<int>(m.current().instances.size()), 1);
    CHECK(m.checkInvariants());

    // 兄弟是子树：join 拒绝，实例集合不变。
    WorkspaceModel m2;
    const AreaId j = m2.split(1, SplitAxis::Horizontal, EditorType::Properties);
    const AreaId k = m2.split(j, SplitAxis::Vertical, EditorType::Output);
    CHECK_EQ(m2.leafCount(), 3);
    CHECK(!m2.join(1));                      // 1 的兄弟是子树
    CHECK_EQ(m2.leafCount(), 3);
    CHECK_EQ(static_cast<int>(m2.current().instances.size()), 3);
    CHECK(m2.instance(j) != nullptr && m2.instance(k) != nullptr);
    // join(j)：j 与 k 是兄弟叶子 → 销毁 k 的实例，保留 j 的实例。
    CHECK(m2.join(j));
    CHECK_EQ(m2.leafCount(), 2);
    CHECK_EQ(static_cast<int>(m2.current().instances.size()), 2);
    CHECK(m2.instance(k) == nullptr);
    CHECK(m2.instance(j) != nullptr);
    if (const ui::EditorInstanceState* st = m2.instance(j))
        CHECK(st->type == EditorType::Properties);
    CHECK(m2.checkInvariants());
}

void testMultipleView3D()
{
    WorkspaceModel m;
    CHECK_EQ(m.findView3D(), AreaId{1});

    // 模型允许再开一个 View3D 叶子（单视口只由 host 约束）。
    const AreaId b = m.split(1, SplitAxis::Horizontal, EditorType::Properties);
    CHECK(b != app::kInvalidAreaId);
    CHECK(m.setEditorType(b, EditorType::View3D));
    CHECK_EQ(m.leafCount(), 2);
    CHECK(m.instance(b) != nullptr);
    if (const ui::EditorInstanceState* st = m.instance(b))
        CHECK(st->type == EditorType::View3D);
    CHECK_EQ(m.findView3D(), AreaId{1});     // 阅读顺序第一个

    // 关掉第一个 View3D → 返回另一个。
    CHECK(m.close(1));
    CHECK_EQ(m.leafCount(), 1);
    CHECK_EQ(m.findView3D(), b);

    // 没有 View3D 的叶子 → kInvalidAreaId。
    CHECK(m.setEditorType(b, EditorType::Properties));
    CHECK_EQ(m.findView3D(), app::kInvalidAreaId);

    // Periodic 工作区默认根就是 Periodic 编辑器：没有 View3D。
    CHECK(m.switchWorkspace(W_PERIODIC));
    CHECK_EQ(m.findView3D(), app::kInvalidAreaId);
    const AreaId right = m.split(1, SplitAxis::Horizontal, EditorType::Properties);
    CHECK(m.setEditorType(right, EditorType::View3D));
    CHECK_EQ(m.findView3D(), right);
    CHECK(m.checkInvariants());
}

void testOutputLog()
{
    {
        WorkspaceModel m;
        for (int i = 0; i < 600; ++i)
            m.outputLog().append("line " + std::to_string(i));
        const auto& log = m.outputLog();
        CHECK_EQ(static_cast<int>(log.size()), 500);
        CHECK_EQ(static_cast<int>(ui::OutputLog::kMaxLines), 500);
        CHECK(log.lines().front() == "line 100");
        CHECK(log.lines().back() == "line 599");
        CHECK(log.lines()[499] == "line 599");

        m.outputLog().clear();
        CHECK(log.empty());
        CHECK_EQ(static_cast<int>(log.size()), 0);
        m.outputLog().append("fresh");
        CHECK_EQ(static_cast<int>(m.outputLog().size()), 1);
        CHECK(m.outputLog().lines().front() == "fresh");
    }
    {
        // 恰好 500 行不丢；第 501 行丢最旧；输出日志跨工作区共享且 resetAll 不清。
        WorkspaceModel m;
        for (int i = 0; i < 500; ++i)
            m.outputLog().append("l" + std::to_string(i));
        CHECK_EQ(static_cast<int>(m.outputLog().size()), 500);
        CHECK(m.outputLog().lines().front() == "l0");
        m.outputLog().append("l500");
        CHECK_EQ(static_cast<int>(m.outputLog().size()), 500);
        CHECK(m.outputLog().lines().front() == "l1");
        CHECK(m.outputLog().lines().back() == "l500");

        CHECK(m.switchWorkspace(W_ENERGY));
        CHECK_EQ(static_cast<int>(m.outputLog().size()), 500);
        CHECK(m.outputLog().lines().back() == "l500");

        m.resetAll();
        CHECK_EQ(static_cast<int>(m.outputLog().size()), 500);
        CHECK(m.outputLog().lines().back() == "l500");
        CHECK(m.checkInvariants());
    }
}

void testReset()
{
    WorkspaceModel m;
    // Atom：两叶 + 改类型 + active 改到右叶。
    const AreaId right = m.split(1, SplitAxis::Horizontal, EditorType::Properties);
    CHECK(right != app::kInvalidAreaId);
    CHECK(m.setEditorType(right, EditorType::Output));
    CHECK(m.setActiveArea(right));
    // Periodic：两叶。
    CHECK(m.switchWorkspace(W_PERIODIC));
    const AreaId pright = m.split(1, SplitAxis::Vertical, EditorType::Properties);
    CHECK(pright != app::kInvalidAreaId);
    m.outputLog().append("keep");
    CHECK(m.switchWorkspace(W_ATOM));

    // 只重置 Atom：回单叶 View3D（id=1 新实例），Periodic / 输出日志 / current 不变。
    m.resetWorkspace(W_ATOM);
    CHECK(m.currentWorkspace() == W_ATOM);
    CHECK_EQ(m.leafCount(), 1);
    CHECK_EQ(m.activeArea(), AreaId{1});
    CHECK(m.instance(1) != nullptr && m.instance(right) == nullptr);
    if (const ui::EditorInstanceState* st = m.instance(1))
        CHECK(st->type == EditorType::View3D);
    CHECK_EQ(static_cast<int>(m.workspace(W_ATOM).instances.size()), 1);
    CHECK_EQ(m.workspace(W_PERIODIC).tree.leafCount(), 2);
    CHECK_EQ(static_cast<int>(m.workspace(W_PERIODIC).instances.size()), 2);
    CHECK_EQ(static_cast<int>(m.outputLog().size()), 1);
    CHECK(m.checkInvariants());

    // resetAll：全部工作区回默认 + current 回 Atom；输出日志不动。
    CHECK(m.switchWorkspace(W_ENERGY));
    m.resetAll();
    CHECK(m.currentWorkspace() == W_ATOM);
    for (int i = 0; i < ui::kWorkspaceCount; ++i)
    {
        const WorkspaceId id = static_cast<WorkspaceId>(i);
        const WorkspaceState& ws = m.workspace(id);
        CHECK_EQ(ws.tree.leafCount(), 1);
        CHECK(ws.tree.root()->leaf);
        CHECK_EQ(ws.tree.activeAreaId(), AreaId{1});
        CHECK(ws.tree.root()->editor == ui::defaultWorkspaceEditor(id));
        CHECK_EQ(static_cast<int>(ws.instances.size()), 1);
        CHECK(ws.instances.count(1) == 1);
    }
    CHECK_EQ(static_cast<int>(m.outputLog().size()), 1);
    CHECK(m.checkInvariants());

    // 非法枚举不崩、不破坏不变量。
    m.resetWorkspace(static_cast<WorkspaceId>(99));
    CHECK(m.checkInvariants());
    CHECK(!m.switchWorkspace(static_cast<WorkspaceId>(99)));
    CHECK(m.currentWorkspace() == W_ATOM);
}

void testPresetLayouts()
{
    WorkspaceModel m;
    m.applyPresetLayouts();
    CHECK(m.checkInvariants());
    CHECK(m.currentWorkspace() == W_ATOM);   // 套预置不改当前工作区

    struct Expect
    {
        WorkspaceId id;
        EditorType left;
        float ratio;
    };
    // W1-11 用户反馈：Properties 默认保持最小宽度（ratio 0.85 → 右侧占最小份额 0.15）。
    const Expect expects[] = {
        {W_ATOM, EditorType::View3D, 0.85f},
        {W_PERIODIC, EditorType::Periodic, 0.85f},
        {W_ENERGY, EditorType::Energy, 0.85f},
    };
    for (const Expect& e : expects)
    {
        const WorkspaceState& ws = m.workspace(e.id);
        CHECK_EQ(ws.tree.leafCount(), 2);
        CHECK(ws.tree.root() != nullptr);
        CHECK(!ws.tree.root()->leaf);
        CHECK(ws.tree.root()->axis == SplitAxis::Horizontal);
        CHECK_NEAR(ws.tree.root()->ratio, e.ratio, 1e-5);
        CHECK_EQ(ws.tree.activeAreaId(), AreaId{1});
        const app::AreaNode* left = ws.tree.findArea(1);
        CHECK(left != nullptr);
        if (left) CHECK(left->editor == e.left);
        const app::AreaNode* right = ws.tree.root()->second.get();
        CHECK(right != nullptr && right->leaf);
        if (right)
        {
            CHECK(right->editor == EditorType::Properties);
            CHECK(ws.instances.count(right->id) == 1);
            if (ws.instances.count(right->id))
                CHECK(ws.instances.at(right->id).type == EditorType::Properties);
        }
        CHECK_EQ(static_cast<int>(ws.instances.size()), 2);
        CHECK(ws.instances.count(1) == 1);
        if (ws.instances.count(1)) CHECK(ws.instances.at(1).type == e.left);

        // 预置树在客户区上的矩形合法：2 叶 + 1 分隔条。
        const app::LayoutRects rects = app::computeRects(ws.tree, app::Rect{0.0f, 0.0f, 800.0f, 600.0f});
        CHECK_EQ(static_cast<int>(rects.areas.size()), 2);
        CHECK_EQ(static_cast<int>(rects.splitters.size()), 1);
    }

    // Edit 预留：仍单叶 Empty。
    {
        const WorkspaceState& ws = m.workspace(W_EDIT);
        CHECK_EQ(ws.tree.leafCount(), 1);
        CHECK(ws.tree.root()->leaf);
        CHECK(ws.tree.root()->editor == EditorType::Empty);
    }

    // 切工作区往返：预置布局与实例状态都保留。
    CHECK(m.switchWorkspace(W_ATOM));
    const AreaId atomRight = m.current().tree.root()->second->id;
    CHECK(atomRight != app::kInvalidAreaId);
    CHECK(m.setActiveArea(atomRight));
    if (ui::EditorInstanceState* st = m.instance(atomRight))
        st->propertiesTab = 5;
    CHECK(m.switchWorkspace(W_PERIODIC));
    CHECK_EQ(m.leafCount(), 2);
    const AreaId periodicRight = m.current().tree.root()->second->id;
    if (ui::EditorInstanceState* st = m.instance(periodicRight))
        st->scrollY = 12.0f;

    CHECK(m.switchWorkspace(W_ATOM));
    CHECK_EQ(m.leafCount(), 2);
    CHECK_EQ(m.activeArea(), atomRight);
    CHECK(m.instance(atomRight) != nullptr);
    if (const ui::EditorInstanceState* st = m.instance(atomRight))
        CHECK_EQ(st->propertiesTab, 5);

    CHECK(m.switchWorkspace(W_PERIODIC));
    CHECK_EQ(m.leafCount(), 2);
    CHECK(m.instance(periodicRight) != nullptr);
    if (const ui::EditorInstanceState* st = m.instance(periodicRight))
    {
        CHECK(st->type == EditorType::Properties);
        CHECK_NEAR(st->scrollY, 12.0f, 1e-6);
    }
    CHECK(m.checkInvariants());
}

void testLimitsAndActive()
{
    WorkspaceModel m;
    // 拆满 8 叶。
    const AreaId b = m.split(1, SplitAxis::Horizontal, EditorType::Properties);
    const AreaId b1 = m.split(b, SplitAxis::Vertical, EditorType::Output);
    const AreaId a1 = m.split(1, SplitAxis::Vertical, EditorType::Output);
    CHECK(b != app::kInvalidAreaId && b1 != app::kInvalidAreaId && a1 != app::kInvalidAreaId);
    CHECK_EQ(m.leafCount(), 4);
    const AreaId four[] = {1, a1, b, b1};
    for (AreaId leaf : four)
        CHECK(m.split(leaf, SplitAxis::Horizontal, EditorType::Output) != app::kInvalidAreaId);
    CHECK_EQ(m.leafCount(), app::kMaxAreas);
    CHECK_EQ(static_cast<int>(m.current().instances.size()), app::kMaxAreas);
    CHECK_EQ(m.split(1, SplitAxis::Horizontal, EditorType::Output), app::kInvalidAreaId);
    CHECK_EQ(m.leafCount(), app::kMaxAreas);
    CHECK_EQ(static_cast<int>(m.current().instances.size()), app::kMaxAreas);

    // setRatio 透传：clamp 到 [kMinRatio, kMaxRatio]；叶子 / 未知 id 拒绝。
    const AreaId splitId = m.current().tree.root()->id;
    CHECK(m.setRatio(splitId, 0.01f));
    CHECK_NEAR(m.current().tree.findNode(splitId)->ratio, app::kMinRatio, 1e-6);
    CHECK(m.setRatio(splitId, 0.99f));
    CHECK_NEAR(m.current().tree.findNode(splitId)->ratio, app::kMaxRatio, 1e-6);
    CHECK(!m.setRatio(1, 0.5f));
    CHECK(!m.setRatio(9999, 0.5f));

    // active：只能指向现存叶子；关掉 active 后模型仍保持合法（回退到邻近叶）。
    CHECK(m.setActiveArea(a1));
    CHECK_EQ(m.activeArea(), a1);
    CHECK(!m.setActiveArea(9999));
    CHECK(!m.setActiveArea(splitId));
    CHECK_EQ(m.activeArea(), a1);
    CHECK(m.close(a1));
    CHECK(m.instance(a1) == nullptr);
    CHECK(m.current().tree.findArea(m.activeArea()) != nullptr);
    CHECK(m.checkInvariants());
}

} // namespace

int main()
{
    testDefaults();
    testSwitchWorkspace();
    testSplitSync();
    testSetEditorType();
    testCloseJoinSync();
    testMultipleView3D();
    testOutputLog();
    testReset();
    testPresetLayouts();
    testLimitsAndActive();
    TEST_MAIN_END();
}

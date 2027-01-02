// tests/test_layout.cpp
// T2-01：app/layout 区域树与矩形计算的无窗口单测（CTest 组 layout）。
// 只链 src/app/layout.cpp，不链 glad / GLFW / ImGui / GL。
#include "app/layout.h"
#include "check.h"

#include <cmath>
#include <vector>

namespace
{

using app::AreaId;
using app::AreaTree;
using app::EditorType;
using app::LayoutHit;
using app::LayoutRects;
using app::Rect;
using app::SplitAxis;

bool approx(float a, float b, float eps = 0.01f) { return std::fabs(a - b) <= eps; }

// 两个矩形内部是否重叠（接触边不算重叠）。
bool overlaps(const Rect& a, const Rect& b)
{
    if (a.w <= 0.0f || a.h <= 0.0f || b.w <= 0.0f || b.h <= 0.0f) return false;
    const float eps = 0.001f;
    return a.x + eps < b.x + b.w && b.x + eps < a.x + a.w &&
           a.y + eps < b.y + b.h && b.y + eps < a.y + a.h;
}

bool within(const Rect& r, const Rect& bounds)
{
    const float eps = 0.01f;
    return r.x >= bounds.x - eps && r.y >= bounds.y - eps &&
           r.x + r.w <= bounds.x + bounds.w + eps &&
           r.y + r.h <= bounds.y + bounds.h + eps;
}

// 对当前树的矩形结果做通用合法性检查：不重叠、不出界、面积和 == 客户区面积。
void checkLayoutValid(const AreaTree& tree, Rect client, float minW, float minH, bool expectMin)
{
    const LayoutRects rects = app::computeRects(tree, client);
    CHECK_EQ(static_cast<int>(rects.areas.size()), tree.leafCount());
    CHECK_EQ(static_cast<int>(rects.splitters.size()), tree.leafCount() - 1);

    float total = 0.0f;
    for (const auto& a : rects.areas)
    {
        CHECK(a.rect.w >= -0.001f);
        CHECK(a.rect.h >= -0.001f);
        CHECK(within(a.rect, client));
        if (expectMin)
        {
            CHECK(a.rect.w >= minW - 0.01f);
            CHECK(a.rect.h >= minH - 0.01f);
        }
        total += a.rect.w * a.rect.h;
    }
    for (const auto& s : rects.splitters)
    {
        CHECK(s.rect.w >= -0.001f);
        CHECK(s.rect.h >= -0.001f);
        CHECK(within(s.rect, client));
        total += s.rect.w * s.rect.h;
    }
    CHECK_NEAR(total, client.w * client.h, 1.0);
    for (std::size_t i = 0; i < rects.areas.size(); ++i)
    {
        for (std::size_t j = i + 1; j < rects.areas.size(); ++j)
            CHECK(!overlaps(rects.areas[i].rect, rects.areas[j].rect));
        for (const auto& s : rects.splitters)
            CHECK(!overlaps(rects.areas[i].rect, s.rect));
    }
}

void testTreeOperations()
{
    // 默认单叶：id=1，active=1，类型 View3D。
    AreaTree tree;
    CHECK(tree.root() != nullptr);
    CHECK(tree.root()->leaf);
    CHECK_EQ(tree.root()->id, AreaId{1});
    CHECK(tree.root()->editor == EditorType::View3D);
    CHECK_EQ(tree.activeAreaId(), AreaId{1});
    CHECK_EQ(tree.leafCount(), 1);

    // split：原 id/类型保留，新 id 更大，叶子 +1，active 不变。
    const AreaId second = tree.split(1, SplitAxis::Horizontal, EditorType::Properties);
    CHECK(second != app::kInvalidAreaId);
    CHECK(second != 1);
    CHECK_EQ(tree.leafCount(), 2);
    CHECK_EQ(tree.activeAreaId(), AreaId{1});
    const app::AreaNode* firstLeaf = tree.findArea(1);
    const app::AreaNode* secondLeaf = tree.findArea(second);
    CHECK(firstLeaf != nullptr && secondLeaf != nullptr);
    if (firstLeaf && secondLeaf)
    {
        CHECK(firstLeaf->editor == EditorType::View3D);
        CHECK(secondLeaf->editor == EditorType::Properties);
    }
    CHECK(!tree.root()->leaf);
    CHECK(tree.root()->first && tree.root()->first->leaf && tree.root()->first->id == 1);
    CHECK(tree.root()->second && tree.root()->second->leaf && tree.root()->second->id == second);

    // split 非叶子 / 不存在 id 失败。
    const AreaId rootSplitId = tree.root()->id;
    CHECK_EQ(tree.split(rootSplitId, SplitAxis::Horizontal, EditorType::Properties), app::kInvalidAreaId);
    CHECK_EQ(tree.split(9999, SplitAxis::Horizontal, EditorType::Properties), app::kInvalidAreaId);
    CHECK_EQ(tree.leafCount(), 2);

    // setEditorType：叶子可改，未知 id 失败。
    CHECK(tree.setEditorType(second, EditorType::Output));
    CHECK(tree.findArea(second)->editor == EditorType::Output);
    CHECK(!tree.setEditorType(9999, EditorType::Empty));
    CHECK(!tree.setEditorType(rootSplitId, EditorType::Empty));

    // setRatio：clamp 到 [0.15, 0.85]；未知 / 叶子 id 失败。
    CHECK(tree.setRatio(rootSplitId, 0.01f));
    const app::AreaNode* splitNode = tree.findNode(rootSplitId);
    CHECK(splitNode != nullptr);
    CHECK_NEAR(splitNode->ratio, app::kMinRatio, 1e-6);
    CHECK(tree.setRatio(rootSplitId, 0.99f));
    CHECK_NEAR(tree.findNode(rootSplitId)->ratio, app::kMaxRatio, 1e-6);
    CHECK(!tree.setRatio(second, 0.5f));
    CHECK(!tree.setRatio(9999, 0.5f));

    // close：最后一个区域拒绝；关闭叶子后父折叠为兄弟，叶子 -1。
    AreaTree single;
    CHECK(!single.close(1));
    CHECK_EQ(single.leafCount(), 1);

    AreaTree t2;
    const AreaId a = 1;
    const AreaId b = t2.split(a, SplitAxis::Horizontal, EditorType::Properties);
    const AreaId c = t2.split(b, SplitAxis::Vertical, EditorType::Output);
    CHECK_EQ(t2.leafCount(), 3);
    t2.setActiveArea(c);
    CHECK_EQ(t2.activeAreaId(), c);
    CHECK(t2.close(c));
    CHECK_EQ(t2.leafCount(), 2);
    CHECK(t2.findArea(c) == nullptr);
    // 关闭的是 active：回退到阅读顺序前一个叶子（b）。
    CHECK_EQ(t2.activeAreaId(), b);
    CHECK(t2.close(b));
    CHECK_EQ(t2.leafCount(), 1);
    CHECK(t2.root()->leaf);
    CHECK_EQ(t2.root()->id, a);
    CHECK(!t2.close(a)); // 最后一个拒绝
    CHECK(!t2.close(9999)); // 不存在
}

void testLimits()
{
    // 区域上限 8：平衡拆到 8 叶（深度 3）后，再拆必须拒绝。
    AreaTree tree;
    const AreaId l1 = tree.split(1, SplitAxis::Horizontal, EditorType::Properties);
    CHECK(l1 != app::kInvalidAreaId);
    const AreaId l1a = tree.split(l1, SplitAxis::Vertical, EditorType::Properties);
    CHECK(l1a != app::kInvalidAreaId);
    const AreaId l2 = tree.split(1, SplitAxis::Vertical, EditorType::Properties);
    CHECK(l2 != app::kInvalidAreaId);
    CHECK_EQ(tree.leafCount(), 4);
    const AreaId four[] = {1, l2, l1, l1a};
    for (AreaId leaf : four)
    {
        const AreaId next = tree.split(leaf, SplitAxis::Horizontal, EditorType::Output);
        CHECK(next != app::kInvalidAreaId);
    }
    CHECK_EQ(tree.leafCount(), app::kMaxAreas);
    CHECK_EQ(tree.split(1, SplitAxis::Horizontal, EditorType::Output), app::kInvalidAreaId);
    CHECK_EQ(tree.leafCount(), app::kMaxAreas);

    // 深度上限 6：沿 second 链连续拆，根叶深度 0，第 7 层叶子不可再拆。
    AreaTree deep;
    AreaId leaf = 1;
    for (int d = 0; d < app::kMaxDepth; ++d)
    {
        leaf = deep.split(leaf, SplitAxis::Vertical, EditorType::Properties);
        CHECK(leaf != app::kInvalidAreaId);
    }
    CHECK_EQ(deep.leafCount(), app::kMaxDepth + 1);
    // 深度 6 的叶子再拆：既会超深度（也会超 8 区域前的 7 叶），必须拒绝。
    CHECK_EQ(deep.split(leaf, SplitAxis::Vertical, EditorType::Properties), app::kInvalidAreaId);
    CHECK_EQ(deep.leafCount(), app::kMaxDepth + 1);
}

void testRectsAndHit()
{
    // 简单两叶：比例 0.5，左右并排。
    {
        AreaTree tree;
        const AreaId right = tree.split(1, SplitAxis::Horizontal, EditorType::Properties);
        const Rect client{0.0f, 0.0f, 800.0f, 600.0f};
        const LayoutRects rects = app::computeRects(tree, client);
        CHECK_EQ(static_cast<int>(rects.areas.size()), 2);
        CHECK_EQ(static_cast<int>(rects.splitters.size()), 1);
        const Rect left = rects.areas[0].rect;
        const Rect rightRect = rects.areas[1].rect;
        CHECK_EQ(rects.areas[0].id, AreaId{1});
        CHECK_EQ(rects.areas[1].id, right);
        CHECK_NEAR(left.w, 398.0f, 0.01f);   // (800 - 4) / 2
        CHECK_NEAR(rightRect.w, 398.0f, 0.01f);
        CHECK_NEAR(left.h, 600.0f, 0.01f);
        CHECK_NEAR(rects.splitters[0].rect.x, 398.0f, 0.01f);
        CHECK_NEAR(rects.splitters[0].rect.w, 4.0f, 0.01f);
        checkLayoutValid(tree, client, app::kMinEditorW, app::kMinEditorH, true);

        // hitTest：区域、分隔条、空白。
        const LayoutHit hitLeft = app::hitTest(rects, 100.0f, 100.0f);
        CHECK(hitLeft.kind == LayoutHit::Kind::Area);
        CHECK_EQ(hitLeft.id, AreaId{1});
        const LayoutHit hitSplit = app::hitTest(rects, 399.0f, 100.0f);
        CHECK(hitSplit.kind == LayoutHit::Kind::Splitter);
        CHECK_EQ(hitSplit.id, tree.root()->id);
        // 分隔条边缘：4 px 间隙覆盖 [398, 402)。
        CHECK(app::hitTest(rects, 398.0f, 10.0f).kind == LayoutHit::Kind::Splitter);
        CHECK(app::hitTest(rects, 401.99f, 10.0f).kind == LayoutHit::Kind::Splitter);
        CHECK(app::hitTest(rects, 397.9f, 10.0f).kind == LayoutHit::Kind::Area);
        CHECK(app::hitTest(rects, 402.0f, 10.0f).kind == LayoutHit::Kind::Area);
        const LayoutHit outside = app::hitTest(rects, -1.0f, 10.0f);
        CHECK(outside.kind == LayoutHit::Kind::None);
        CHECK_EQ(outside.id, app::kInvalidAreaId);
        CHECK(app::hitTest(rects, 800.0f, 10.0f).kind == LayoutHit::Kind::None);
        CHECK(app::hitTest(rects, 100.0f, 600.0f).kind == LayoutHit::Kind::None);
    }

    // 混合拆分 + 三种客户区尺寸：按比例缩放下不重叠、不出界、面积守恒。
    {
        AreaTree tree;
        const AreaId p = tree.split(1, SplitAxis::Horizontal, EditorType::Properties);
        const AreaId o = tree.split(p, SplitAxis::Vertical, EditorType::Output);
        CHECK(o != app::kInvalidAreaId);
        tree.setRatio(tree.root()->id, 0.6f);

        const Rect sizes[] = {{500.0f, 350.0f, 0, 0}, {800.0f, 600.0f, 0, 0}, {1440.0f, 900.0f, 0, 0}};
        for (const Rect& c : sizes)
        {
            const LayoutRects rects = app::computeRects(tree, c);
            CHECK_EQ(static_cast<int>(rects.areas.size()), 3);
            for (const auto& a : rects.areas)
            {
                CHECK(a.rect.w >= 0.0f && a.rect.h >= 0.0f);
                CHECK(within(a.rect, c));
            }
            for (std::size_t i = 0; i < rects.areas.size(); ++i)
                for (std::size_t j = i + 1; j < rects.areas.size(); ++j)
                    CHECK(!overlaps(rects.areas[i].rect, rects.areas[j].rect));
            for (const auto& s : rects.splitters)
                CHECK(within(s.rect, c));
        }
        // 800x600：左区 0.6 → (796)*0.6/2 保最小后分余量：minW 160 + (796-320)*0.6/2? 这里只验合法性。
        checkLayoutValid(tree, {0, 0, 800, 600}, app::kMinEditorW, app::kMinEditorH, false);
    }

    // 小窗口（500x350）两叶：两叶都 >= 160x120（空间足够时先保最小）。
    {
        AreaTree tree;
        tree.split(1, SplitAxis::Horizontal, EditorType::Properties);
        const Rect client{10.0f, 20.0f, 500.0f, 350.0f};
        const LayoutRects rects = app::computeRects(tree, client);
        CHECK(rects.areas[0].rect.w >= app::kMinEditorW - 0.01f);
        CHECK(rects.areas[1].rect.w >= app::kMinEditorW - 0.01f);
        CHECK(rects.areas[0].rect.h >= app::kMinEditorH - 0.01f);
        // 非零原点偏移也正确：所有区域落在 [10, 510) x [20, 370)。
        CHECK(within(rects.areas[0].rect, client));
        CHECK(within(rects.areas[1].rect, client));
        checkLayoutValid(tree, client, app::kMinEditorW, app::kMinEditorH, true);
    }

    // 极端小客户区：不产生负尺寸、不越界。
    {
        AreaTree tree;
        tree.split(1, SplitAxis::Horizontal, EditorType::Properties);
        const Rect tiny{0.0f, 0.0f, 100.0f, 50.0f};
        const LayoutRects rects = app::computeRects(tree, tiny);
        CHECK_EQ(static_cast<int>(rects.areas.size()), 2);
        for (const auto& a : rects.areas)
        {
            CHECK(a.rect.w >= 0.0f && a.rect.h >= 0.0f);
            CHECK(within(a.rect, tiny));
        }
        checkLayoutValid(tree, tiny, 0.0f, 0.0f, false);

        const Rect zero{0.0f, 0.0f, 0.0f, 0.0f};
        const LayoutRects zr = app::computeRects(tree, zero);
        for (const auto& a : zr.areas)
        {
            CHECK(a.rect.w >= 0.0f && a.rect.h >= 0.0f);
            CHECK_NEAR(a.rect.w, 0.0f, 1e-4);
            CHECK_NEAR(a.rect.h, 0.0f, 1e-4);
        }
    }

    // 矩形包含边界：右/下边界不含。
    CHECK(app::rectContains({0, 0, 10, 10}, 0.0f, 0.0f));
    CHECK(!app::rectContains({0, 0, 10, 10}, 10.0f, 5.0f));
    CHECK(!app::rectContains({0, 0, 0, 10}, 0.0f, 0.0f));
}

void testJoin()
{
    // 单叶树：没有兄弟，join 必须拒绝。
    {
        AreaTree tree;
        CHECK(!tree.join(1));
        CHECK_EQ(tree.leafCount(), 1);
        CHECK(tree.root()->leaf);
    }

    // 两叶：join(右叶) 保留右叶 id/类型并取代根；左叶与根分隔 id 销毁。
    {
        AreaTree tree;
        const AreaId left = 1;
        const AreaId right = tree.split(left, SplitAxis::Horizontal, EditorType::Properties);
        const AreaId splitId = tree.root()->id;
        tree.setActiveArea(right);
        CHECK(tree.join(right));
        CHECK_EQ(tree.leafCount(), 1);
        CHECK(tree.root()->leaf);
        CHECK_EQ(tree.root()->id, right);
        CHECK(tree.root()->editor == EditorType::Properties);
        CHECK(tree.findArea(left) == nullptr);
        CHECK(tree.findArea(splitId) == nullptr);
        // active 原本指向目标自身：保持 right。
        CHECK_EQ(tree.activeAreaId(), right);
        // 矩形：单叶铺满客户区，没有分隔条。
        const Rect client{0.0f, 0.0f, 800.0f, 600.0f};
        const LayoutRects rects = app::computeRects(tree, client);
        CHECK_EQ(static_cast<int>(rects.areas.size()), 1);
        CHECK_EQ(static_cast<int>(rects.splitters.size()), 0);
        CHECK_EQ(rects.areas[0].id, right);
        CHECK_NEAR(rects.areas[0].rect.w, 800.0f, 0.01f);
        CHECK_NEAR(rects.areas[0].rect.h, 600.0f, 0.01f);
        checkLayoutValid(tree, client, app::kMinEditorW, app::kMinEditorH, true);
        // 销毁的 id 不复用：再 split 得到的是更大的新 id。
        const AreaId again = tree.split(right, SplitAxis::Vertical, EditorType::Output);
        CHECK(again != app::kInvalidAreaId);
        CHECK(again > splitId);
        CHECK(again > right);
        CHECK_EQ(tree.leafCount(), 2);
    }

    // 两叶：join(左叶)，active 指向被销毁的兄弟 → 改为目标叶子。
    {
        AreaTree tree;
        const AreaId left = 1;
        const AreaId right = tree.split(left, SplitAxis::Horizontal, EditorType::Properties);
        const AreaId splitId = tree.root()->id;
        tree.setActiveArea(right);
        CHECK(tree.join(left));
        CHECK(tree.root()->leaf);
        CHECK_EQ(tree.root()->id, left);
        CHECK(tree.root()->editor == EditorType::View3D);
        CHECK(tree.findArea(right) == nullptr);
        CHECK_EQ(tree.activeAreaId(), left);
        // 被销毁的分隔 id 上的 setRatio 失败。
        CHECK(!tree.setRatio(splitId, 0.5f));
    }

    // 未知 id / 分隔节点 id：拒绝且树不变。
    {
        AreaTree tree;
        const AreaId right = tree.split(1, SplitAxis::Horizontal, EditorType::Properties);
        const AreaId splitId = tree.root()->id;
        CHECK(!tree.join(9999));
        CHECK(!tree.join(splitId));
        CHECK_EQ(tree.leafCount(), 2);
        CHECK(tree.findArea(1) != nullptr);
        CHECK(tree.findArea(right) != nullptr);
    }

    // 三叶 root = [1 | split(r, o)]：1 的兄弟是子树 → 拒绝；r 与 o 是兄弟叶子 → 可逐级合并到单叶。
    {
        AreaTree tree;
        const AreaId r = tree.split(1, SplitAxis::Horizontal, EditorType::Properties);
        const AreaId o = tree.split(r, SplitAxis::Vertical, EditorType::Output);
        CHECK_EQ(tree.leafCount(), 3);
        CHECK(!tree.join(1));                  // 兄弟 r 是子树，拒绝
        CHECK_EQ(tree.leafCount(), 3);
        CHECK(tree.findArea(1) != nullptr);
        CHECK(tree.findArea(r) != nullptr);
        CHECK(tree.findArea(o) != nullptr);

        tree.setActiveArea(o);
        CHECK(tree.join(r));                   // r 与 o 是兄弟叶子：保留 r，销毁 o
        CHECK_EQ(tree.leafCount(), 2);
        CHECK(tree.findArea(o) == nullptr);
        CHECK(tree.findArea(r) != nullptr);
        CHECK_EQ(tree.activeAreaId(), r);      // active 指向被销毁的 o → 改为 r
        checkLayoutValid(tree, {0.0f, 0.0f, 800.0f, 600.0f},
                         app::kMinEditorW, app::kMinEditorH, true);

        // 此时根为 [1 | r]：再 join(1) 合并为单叶（保留 1 / View3D）。
        CHECK(tree.join(1));
        CHECK_EQ(tree.leafCount(), 1);
        CHECK(tree.root()->leaf);
        CHECK_EQ(tree.root()->id, 1);
        CHECK(tree.root()->editor == EditorType::View3D);
        checkLayoutValid(tree, {0.0f, 0.0f, 800.0f, 600.0f},
                         app::kMinEditorW, app::kMinEditorH, true);
        // 单叶再 join 拒绝。
        CHECK(!tree.join(1));
    }

    // 四叶：root = [(1, d) | (b, c)]；join 一对剩三叶，active 在别处时不被改动。
    {
        AreaTree tree;
        const AreaId b = tree.split(1, SplitAxis::Horizontal, EditorType::Properties);
        const AreaId c = tree.split(b, SplitAxis::Vertical, EditorType::Output);
        const AreaId d = tree.split(1, SplitAxis::Vertical, EditorType::Output);
        CHECK_EQ(tree.leafCount(), 4);
        tree.setActiveArea(c);
        CHECK(tree.join(d));                   // d 与 1 是兄弟叶子
        CHECK_EQ(tree.leafCount(), 3);
        CHECK(tree.findArea(1) == nullptr);
        CHECK(tree.findArea(d) != nullptr);
        CHECK_EQ(tree.activeAreaId(), c);      // active 不指向被销毁兄弟 → 不变
        checkLayoutValid(tree, {0.0f, 0.0f, 800.0f, 600.0f},
                         app::kMinEditorW, app::kMinEditorH, true);
        CHECK(tree.join(c));                   // c 与 b 是兄弟叶子
        CHECK_EQ(tree.leafCount(), 2);
        CHECK(tree.findArea(b) == nullptr);
        CHECK(tree.findArea(c) != nullptr);
        CHECK_EQ(tree.activeAreaId(), c);      // active 就是目标自身
        checkLayoutValid(tree, {0.0f, 0.0f, 800.0f, 600.0f},
                         app::kMinEditorW, app::kMinEditorH, true);
        // 根为 [d | c]：join(d) 合并为单叶 d。
        CHECK(tree.join(d));
        CHECK_EQ(tree.leafCount(), 1);
        CHECK_EQ(tree.root()->id, d);
        CHECK(!tree.join(d));
    }

    // join 后根叶可以直接再 split（新的分隔 id 不复用旧 id）。
    {
        AreaTree tree;
        const AreaId b = tree.split(1, SplitAxis::Horizontal, EditorType::Properties);
        const AreaId oldSplit = tree.root()->id;
        CHECK(tree.join(1));
        CHECK_EQ(tree.leafCount(), 1);
        const AreaId c = tree.split(1, SplitAxis::Vertical, EditorType::Output);
        CHECK(c != app::kInvalidAreaId);
        CHECK(c != b);
        CHECK(tree.root()->id != oldSplit);
        CHECK_EQ(tree.leafCount(), 2);
        CHECK(tree.findArea(1) != nullptr);
        CHECK(tree.findArea(1)->editor == EditorType::View3D);
        CHECK(tree.findArea(c) != nullptr);
        CHECK(tree.findArea(c)->editor == EditorType::Output);
        checkLayoutValid(tree, {0.0f, 0.0f, 800.0f, 600.0f},
                         app::kMinEditorW, app::kMinEditorH, true);
    }
}

} // namespace

int main()
{
    testTreeOperations();
    testLimits();
    testRectsAndHit();
    testJoin();
    TEST_MAIN_END();
}

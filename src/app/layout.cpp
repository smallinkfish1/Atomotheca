// src/app/layout.cpp
// W0 最小区域树实现（纯逻辑，无 ImGui / GL 依赖）。
#include "app/layout.h"

#include <algorithm>

namespace app
{

namespace
{
std::unique_ptr<AreaNode> makeLeaf(AreaId id, EditorType type)
{
    auto n = std::make_unique<AreaNode>();
    n->id = id;
    n->editor = type;
    return n;
}

AreaNode* findNodeMut(AreaNode* node, AreaId id)
{
    if (!node) return nullptr;
    if (node->id == id) return node;
    if (node->leaf) return nullptr;
    if (AreaNode* hit = findNodeMut(node->first.get(), id)) return hit;
    return findNodeMut(node->second.get(), id);
}

// 找叶子并输出深度（根 leaf = 0）；outDepth 可为空。
AreaNode* findLeaf(AreaNode* node, AreaId id, int depth, int* outDepth)
{
    if (!node) return nullptr;
    if (node->leaf)
    {
        if (node->id != id) return nullptr;
        if (outDepth) *outDepth = depth;
        return node;
    }
    if (AreaNode* hit = findLeaf(node->first.get(), id, depth + 1, outDepth)) return hit;
    return findLeaf(node->second.get(), id, depth + 1, outDepth);
}

void collectLeaves(const AreaNode* node, std::vector<AreaId>& out)
{
    if (!node) return;
    if (node->leaf) { out.push_back(node->id); return; }
    collectLeaves(node->first.get(), out);
    collectLeaves(node->second.get(), out);
}

int countLeaves(const AreaNode* node)
{
    if (!node) return 0;
    if (node->leaf) return 1;
    return countLeaves(node->first.get()) + countLeaves(node->second.get());
}

// 删除指定叶子：其父节点被兄弟子树替换（调用方保证目标存在且不是唯一叶子）。
bool removeLeaf(std::unique_ptr<AreaNode>& slot, AreaId target)
{
    AreaNode* n = slot.get();
    if (!n || n->leaf) return false;
    if (n->first && n->first->leaf && n->first->id == target)
    {
        auto keep = std::move(n->second);
        slot = std::move(keep);
        return true;
    }
    if (n->second && n->second->leaf && n->second->id == target)
    {
        auto keep = std::move(n->first);
        slot = std::move(keep);
        return true;
    }
    return removeLeaf(n->first, target) || removeLeaf(n->second, target);
}

// W1-01：目标叶子保留 id 并取代父节点；仅当兄弟也是叶子时成立（兄弟为子树则拒绝）。
// destroyed 输出被销毁兄弟的 id（失败时不写）。
bool joinLeaf(std::unique_ptr<AreaNode>& slot, AreaId target, AreaId& destroyed)
{
    AreaNode* n = slot.get();
    if (!n || n->leaf) return false;
    if (n->first && n->first->leaf && n->first->id == target)
    {
        if (!n->second || !n->second->leaf) return false;
        destroyed = n->second->id;
        std::unique_ptr<AreaNode> keep = std::move(n->first);
        slot = std::move(keep);
        return true;
    }
    if (n->second && n->second->leaf && n->second->id == target)
    {
        if (!n->first || !n->first->leaf) return false;
        destroyed = n->first->id;
        std::unique_ptr<AreaNode> keep = std::move(n->second);
        slot = std::move(keep);
        return true;
    }
    if (joinLeaf(n->first, target, destroyed)) return true;
    return joinLeaf(n->second, target, destroyed);
}

void layoutNode(const AreaNode& node, const Rect& r, LayoutRects& out)
{
    if (node.leaf) { out.areas.push_back({node.id, r}); return; }
    const bool horiz = node.axis == SplitAxis::Horizontal;
    const float length = horiz ? r.w : r.h;
    const float minSize = horiz ? kMinEditorW : kMinEditorH;
    const float usable = std::max(0.0f, length - kSplitterSize);

    float a = 0.0f, b = 0.0f;
    if (usable >= 2.0f * minSize)
    {   // 先保两边最小尺寸，余量按 ratio 分配。
        a = minSize + (usable - 2.0f * minSize) * node.ratio;
        b = usable - a;
    }
    else
    {   // 空间不足以双保最小：确定性按比例压缩（不迭代）。
        a = usable * node.ratio;
        b = usable - a;
    }
    const float splitter = std::min(kSplitterSize, std::max(0.0f, length));

    Rect firstRect, splitterRect, secondRect;
    if (horiz)
    {
        firstRect = {r.x, r.y, a, r.h};
        splitterRect = {r.x + a, r.y, splitter, r.h};
        secondRect = {r.x + a + splitter, r.y, b, r.h};
    }
    else
    {
        firstRect = {r.x, r.y, r.w, a};
        splitterRect = {r.x, r.y + a, r.w, splitter};
        secondRect = {r.x, r.y + a + splitter, r.w, b};
    }
    layoutNode(*node.first, firstRect, out);
    out.splitters.push_back({node.id, splitterRect});
    layoutNode(*node.second, secondRect, out);
}

} // namespace

bool rectContains(const Rect& r, float px, float py)
{
    if (r.w <= 0.0f || r.h <= 0.0f) return false;
    return px >= r.x && px < r.x + r.w && py >= r.y && py < r.y + r.h;
}

AreaTree::AreaTree() : AreaTree(EditorType::View3D) {}

AreaTree::AreaTree(EditorType rootType)
{
    root_ = makeLeaf(1, rootType);
    nextId_ = 2;
    active_ = 1;
}

void AreaTree::setActiveArea(AreaId id)
{
    if (findArea(id)) active_ = id;
}

int AreaTree::leafCount() const { return countLeaves(root_.get()); }

const AreaNode* AreaTree::findNode(AreaId id) const { return findNodeMut(root_.get(), id); }

const AreaNode* AreaTree::findArea(AreaId id) const
{
    const AreaNode* n = findNode(id);
    return (n && n->leaf) ? n : nullptr;
}

AreaId AreaTree::split(AreaId areaId, SplitAxis axis, EditorType newType)
{
    if (leafCount() >= kMaxAreas) return kInvalidAreaId;
    int depth = 0;
    AreaNode* leaf = findLeaf(root_.get(), areaId, 0, &depth);
    if (!leaf || depth >= kMaxDepth) return kInvalidAreaId;

    const AreaId splitId = nextId_++;
    const AreaId newId = nextId_++;
    const EditorType oldType = leaf->editor;
    leaf->leaf = false;
    leaf->id = splitId;
    leaf->editor = EditorType::None;
    leaf->axis = axis;
    leaf->ratio = 0.5f;
    leaf->first = makeLeaf(areaId, oldType);
    leaf->second = makeLeaf(newId, newType);
    return newId;
}

bool AreaTree::close(AreaId areaId)
{
    if (!root_ || root_->leaf) return false;
    std::vector<AreaId> order;
    order.reserve(static_cast<std::size_t>(leafCount()));
    collectLeaves(root_.get(), order);
    std::size_t index = order.size();
    for (std::size_t i = 0; i < order.size(); ++i)
    {
        if (order[i] == areaId) { index = i; break; }
    }
    if (index == order.size()) return false;

    AreaId nextActive = active_;
    if (nextActive == areaId)
    {
        if (index > 0) nextActive = order[index - 1];
        else if (index + 1 < order.size()) nextActive = order[index + 1];
    }
    if (!removeLeaf(root_, areaId)) return false;
    active_ = nextActive;
    return true;
}

bool AreaTree::join(AreaId areaId)
{
    if (!root_ || root_->leaf) return false;
    AreaId destroyed = kInvalidAreaId;
    if (!joinLeaf(root_, areaId, destroyed)) return false;
    if (active_ == destroyed) active_ = areaId;
    return true;
}

bool AreaTree::setRatio(AreaId splitId, float ratio)
{
    AreaNode* n = findNodeMut(root_.get(), splitId);
    if (!n || n->leaf) return false;
    n->ratio = std::clamp(ratio, kMinRatio, kMaxRatio);
    return true;
}

bool AreaTree::setEditorType(AreaId areaId, EditorType type)
{
    AreaNode* n = findLeaf(root_.get(), areaId, 0, nullptr);
    if (!n) return false;
    n->editor = type;
    return true;
}

LayoutRects computeRects(const AreaTree& tree, Rect clientRect)
{
    LayoutRects out;
    if (!tree.root()) return out;
    out.areas.reserve(static_cast<std::size_t>(tree.leafCount()));
    layoutNode(*tree.root(), clientRect, out);
    return out;
}

LayoutHit hitTest(const LayoutRects& rects, float px, float py)
{
    for (const SplitterRect& s : rects.splitters)
    {
        if (rectContains(s.rect, px, py)) return {LayoutHit::Kind::Splitter, s.id};
    }
    for (const AreaRect& a : rects.areas)
    {
        if (rectContains(a.rect, px, py)) return {LayoutHit::Kind::Area, a.id};
    }
    return {};
}

} // namespace app

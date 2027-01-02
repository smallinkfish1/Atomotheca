// src/app/layout.h
// Blender UI 区域布局树（W0 最小纯逻辑模块，T2-01）。
// 不 include ImGui / GLFW / glad / GL / GLM；不依赖全局状态；可无窗口单测。
// 封闭操作集：split / close / join / setRatio / setEditorType / computeRects / hitTest。
#pragma once

#include <cstdint>
#include <memory>
#include <vector>

namespace app
{

using AreaId = std::uint32_t;
constexpr AreaId kInvalidAreaId = 0;

// 固定编辑器集合（W0 仅用 View3D / Properties / Empty 等）。
enum class EditorType
{
    Empty = 0, View3D, Outliner, Properties, Periodic, Energy,
    Schematic2D, Library, Output, Preferences, Edit, None,
};

// Horizontal = 左右并排（沿 X，分隔条竖直）；Vertical = 上下堆叠（沿 Y）。
enum class SplitAxis
{
    Horizontal = 0,
    Vertical,
};

struct Rect { float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f; };

// 左/上含、右/下不含；宽或高 <= 0 不命中任何点。
bool rectContains(const Rect& r, float px, float py);

struct AreaNode
{
    AreaId id = kInvalidAreaId;              // 叶子与分隔节点共享 id 空间，单调递增、不复用
    bool leaf = true;
    EditorType editor = EditorType::None;    // leaf only
    SplitAxis axis = SplitAxis::Horizontal;  // split only
    float ratio = 0.5f;                      // split only，clamp 到 [kMinRatio, kMaxRatio]
    std::unique_ptr<AreaNode> first;         // split only（ratio 一侧）
    std::unique_ptr<AreaNode> second;        // split only
};

constexpr float kMinRatio     = 0.15f;
constexpr float kMaxRatio     = 0.85f;
constexpr float kMinEditorW   = 160.0f;
constexpr float kMinEditorH   = 120.0f;
constexpr float kSplitterSize = 4.0f;  // 分隔条宽/高 = 命中带（中线两侧各 2 px）
constexpr int kMaxAreas = 8;           // 每工作区最多 8 个区域
constexpr int kMaxDepth = 6;           // 叶子深度上限（根 = 0）

class AreaTree
{
public:
    AreaTree();
    explicit AreaTree(EditorType rootType);
    AreaTree(const AreaTree&) = delete;
    AreaTree& operator=(const AreaTree&) = delete;
    AreaTree(AreaTree&&) noexcept = default;
    AreaTree& operator=(AreaTree&&) noexcept = default;

    const AreaNode* root() const { return root_.get(); }
    AreaId activeAreaId() const { return active_; }
    void setActiveArea(AreaId id);
    int leafCount() const;
    const AreaNode* findNode(AreaId id) const;
    const AreaNode* findArea(AreaId id) const;

    // 拆叶子：原 id/类型留在 first（ratio 一侧），新叶子拿新 id + newType；
    // 失败（非叶子 / 超 8 区域 / 超深度 6）返回 kInvalidAreaId。
    AreaId split(AreaId areaId, SplitAxis axis, EditorType newType);
    // 关闭叶子：父节点折叠为兄弟；最后一个区域拒绝关闭（返回 false）。
    bool close(AreaId areaId);
    // 合并（W1-01，v1 仅兄弟叶子）：目标叶子保留自身 id 与类型并取代父分隔节点，
    // 兄弟叶子（必须是叶子）与父分隔 id 一并销毁；兄弟是子树 / 目标非叶子 / 目标为根时拒绝。
    // active 若指向被销毁的兄弟，改为 areaId；被销毁的 id 不再复用。
    bool join(AreaId areaId);
    // 改分隔比例（按分隔节点 id），clamp 到 [kMinRatio, kMaxRatio]。
    bool setRatio(AreaId splitId, float ratio);
    // 换编辑器类型（叶子）；同类型为 no-op。
    bool setEditorType(AreaId areaId, EditorType type);

private:
    std::unique_ptr<AreaNode> root_;
    AreaId nextId_ = 1;
    AreaId active_ = kInvalidAreaId;
};

struct AreaRect { AreaId id = kInvalidAreaId; Rect rect; };
struct SplitterRect { AreaId id = kInvalidAreaId; Rect rect; };

struct LayoutRects
{
    std::vector<AreaRect> areas;  // 叶子按阅读顺序（first 子树在前）
    std::vector<SplitterRect> splitters;
};

// 纯函数：递归切分 clientRect；确定性「先保最小、再按比例分余量」；
// 不重叠、不出界；空间不足时按比例确定性压缩（不迭代）。
LayoutRects computeRects(const AreaTree& tree, Rect clientRect);

struct LayoutHit
{
    enum class Kind { None = 0, Area, Splitter };
    Kind kind = Kind::None;
    AreaId id = kInvalidAreaId;
};

// 先命中分隔条（4 px 间隙），再命中区域。
LayoutHit hitTest(const LayoutRects& rects, float px, float py);

} // namespace app

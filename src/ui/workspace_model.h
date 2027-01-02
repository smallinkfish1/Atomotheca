// src/ui/workspace_model.h
// W1-02：工作台状态模型（纯数据 + 纯逻辑）。
// 不 include ImGui / GLFW / glad / GL / GLM；不依赖全局 app_state；可无窗口单测。
// 每个工作区持有一棵 AreaTree + 与之叶子集合一一对应的实例状态表；
// 切工作区只改索引（O(1)），树 / 实例 / active 状态原样保留；OutputLog 为会话级共享。
#pragma once

#include "app/layout.h"

#include <array>
#include <cstddef>
#include <deque>
#include <map>
#include <string>

namespace ui
{

// 工作区：Atom / Periodic / Energy 可用；Edit 预留（阶段 G，灰显不可切）。
enum class WorkspaceId : int
{
    Atom = 0,
    Periodic,
    Energy,
    Edit,
    Count,
};
constexpr int kWorkspaceCount = static_cast<int>(WorkspaceId::Count);
constexpr int kActiveWorkspaceCount = 3;   // Atom / Periodic / Energy

const char* workspaceName(WorkspaceId id);              // "Atom" / "Periodic" / "Energy" / "Edit"
bool isWorkspaceEnabled(WorkspaceId id);
app::EditorType defaultWorkspaceEditor(WorkspaceId id);

// 单个编辑器实例的纯数据状态（W1-02 只放最小字段，W2 起按编辑器补）。
struct EditorInstanceState
{
    app::EditorType type = app::EditorType::None;
    int propertiesTab = 0;          // Properties 当前页签
    bool outlinerCollapsed = false; // Outliner 折叠
    std::string outlinerFilter;     // Outliner 筛选文本
    float scrollY = 0.0f;           // Output / Library 等滚动位置
};

// 会话级输出日志：最多保留 kMaxLines 行，超出丢最旧。
class OutputLog
{
public:
    static constexpr std::size_t kMaxLines = 500;

    void append(const std::string& line);
    void clear();
    std::size_t size() const { return lines_.size(); }
    bool empty() const { return lines_.empty(); }
    const std::deque<std::string>& lines() const { return lines_; }

private:
    std::deque<std::string> lines_;
};

// 单个工作区的状态。active 区域以 tree.activeAreaId() 为唯一来源，不另存副本。
struct WorkspaceState
{
    explicit WorkspaceState(app::EditorType rootType = app::EditorType::View3D)
        : tree(rootType)
    {
    }
    app::AreaTree tree;
    std::map<app::AreaId, EditorInstanceState> instances;  // key 恒等于叶子集合
};

class WorkspaceModel
{
public:
    WorkspaceModel();

    // ---- 工作区 ----
    WorkspaceId currentWorkspace() const { return current_; }
    // 切工作区 O(1)：只改索引，各工作区的树 / 实例 / active 原样保留；预留 Edit 拒绝。
    bool switchWorkspace(WorkspaceId id);
    WorkspaceState& workspace(WorkspaceId id);
    const WorkspaceState& workspace(WorkspaceId id) const;
    WorkspaceState& current() { return workspace(current_); }
    const WorkspaceState& current() const { return workspace(current_); }

    // ---- 当前工作区操作（成功后实例同步；失败时树与实例都不变）----
    app::AreaId split(app::AreaId areaId, app::SplitAxis axis, app::EditorType newType);
    bool close(app::AreaId areaId);
    bool join(app::AreaId areaId);
    bool setEditorType(app::AreaId areaId, app::EditorType type);
    bool setRatio(app::AreaId splitId, float ratio);
    bool setActiveArea(app::AreaId areaId);
    app::AreaId activeArea() const { return current().tree.activeAreaId(); }
    int leafCount() const { return current().tree.leafCount(); }

    // 当前工作区阅读顺序第一个 View3D 叶子（无则 kInvalidAreaId），供 host 单视口策略用。
    // 模型本身不限制 View3D 叶子数量（可放多个，由 host 决定是否灰显）。
    app::AreaId findView3D() const;

    // 当前工作区某叶子的实例状态；不存在返回 nullptr。
    EditorInstanceState* instance(app::AreaId leafId);
    const EditorInstanceState* instance(app::AreaId leafId) const;

    // 会话级（跨工作区共享）。
    OutputLog& outputLog() { return outputLog_; }
    const OutputLog& outputLog() const { return outputLog_; }

    // 重置：某工作区恢复单叶默认（默认编辑器 + 1 个新 id 的实例）；不动其他工作区与输出日志。
    void resetWorkspace(WorkspaceId id);
    void resetAll();   // 所有工作区重置 + 当前工作区回 Atom（不清输出日志）

    // W1-09：三工作区预置布局（宿主启动时调用一次；不改变 OutputLog 与 current 工作区）：
    //   Atom     = 左 View3D (0.85)   + 右 Properties（Properties 保持最小宽度）
    //   Periodic = 左 Periodic (0.85) + 右 Properties
    //   Energy   = 左 Energy (0.85)   + 右 Properties
    //   Edit 预留 = 单叶 Empty
    // 构造函数保持「每区单叶默认编辑器」的中性初始态，预置由宿主显式套用（便于测试与复用）。
    void applyPresetLayouts();

    // 不变量自检：instances key == 叶子集合、实例类型 == 叶子编辑器、active 是现存叶、current 有效。
    bool checkInvariants() const;

private:
    std::array<WorkspaceState, kWorkspaceCount> workspaces_;
    WorkspaceId current_ = WorkspaceId::Atom;
    OutputLog outputLog_;
};

} // namespace ui

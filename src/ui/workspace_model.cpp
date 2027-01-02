// src/ui/workspace_model.cpp
// W1-02：工作区状态模型实现（纯逻辑，无 ImGui / GL 依赖）。
#include "ui/workspace_model.h"

#include <utility>
#include <vector>

namespace ui
{

namespace
{

void collectLeafIds(const app::AreaNode* node, std::vector<app::AreaId>& out)
{
    if (!node) return;
    if (node->leaf)
    {
        out.push_back(node->id);
        return;
    }
    collectLeafIds(node->first.get(), out);
    collectLeafIds(node->second.get(), out);
}

// 让 instances 与树的叶子集合严格一致：删掉已销毁叶子的实例，给新叶子补默认实例（类型取叶子）。
// 树操作后调用；已有叶子的实例状态保持不变。
void syncInstances(WorkspaceState& ws)
{
    std::vector<app::AreaId> leaves;
    leaves.reserve(static_cast<std::size_t>(ws.tree.leafCount()));
    collectLeafIds(ws.tree.root(), leaves);

    for (auto it = ws.instances.begin(); it != ws.instances.end();)
    {
        bool found = false;
        for (app::AreaId id : leaves)
        {
            if (id == it->first) { found = true; break; }
        }
        if (!found) it = ws.instances.erase(it);
        else ++it;
    }
    for (app::AreaId id : leaves)
    {
        if (ws.instances.find(id) == ws.instances.end())
        {
            EditorInstanceState st;
            if (const app::AreaNode* leaf = ws.tree.findArea(id)) st.type = leaf->editor;
            ws.instances.emplace(id, std::move(st));
        }
    }
}

int workspaceIndex(WorkspaceId id)
{
    const int idx = static_cast<int>(id);
    if (idx < 0 || idx >= kWorkspaceCount) return -1;
    return idx;
}

} // namespace

const char* workspaceName(WorkspaceId id)
{
    switch (id)
    {
    case WorkspaceId::Atom:     return "Atom";
    case WorkspaceId::Periodic: return "Periodic";
    case WorkspaceId::Energy:   return "Energy";
    case WorkspaceId::Edit:     return "Edit";
    default:                    return "";
    }
}

bool isWorkspaceEnabled(WorkspaceId id)
{
    const int idx = workspaceIndex(id);
    return idx >= 0 && idx < kActiveWorkspaceCount;
}

app::EditorType defaultWorkspaceEditor(WorkspaceId id)
{
    switch (id)
    {
    case WorkspaceId::Atom:     return app::EditorType::View3D;
    case WorkspaceId::Periodic: return app::EditorType::Periodic;
    case WorkspaceId::Energy:   return app::EditorType::Energy;
    case WorkspaceId::Edit:     return app::EditorType::Empty;
    default:                    return app::EditorType::Empty;
    }
}

void OutputLog::append(const std::string& line)
{
    if (lines_.size() >= kMaxLines) lines_.pop_front();
    lines_.push_back(line);
}

void OutputLog::clear()
{
    lines_.clear();
}

WorkspaceModel::WorkspaceModel()
{
    for (int i = 0; i < kWorkspaceCount; ++i)
        resetWorkspace(static_cast<WorkspaceId>(i));
    current_ = WorkspaceId::Atom;
}

bool WorkspaceModel::switchWorkspace(WorkspaceId id)
{
    if (!isWorkspaceEnabled(id)) return false;
    current_ = id;
    return true;
}

WorkspaceState& WorkspaceModel::workspace(WorkspaceId id)
{
    const int idx = workspaceIndex(id);
    return workspaces_[(idx >= 0) ? idx : 0];
}

const WorkspaceState& WorkspaceModel::workspace(WorkspaceId id) const
{
    const int idx = workspaceIndex(id);
    return workspaces_[(idx >= 0) ? idx : 0];
}

app::AreaId WorkspaceModel::split(app::AreaId areaId, app::SplitAxis axis, app::EditorType newType)
{
    WorkspaceState& ws = current();
    const app::AreaId newId = ws.tree.split(areaId, axis, newType);
    if (newId == app::kInvalidAreaId) return app::kInvalidAreaId;
    syncInstances(ws);
    return newId;
}

bool WorkspaceModel::close(app::AreaId areaId)
{
    WorkspaceState& ws = current();
    if (!ws.tree.close(areaId)) return false;
    syncInstances(ws);
    return true;
}

bool WorkspaceModel::join(app::AreaId areaId)
{
    WorkspaceState& ws = current();
    if (!ws.tree.join(areaId)) return false;
    syncInstances(ws);
    return true;
}

bool WorkspaceModel::setEditorType(app::AreaId areaId, app::EditorType type)
{
    WorkspaceState& ws = current();
    const app::AreaNode* leaf = ws.tree.findArea(areaId);
    if (!leaf) return false;
    const app::EditorType oldType = leaf->editor;
    if (!ws.tree.setEditorType(areaId, type)) return false;
    if (oldType != type)
    {
        // 换编辑器类型：该叶子的实例状态重置为新类型（key 保留）；同类型 no-op 保留状态。
        EditorInstanceState fresh;
        fresh.type = type;
        ws.instances[areaId] = std::move(fresh);
    }
    syncInstances(ws);
    return true;
}

bool WorkspaceModel::setRatio(app::AreaId splitId, float ratio)
{
    return current().tree.setRatio(splitId, ratio);
}

bool WorkspaceModel::setActiveArea(app::AreaId areaId)
{
    WorkspaceState& ws = current();
    if (!ws.tree.findArea(areaId)) return false;
    ws.tree.setActiveArea(areaId);
    return true;
}

app::AreaId WorkspaceModel::findView3D() const
{
    const WorkspaceState& ws = current();
    std::vector<app::AreaId> leaves;
    leaves.reserve(static_cast<std::size_t>(ws.tree.leafCount()));
    collectLeafIds(ws.tree.root(), leaves);
    for (app::AreaId id : leaves)
    {
        const app::AreaNode* leaf = ws.tree.findArea(id);
        if (leaf && leaf->editor == app::EditorType::View3D) return id;
    }
    return app::kInvalidAreaId;
}

EditorInstanceState* WorkspaceModel::instance(app::AreaId leafId)
{
    WorkspaceState& ws = current();
    auto it = ws.instances.find(leafId);
    return (it == ws.instances.end()) ? nullptr : &it->second;
}

const EditorInstanceState* WorkspaceModel::instance(app::AreaId leafId) const
{
    const WorkspaceState& ws = current();
    auto it = ws.instances.find(leafId);
    return (it == ws.instances.end()) ? nullptr : &it->second;
}

void WorkspaceModel::resetWorkspace(WorkspaceId id)
{
    const int idx = workspaceIndex(id);
    if (idx < 0) return;
    workspaces_[idx] = WorkspaceState(defaultWorkspaceEditor(id));
    syncInstances(workspaces_[idx]);
}

void WorkspaceModel::applyPresetLayouts()
{
    // W1-11 用户反馈：Properties 默认保持最小宽度 —— ratio 取布局允许的最大值（0.85），
    // 右侧 Properties 只占最小允许份额（0.15），把空间留给主编辑器。
    const float kAtomRatio     = 0.85f;
    const float kPeriodicRatio = 0.85f;
    const float kEnergyRatio   = 0.85f;

    for (int i = 0; i < kActiveWorkspaceCount; ++i)
    {
        const WorkspaceId id = static_cast<WorkspaceId>(i);
        const app::EditorType leftType = defaultWorkspaceEditor(id);
        float ratio = kPeriodicRatio;
        if (id == WorkspaceId::Atom)       ratio = kAtomRatio;
        else if (id == WorkspaceId::Energy) ratio = kEnergyRatio;

        WorkspaceState ws(leftType);
        const app::AreaId right = ws.tree.split(1, app::SplitAxis::Horizontal, app::EditorType::Properties);
        if (right != app::kInvalidAreaId)
        {
            if (const app::AreaNode* root = ws.tree.root())
                ws.tree.setRatio(root->id, ratio);
        }
        syncInstances(ws);
        workspaces_[i] = std::move(ws);
    }
    resetWorkspace(WorkspaceId::Edit);
}

void WorkspaceModel::resetAll()
{
    for (int i = 0; i < kWorkspaceCount; ++i)
        resetWorkspace(static_cast<WorkspaceId>(i));
    current_ = WorkspaceId::Atom;
}

bool WorkspaceModel::checkInvariants() const
{
    if (workspaceIndex(current_) < 0) return false;
    for (int i = 0; i < kWorkspaceCount; ++i)
    {
        const WorkspaceState& ws = workspaces_[i];
        if (!ws.tree.root()) return false;

        std::vector<app::AreaId> leaves;
        collectLeafIds(ws.tree.root(), leaves);
        if (ws.tree.leafCount() != static_cast<int>(leaves.size())) return false;
        if (ws.instances.size() != leaves.size()) return false;

        for (app::AreaId id : leaves)
        {
            const auto it = ws.instances.find(id);
            if (it == ws.instances.end()) return false;
            const app::AreaNode* leaf = ws.tree.findArea(id);
            if (!leaf) return false;
            if (leaf->editor != it->second.type) return false;
        }
        // active 必须指向现存叶子。
        if (!ws.tree.findArea(ws.tree.activeAreaId())) return false;
    }
    return true;
}

} // namespace ui

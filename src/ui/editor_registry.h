// src/ui/editor_registry.h
// W1-03：固定 10 类编辑器的静态元数据表（显示名 / 图标占位字符 / 可用条件 / 绘制入口签名）。
// 纯逻辑，不 include ImGui / GLFW / GLAD / GL / GLM；不做插件注册（表编译期固定）。
// 绘制实现由各编辑器迁移任务（W1-05..W1-07）填入表项的 draw 指针；nullptr 表示 host 画占位。
#pragma once

#include "app/layout.h"
#include "ui/workspace_model.h"

namespace chemistry
{
class ElementDatabase;
class ElectronConfigEngine;
}
namespace app
{
struct AtomState;
}
namespace orbital
{
struct CloudStats;
}

namespace ui
{

// 绘制环境：由 host 每帧填充（逻辑窗口尺寸与 DPI 缩放 + 共享会话数据指针）；不进全局状态。
struct EditorDrawEnv
{
    float winW = 0.0f;
    float winH = 0.0f;
    float uiScale = 1.0f;
    // W1-05 起：宿主从 app_state 取指针填入；任一为 nullptr 时编辑器应画占位或安全返回。
    const chemistry::ElementDatabase* elements = nullptr;
    const chemistry::ElectronConfigEngine* engine = nullptr;
    app::AtomState* atom = nullptr;
    // W1-07：渲染层上一次采样的电子云统计（由 main 经 host 传入；可空，云编辑器为空时显示 0 值）。
    const orbital::CloudStats* cloudStats = nullptr;
};

using EditorDrawFn = void (*)(const app::Rect& rect, EditorInstanceState& instance, const EditorDrawEnv& env);

struct EditorMeta
{
    app::EditorType type = app::EditorType::None;
    const char* name = "";          // 英文显示名（ASCII）
    char icon = '?';                // 图标占位字符（W3-02 图标集前用 ASCII 字符）
    bool available = false;         // 是否出现在 Change Editor 菜单（Edit 预留在 W1 不可选）
    bool multiInstance = true;      // 是否允许同工作区多实例（Q8：View3D false，其余 true）
    EditorDrawFn draw = nullptr;    // 绘制入口；nullptr = host 画占位
};

// 固定 10 类：View3D / Outliner / Properties / Periodic / Energy / Schematic2D /
//            Library / Output / Preferences / Edit（预留）。
constexpr int kEditorKindCount = 10;

const EditorMeta* editorTable();                        // 固定 10 项（顺序固定）
const EditorMeta* editorMeta(app::EditorType type);     // 未收录（Empty / None / 未知）返回 nullptr
const char* editorDisplayName(app::EditorType type);    // 未收录返回 "Unknown"
char editorIcon(app::EditorType type);                  // 未收录返回 '?'
bool editorAvailable(app::EditorType type);
bool editorAllowsMultiInstance(app::EditorType type);
EditorDrawFn editorDrawFn(app::EditorType type);

// W1-05：把已迁移编辑器的绘制入口绑定到表项（host 初始化时调用一次；未绑定则为 nullptr）。
// 注册的是编译期已知的固定编辑器，不是插件注册。
void setEditorDrawFn(app::EditorType type, EditorDrawFn fn);

} // namespace ui

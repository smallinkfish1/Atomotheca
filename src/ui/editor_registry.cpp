// src/ui/editor_registry.cpp
// W1-03：编辑器元数据静态表（纯数据，无 ImGui / GL 依赖）。
#include "ui/editor_registry.h"

namespace ui
{

namespace
{

// 顺序固定；图标占位字符互不重复（ASCII）。draw 由 W1-05..W1-07 迁移任务经
// setEditorDrawFn()（host 初始化时）逐项绑定。
EditorMeta kEditors[kEditorKindCount] = {
    {app::EditorType::View3D,      "3D Viewport",    '3', true,  false, nullptr},
    {app::EditorType::Outliner,    "Outliner",       'O', true,  true,  nullptr},
    {app::EditorType::Properties,  "Properties",     'P', true,  true,  nullptr},
    {app::EditorType::Periodic,    "Periodic Table", 'T', true,  true,  nullptr},
    {app::EditorType::Energy,      "Energy Diagram", 'E', true,  true,  nullptr},
    {app::EditorType::Schematic2D, "2D Schematic",   '2', true,  true,  nullptr},
    {app::EditorType::Library,     "Library",        'L', true,  true,  nullptr},
    {app::EditorType::Output,      "Output",         '>', true,  true,  nullptr},
    {app::EditorType::Preferences, "Preferences",    '*', true,  true,  nullptr},
    {app::EditorType::Edit,        "Edit (Phase G)", '+', false, false, nullptr},
};

} // namespace

const EditorMeta* editorTable()
{
    return kEditors;
}

const EditorMeta* editorMeta(app::EditorType type)
{
    for (int i = 0; i < kEditorKindCount; ++i)
    {
        if (kEditors[i].type == type) return &kEditors[i];
    }
    return nullptr;
}

const char* editorDisplayName(app::EditorType type)
{
    const EditorMeta* meta = editorMeta(type);
    return meta ? meta->name : "Unknown";
}

char editorIcon(app::EditorType type)
{
    const EditorMeta* meta = editorMeta(type);
    return meta ? meta->icon : '?';
}

bool editorAvailable(app::EditorType type)
{
    const EditorMeta* meta = editorMeta(type);
    return meta ? meta->available : false;
}

bool editorAllowsMultiInstance(app::EditorType type)
{
    const EditorMeta* meta = editorMeta(type);
    return meta ? meta->multiInstance : false;
}

EditorDrawFn editorDrawFn(app::EditorType type)
{
    const EditorMeta* meta = editorMeta(type);
    return meta ? meta->draw : nullptr;
}

void setEditorDrawFn(app::EditorType type, EditorDrawFn fn)
{
    for (int i = 0; i < kEditorKindCount; ++i)
    {
        if (kEditors[i].type == type)
        {
            kEditors[i].draw = fn;
            return;
        }
    }
}

} // namespace ui

// src/ui/library_editor.h
// W1-07：Library 编辑器（示例分子列表；rect 内绘制，点击复用 scene::loadMoleculeFile 加载）。
#pragma once

#include "app/layout.h"
#include "ui/editor_registry.h"

namespace ui
{

// 在给定 rect 内绘制示例分子列表（assets/*.mol），点击加载到主场景。
void drawLibraryEditor(const app::Rect& rect, EditorInstanceState& instance, const EditorDrawEnv& env);

} // namespace ui

#pragma once
#include <imgui.h>

#include <bts_editor/application.h>
#include <bts_editor/geometry/scene_object.h>

namespace bts_editor {
void drawViewportAnnotations(const Application& app,
                             const Matrix& view,
                             const Matrix& projection,
                             ImVec2 origin,
                             ImVec2 size);
} // namespace bts_editor

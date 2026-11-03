#pragma once
#include <imgui.h>

#include <rgn_editor/application.h>
#include <rgn_editor/geometry/scene_object.h>

namespace rgn_editor {
void drawViewportAnnotations(const Application& app,
                             const Matrix& view,
                             const Matrix& projection,
                             ImVec2 origin,
                             ImVec2 size);
} // namespace rgn_editor

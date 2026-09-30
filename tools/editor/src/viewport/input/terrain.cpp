#include <algorithm>
#include <cstddef>
#include <exception>

#include <bts_editor/scene/terrain/terrain_brush.h>

#include "bts_editor/actors/definition.h"
#include "bts_editor/geometry/scene_object.h"
#include "bts_editor/scene/editing/scene_edit.h"
#include "frame.h"
// ImGuizmo requires ImGui first.
// clang-format off
#include <imgui.h>
#include <optional>
// clang-format on
namespace bts_editor::viewport_detail {
void ViewportFrame::brush(std::optional<Vec3> hit) {
    const auto& io = ImGui::GetIO();
    if (terrainEditor && hit
        && (app.tool == EditTool::raise || app.tool == EditTool::lower
            || app.tool == EditTool::flatten || app.tool == EditTool::smooth)) {
        app.brushHit = hit;
        if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
            TerrainBrush brush;
            brush.radius = app.brushRadius;
            brush.amount = app.brushStrength * std::min(io.DeltaTime, .1F)
                           * (app.tool == EditTool::lower ? -1.F : 1.F);
            brush.targetHeight = app.brushHeight;
            brush.operation = app.tool == EditTool::flatten  ? BrushOperation::flatten
                              : app.tool == EditTool::smooth ? BrushOperation::smooth
                                                             : BrushOperation::elevate;
            app.document.paint(*hit, brush, !app.brushEditing);
            app.brushEditing = true;
            app.changed();
        }
    }
}
void ViewportFrame::placeObject(std::optional<Vec3> hit, bool placeDropped) {
    if (terrainEditor && (ImGui::IsMouseClicked(ImGuiMouseButton_Left) || placeDropped)) {
        try {
            if (hit && app.tool != EditTool::select) {
                if (app.tool == EditTool::object) {
                    app.document.addObject(
                        makeObject(static_cast<ObjectKind>(app.objectKind), placement(app, *hit)));
                    app.selectedObject = static_cast<int>(app.document.objects().size() - 1);
                    app.selection = EditTarget::object;
                    app.changed();
                    app.tool = EditTool::select;
                }
                app.error.clear();
            }
        } catch (const std::exception& error) {
            app.error = error.what();
        }
    }
}
} // namespace bts_editor::viewport_detail

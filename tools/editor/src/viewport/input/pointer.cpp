#include <cmath>
#include <cstddef>
#include <exception>

#include "bts_editor/actors/definition.h"
#include "bts_editor/application.h"
#include "bts_editor/geometry/scene_object.h"
#include "bts_editor/scene/editing/scene_edit.h"
#include "frame.h"
// ImGuizmo requires ImGui first.
// clang-format off
#include <imgui.h>
#include <ImGuizmo.h>
// clang-format on
namespace bts_editor::viewport_detail {
Vec3 placement(const Application& app, Vec3 point) {
    if (app.snapEnabled) {
        point.x = std::round(point.x / app.gridSize) * app.gridSize;
        point.y = std::round(point.y / app.gridSize) * app.gridSize;
    }
    return point;
}

bool ViewportFrame::paletteDrop() {
    bool placeDropped = false;
    app.preview.reset();
    if (terrainEditor && ImGui::BeginDragDropTarget()) {
        if (const auto* payload = ImGui::AcceptDragDropPayload("SCENE_OBJECT")) {
            app.objectKind = *static_cast<const int*>(payload->Data);
            app.tool = EditTool::object;
            placeDropped = true;
        }
        ImGui::EndDragDropTarget();
    }
    return placeDropped;
}
void ViewportFrame::pointer(bool overGizmo, bool placeDropped) {
    const auto& io = ImGui::GetIO();
    if ((app.viewportHovered || placeDropped || app.drag.target != EditTarget::none)
        && !overGizmo) {
        Vec3 rayOrigin{}, rayDirection{};
        ImGuizmo::ComputeMouseRay(view.data(),
                                  projection.data(),
                                  io.MousePos,
                                  position,
                                  size,
                                  &rayOrigin.x,
                                  &rayDirection.x);
        auto hit = app.document.pick(rayOrigin, rayDirection);
        if (!hit && terrainEditor)
            hit = planeHit(rayOrigin, rayDirection, 0);
        if (terrainEditor && app.tool == EditTool::object && hit) {
            app.preview = makeObject(static_cast<ObjectKind>(app.objectKind), placement(app, *hit));
        }
        try {
            sceneViewportInput(app, rayOrigin, rayDirection, hit);
            brush(hit);
        } catch (const std::exception& error) {
            app.error = error.what();
        }
        placeObject(hit, placeDropped);
    }
}
} // namespace bts_editor::viewport_detail

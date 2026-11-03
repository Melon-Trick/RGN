#include <array>
#include <cstddef>
#include <exception>

#include "frame.h"
#include "rgn_editor/scene/editing/scene_edit.h"
// ImGuizmo requires ImGui first.
// clang-format off
#include <imgui.h>
#include <ImGuizmo.h>
// clang-format on
namespace rgn_editor::viewport_detail {
bool ViewportFrame::gizmo() {
    const auto& io = ImGui::GetIO();
    auto* drawList = ImGui::GetWindowDrawList();
    if (!ImGui::IsMouseDown(ImGuiMouseButton_Left))
        app.brushEditing = false;
    app.brushHit.reset();
    ImGuizmo::SetDrawlist(drawList);
    ImGuizmo::SetRect(position.x, position.y, size.x, size.y);
    if (!terrainEditor || app.drag.target != EditTarget::none || app.selection != EditTarget::object
        || app.selectedObject < 0
        || static_cast<std::size_t>(app.selectedObject) >= app.document.objects().size())
        return false;

    if (!io.WantTextInput) {
        if (ImGui::IsKeyPressed(ImGuiKey_W))
            app.gizmoOperation = 0;
        if (ImGui::IsKeyPressed(ImGuiKey_E))
            app.gizmoOperation = 1;
        if (ImGui::IsKeyPressed(ImGuiKey_R))
            app.gizmoOperation = 2;
    }
    auto object = app.document.objects()[static_cast<std::size_t>(app.selectedObject)];
    ImGuizmo::SetDrawlist(drawList);
    ImGuizmo::SetRect(position.x, position.y, size.x, size.y);
    ImGuizmo::SetOrthographic(false);
    const std::array<ImGuizmo::OPERATION, 3> operations{
        ImGuizmo::TRANSLATE, ImGuizmo::ROTATE, ImGuizmo::SCALE};
    const float snapValue = app.gizmoOperation == 0   ? app.gridSize
                            : app.gizmoOperation == 1 ? app.rotationSnap
                                                      : .1F;
    const std::array<float, 3> snap{snapValue, snapValue, snapValue};
    if (ImGuizmo::Manipulate(view.data(),
                             projection.data(),
                             operations.at(static_cast<std::size_t>(app.gizmoOperation)),
                             app.localAxes ? ImGuizmo::LOCAL : ImGuizmo::WORLD,
                             object.transform.data(),
                             nullptr,
                             app.snapEnabled ? snap.data() : nullptr)) {
        try {
            app.document.updateObject(
                static_cast<std::size_t>(app.selectedObject), object, !app.gizmoEditing);
            app.gizmoEditing = true;
            app.changed();
        } catch (const std::exception& error) {
            app.error = error.what();
        }
    }
    if (!ImGuizmo::IsUsing())
        app.gizmoEditing = false;
    return ImGuizmo::IsOver() || ImGuizmo::IsUsing();
}
} // namespace rgn_editor::viewport_detail

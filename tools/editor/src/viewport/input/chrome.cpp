#include <algorithm>
#include <cmath>
#include <cstddef>

#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "bts_editor/actors/definition.h"
#include "bts_editor/scene/editing/scene_edit.h"
#include "frame.h"
// ImGuizmo requires ImGui first.
// clang-format off
#include <imgui.h>
// clang-format on
namespace bts_editor::viewport_detail {
void ViewportFrame::toolbar() {
    if (ImGui::Button("Cadrer"))
        camera.frame(app.document.geometryBounds());
    if (terrainEditor) {
        ImGui::SameLine();
        ImGui::TextUnformatted("W / E / R : transformer | F : selection");
    }
    ImGui::SameLine();
    ImGui::TextDisabled("[Navigation souris]");
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("Droit : orbite | Milieu : deplacer | Molette : zoom | Clic : outil");
    if (app.tool != EditTool::select) {
        ImGui::SameLine();
        if (ImGui::Button("Terminer [Echap]") || ImGui::IsKeyPressed(ImGuiKey_Escape)) {
            if (app.tool == EditTool::waypoint || app.tool == EditTool::start
                || app.tool == EditTool::goal || app.tool == EditTool::center)
                app.popup = EditTarget::agent;
            app.tool = EditTool::select;
            app.pointToPlace = -1;
        }
    }
}
bool ViewportFrame::layout() {
    position = ImGui::GetCursorScreenPos();
    size = ImGui::GetContentRegionAvail();
    if (size.x < 1 || size.y < 1) {
        return false;
    }
    ImGui::InvisibleButton(
        "##scene",
        size,
        static_cast<ImGuiButtonFlags>(static_cast<unsigned>(ImGuiButtonFlags_MouseButtonLeft)
                                      | static_cast<unsigned>(ImGuiButtonFlags_MouseButtonRight)
                                      | static_cast<unsigned>(ImGuiButtonFlags_MouseButtonMiddle)));
    app.viewportHovered = ImGui::IsItemHovered();
    return true;
}
void ViewportFrame::cameraGestures() {
    const auto& io = ImGui::GetIO();
    auto eye = camera.eye();
    const auto forward = (camera.target - eye).normalized();
    const auto right = beyond_the_stars::cross(forward, Vec3{0, 0, 1}).normalized();
    const auto up = beyond_the_stars::cross(right, forward);
    if (app.viewportHovered) {
        camera.distance =
            std::clamp(camera.distance * std::exp(-io.MouseWheel * .12F), .001F, 1.e8F);
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Right))
            app.rightOrbit = false;
        if (ImGui::IsMouseDragging(ImGuiMouseButton_Right)) {
            app.rightOrbit = true;
            camera.yaw -= io.MouseDelta.x * .008F;
            camera.pitch = std::clamp(camera.pitch + io.MouseDelta.y * .008F, -1.55F, 1.55F);
        }
        if (ImGui::IsMouseDragging(ImGuiMouseButton_Middle))
            camera.target =
                camera.target
                + (right * (-io.MouseDelta.x) + up * io.MouseDelta.y) * (camera.distance / size.y);
    }
    camera.matrices(size.x / size.y, view, projection);
}
} // namespace bts_editor::viewport_detail

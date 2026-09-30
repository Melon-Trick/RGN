#include <optional>

#include <bts_editor/geometry/scene_object.h>
#include <bts_editor/scene/terrain/terrain_brush.h>
#include <bts_editor/viewport_annotations.h>

#include "bts_editor/rendering/scene_renderer.h"
#include "viewport/scene_view.h"
// ImGuizmo requires the ImGui declarations first.
// clang-format off
#include <imgui.h>
#include <ImGuizmo.h>
// clang-format on

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <exception>
#include <string>
#include <vector>

#include <bts_editor/application.h>
#include <bts_editor/scene/editing/scene_edit.h>

#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "bts_editor/scene/document.h"

namespace bts_editor {
namespace {
Vec3 placement(const Application& app, Vec3 point) {
    if (app.snapEnabled) {
        point.x = std::round(point.x / app.gridSize) * app.gridSize;
        point.y = std::round(point.y / app.gridSize) * app.gridSize;
    }
    return point;
}
void drawViewportContent(Application& app, bool terrainEditor) {
    auto& camera = terrainEditor ? app.terrainCamera : app.camera;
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
    const auto position = ImGui::GetCursorScreenPos();
    const auto size = ImGui::GetContentRegionAvail();
    if (size.x < 1 || size.y < 1) {
        return;
    }
    ImGui::InvisibleButton(
        "##scene",
        size,
        static_cast<ImGuiButtonFlags>(static_cast<unsigned>(ImGuiButtonFlags_MouseButtonLeft)
                                      | static_cast<unsigned>(ImGuiButtonFlags_MouseButtonRight)
                                      | static_cast<unsigned>(ImGuiButtonFlags_MouseButtonMiddle)));
    app.viewportHovered = ImGui::IsItemHovered();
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
    Matrix view{}, projection{};
    camera.matrices(size.x / size.y, view, projection);
    auto* drawList = ImGui::GetWindowDrawList();
    // Draw the render target before the overlay gizmo in the same ImGui command list.
    const auto image = app.renderer->image(
        terrainEditor ? 1U : 0U, static_cast<int>(size.x), static_cast<int>(size.y));
    drawList->AddImage(image.texture,
                       position,
                       {position.x + size.x, position.y + size.y},
                       image.flipped ? ImVec2{0, 1} : ImVec2{0, 0},
                       image.flipped ? ImVec2{1, 0} : ImVec2{1, 1});
    bool overGizmo = false;
    if (!ImGui::IsMouseDown(ImGuiMouseButton_Left))
        app.brushEditing = false;
    app.brushHit.reset();
    ImGuizmo::SetDrawlist(drawList);
    ImGuizmo::SetRect(position.x, position.y, size.x, size.y);
    if (terrainEditor && app.drag.target == EditTarget::none && app.selection == EditTarget::object
        && app.selectedObject >= 0
        && static_cast<std::size_t>(app.selectedObject) < app.document.objects().size()) {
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
        overGizmo = ImGuizmo::IsOver() || ImGuizmo::IsUsing();
    }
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
        } catch (const std::exception& error) {
            app.error = error.what();
        }
        if (terrainEditor && (ImGui::IsMouseClicked(ImGuiMouseButton_Left) || placeDropped)) {
            try {
                if (hit && app.tool != EditTool::select) {
                    if (app.tool == EditTool::object) {
                        app.document.addObject(makeObject(static_cast<ObjectKind>(app.objectKind),
                                                          placement(app, *hit)));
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
    drawScenePopups(app);
    const ApplicationSceneView source(app, terrainEditor);
    const auto statistics =
        app.renderer->render(terrainEditor ? 1U : 0U, {size.x, size.y, view, projection}, source);
    app.renderedVertices = statistics.vertices;
    app.hiddenPrimitives = statistics.hiddenPrimitives;
    drawViewportAnnotations(app, view, projection, position, size);
}
} // namespace
void drawViewport(Application& app) {
    ImGui::Begin("Espace 3D", nullptr, ImGuiWindowFlags_NoScrollbar);
    ImGuizmo::BeginFrame();
    if (ImGui::BeginTabBar("##workspaces")) {
        for (int i = 0; i < 2; ++i) {
            const auto flags =
                app.requestedTab == i ? ImGuiTabItemFlags_SetSelected : ImGuiTabItemFlags_None;
            if (ImGui::BeginTabItem(
                    i == 0 ? "Navigation & regions" : "Editeur de terrain", nullptr, flags)) {
                if (app.terrainWorkspace != (i == 1)) {
                    app.tool = EditTool::select;
                    app.gizmoEditing = false;
                    app.inspectorEditing = false;
                    app.drag = {};
                }
                app.terrainWorkspace = i == 1;
                drawViewportContent(app, i == 1);
                ImGui::EndTabItem();
            }
        }
        app.requestedTab = -1;
        ImGui::EndTabBar();
    }
    ImGui::End();
}
} // namespace bts_editor

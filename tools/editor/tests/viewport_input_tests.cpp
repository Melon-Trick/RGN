#include <exception>
#include <imgui.h>
#include <iostream>

#include "assertions.h"
#include "bts_editor/actors/definition.h"
#include "bts_editor/application.h"
#include "bts_editor/scene/editing/scene_edit.h"
#include "viewport/input/frame.h"
namespace {
using namespace bts_editor;
using editor_tests::require;
void brushAndPlacement() {
    Application app;
    app.terrainWorkspace = true;
    viewport_detail::ViewportFrame frame(app, true);
    frame.size = {800, 600};
    auto& io = ImGui::GetIO();
    io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
    ImGui::NewFrame();
    app.tool = EditTool::raise;
    const auto before = app.document.geometryBounds();
    const auto revision = app.document.revision;
    frame.brush(Vec3{});
    require(app.document.revision > revision && app.brushEditing
                && app.document.geometryBounds().max.z > before.max.z,
            "viewport brush updates geometry and its undo checkpoint");
    require(app.document.undo() && app.document.geometryBounds().max.z == before.max.z,
            "one gesture undo restores the original terrain");
    app.tool = EditTool::object;
    frame.placeObject(Vec3{2.2F, 3.7F, 0}, true);
    require(app.document.objects().size() == 1 && app.selection == EditTarget::object
                && app.tool == EditTool::select,
            "palette drop adds and selects the object");
    const auto& transform = app.document.objects().front().transform;
    require(transform[12] == 2 && transform[13] == 4, "placement preserves grid snapping");
    ImGui::EndFrame();
    io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
    ImGui::NewFrame();
    app.tool = EditTool::raise;
    viewport_detail::ViewportFrame navigation(app, false);
    const auto after = app.document.revision;
    navigation.brush(Vec3{});
    navigation.placeObject(Vec3{}, true);
    require(app.document.revision == after, "navigation viewport cannot sculpt or place");
    ImGui::EndFrame();
}
void cameraAdmission() {
    Application app;
    viewport_detail::ViewportFrame frame(app, true);
    frame.size = {800, 600};
    auto& io = ImGui::GetIO();
    io.AddMouseWheelEvent(0, 2);
    ImGui::NewFrame();
    const float distance = frame.camera.distance;
    frame.cameraGestures();
    require(frame.camera.distance == distance, "zoom outside viewport is ignored");
    app.viewportHovered = true;
    frame.cameraGestures();
    require(frame.camera.distance < distance && frame.camera.distance > 0,
            "hovered wheel zoom preserves positive camera distance");
    ImGui::EndFrame();
}
} // namespace
int main() {
    ImGui::CreateContext();
    auto& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = {800, 600};
    io.DeltaTime = 1.F / 60;
    io.BackendFlags = ImGuiBackendFlags_RendererHasTextures;
    io.Fonts->AddFontDefault();
    int result = 0;
    try {
        brushAndPlacement();
        cameraAdmission();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        result = 1;
    }
    ImGui::DestroyContext();
    return result;
}

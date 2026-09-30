#include <bts_editor/application.h>

#include "bts_editor/scene/editing/scene_edit.h"
#include "input/frame.h"
// clang-format off
#include <imgui.h>
#include <ImGuizmo.h>
// clang-format on
namespace bts_editor {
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
                viewport_detail::ViewportFrame frame(app, i == 1);
                frame.toolbar();
                if (frame.layout()) {
                    frame.cameraGestures();
                    frame.image();
                    const bool overGizmo = frame.gizmo();
                    const bool placeDropped = frame.paletteDrop();
                    frame.pointer(overGizmo, placeDropped);
                    frame.render();
                }
                ImGui::EndTabItem();
            }
        }
        app.requestedTab = -1;
        ImGui::EndTabBar();
    }
    ImGui::End();
}
} // namespace bts_editor

#include <cstddef>

#include "bts_editor/application.h"
#include "frame.h"
// ImGuizmo requires ImGui first.
// clang-format off
#include <imgui.h>
// clang-format on

#include <bts_editor/viewport_annotations.h>

#include "../scene_view.h"
namespace bts_editor::viewport_detail {
void ViewportFrame::image() const {
    auto* drawList = ImGui::GetWindowDrawList();
    // Draw the render target before the overlay gizmo in the same ImGui command list.
    const auto image = app.renderer->image(
        terrainEditor ? 1U : 0U, static_cast<int>(size.x), static_cast<int>(size.y));
    drawList->AddImage(image.texture,
                       position,
                       {position.x + size.x, position.y + size.y},
                       image.flipped ? ImVec2{0, 1} : ImVec2{0, 0},
                       image.flipped ? ImVec2{1, 0} : ImVec2{1, 1});
}
void ViewportFrame::render() {
    drawScenePopups(app);
    const ApplicationSceneView source(app, terrainEditor);
    const auto statistics =
        app.renderer->render(terrainEditor ? 1U : 0U, {size.x, size.y, view, projection}, source);
    app.renderedVertices = statistics.vertices;
    app.hiddenPrimitives = statistics.hiddenPrimitives;
    drawViewportAnnotations(app, view, projection, position, size);
}
} // namespace bts_editor::viewport_detail

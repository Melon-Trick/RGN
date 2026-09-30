#include <imgui.h>
#include <optional>

#include <bts_editor/application.h>
#include <bts_editor/viewport/selection.h>
namespace bts_editor {
void sceneViewportInput(Application& app, Vec3 origin, Vec3 direction, std::optional<Vec3> hit) {
    selection::apply(app,
                     {origin,
                      direction,
                      hit,
                      ImGui::IsMouseClicked(ImGuiMouseButton_Left),
                      ImGui::IsMouseDragging(ImGuiMouseButton_Left),
                      ImGui::IsMouseReleased(ImGuiMouseButton_Left),
                      ImGui::IsMouseReleased(ImGuiMouseButton_Right)});
}
} // namespace bts_editor

#include <cstddef>
#include <imgui.h>
#include <optional>
#include <string>
#include <utility>

#include <bts_editor/application.h>
#include <bts_editor/viewport/selection.h>

#include "bts_editor/actors/definition.h"
namespace bts_editor {
namespace {
class ApplicationSelection final : public selection::ISelectionHost {
public:
    explicit ApplicationSelection(Application& app) : app_(app) {}
    Vec3 actorPosition(std::size_t index) const override {
        return app_.actorPosition(index);
    }
    void changed() override {
        app_.changed();
    }
    void pause() override {
        app_.playing = false;
    }
    void fail(std::string message) override {
        app_.error = std::move(message);
    }

private:
    Application& app_;
};
} // namespace
void sceneViewportInput(Application& app, const selection::PointerInput& input) {
    ApplicationSelection host(app);
    selection::SelectionContext context{app.document,
                                        app.tool,
                                        app.selection,
                                        app.popup,
                                        app.drag,
                                        app.pointToPlace,
                                        app.selectedObject,
                                        app.terrainWorkspace,
                                        app.rightOrbit,
                                        app.snapEnabled ? app.gridSize : 0,
                                        host};
    selection::apply(context, input);
}
void sceneViewportInput(Application& app, Vec3 origin, Vec3 direction, std::optional<Vec3> hit) {
    sceneViewportInput(app,
                       {origin,
                        direction,
                        hit,
                        ImGui::IsMouseClicked(ImGuiMouseButton_Left),
                        ImGui::IsMouseDragging(ImGuiMouseButton_Left),
                        ImGui::IsMouseReleased(ImGuiMouseButton_Left),
                        ImGui::IsMouseReleased(ImGuiMouseButton_Right)});
}
} // namespace bts_editor

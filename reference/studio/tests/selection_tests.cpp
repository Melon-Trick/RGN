#include <cstddef>
#include <exception>
#include <iostream>
#include <string>
#include <utility>

#include <rgn_editor/viewport/selection.h>

#include "assertions.h"
#include "rgn_editor/actors/definition.h"
#include "rgn_editor/scene/document.h"
#include "rgn_editor/scene/editing/scene_edit.h"
namespace {
using namespace rgn_editor;
class Host final : public selection::ISelectionHost {
public:
    Vec3 actorPosition(std::size_t) const override {
        return {7, 0, 0};
    }
    void changed() override {
        ++changes;
    }
    void pause() override {
        ++pauses;
    }
    void fail(std::string message) override {
        failure = std::move(message);
    }
    int changes{}, pauses{};
    std::string failure;
};
void commandsWithoutApplication() {
    Document document{InitialScene::empty};
    document.actors.resize(1);
    document.view.selectedActor = -1;
    EditTool tool{EditTool::select};
    EditTarget selected{EditTarget::none}, popup{EditTarget::none};
    SceneDrag drag;
    int point = -1, object = -1;
    Host host;
    selection::SelectionContext context{
        document, tool, selected, popup, drag, point, object, false, false, 1, host};
    selection::PointerInput input{{7, 0, 10}, {0, 0, -1}, Vec3{7, 0, 0}, true};
    selection::apply(context, input);
    editor_tests::require(
        document.view.selectedActor == 0 && host.changes == 0 && host.pauses == 0,
        "inspection must pick the host pose without editing or requiring a runner");
    context.terrainWorkspace = true;
    input.leftClicked = false;
    input.rightReleased = true;
    selection::apply(context, input);
    editor_tests::require(popup == EditTarget::agent && host.pauses == 1,
                          "editing selection asks its host to pause through the shared contract");
    context.tool = EditTool::goal;
    input.leftClicked = true;
    input.rightReleased = false;
    input.hit = Vec3{9, 2, 0};
    selection::apply(context, input);
    editor_tests::require(document.actors[0].goal == Vec3{9, 2, 0} && host.changes == 1,
                          "editing changes the document and publishes through the injected host");
    document.view.selectedActor = 999;
    editor_tests::require(selection::selectedActor(document) == nullptr,
                          "invalid selected identity is rejected by the shared lookup");
}
} // namespace
int main() {
    try {
        commandsWithoutApplication();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}

#include "bts_editor/viewport/selection.h"

#include <cstddef>

#include <bts_editor/application.h>

#include "bts_editor/scene/editing/scene_edit.h"
#include "commands.h"
namespace bts_editor::selection {
void inspect(Application& app, const PointerInput& input, float limit) {
    app.drag = {};
    app.popup = EditTarget::none;
    if (input.leftClicked || input.rightReleased) {
        const int index = pickActor(app, input.origin, input.direction, limit);
        if (index >= 0) {
            app.document.view.selectedActor = index;
            app.selection = EditTarget::agent;
        }
    }
}
void drag(Application& app, const PointerInput& input) {
    if (input.leftDragging) {
        if (app.drag.update(
                app.document, input.origin, input.direction, app.snapEnabled ? app.gridSize : 0))
            app.changed();
    }
    if (input.leftReleased) {
        if (!app.drag.recorded && app.drag.target == EditTarget::agent)
            app.popup = EditTarget::agent;
        app.drag = {};
    }
}
void select(Application& app, const PointerInput& input, int actorIndex, bool right) {
    app.tool = EditTool::select;
    app.selection = EditTarget::none;
    app.selectedObject = -1;
    Vec3 position{};
    std::size_t index{};
    if (actorIndex >= 0) {
        app.document.view.selectedActor = actorIndex;
        app.selection = EditTarget::agent;
        index = static_cast<std::size_t>(actorIndex);
        position = app.actorPosition(index);
    } else {
        app.selectedObject = app.document.pickObject(input.origin, input.direction);
        if (app.selectedObject >= 0) {
            app.selection = EditTarget::object;
            index = static_cast<std::size_t>(app.selectedObject);
            const auto& transform = app.document.objects()[index].transform;
            position = {transform[12], transform[13], transform[14]};
        }
    }
    if (app.selection != EditTarget::none) {
        app.playing = false;
        if (right)
            app.popup = app.selection;
        else
            static_cast<void>(
                app.drag.begin(app.selection, index, position, input.origin, input.direction));
    }
}
} // namespace bts_editor::selection

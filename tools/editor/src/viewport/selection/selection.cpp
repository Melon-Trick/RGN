#include "bts_editor/viewport/selection.h"

#include <cstddef>

#include "bts_editor/scene/editing/scene_edit.h"
#include "commands.h"
namespace bts_editor::selection {
void inspect(SelectionContext& context, const PointerInput& input, float limit) {
    context.drag = {};
    context.popup = EditTarget::none;
    if (input.leftClicked || input.rightReleased) {
        const int index = pickActor(context, input.origin, input.direction, limit);
        if (index >= 0) {
            context.document.view.selectedActor = index;
            context.selection = EditTarget::agent;
        }
    }
}
void drag(SelectionContext& context, const PointerInput& input) {
    if (input.leftDragging) {
        if (context.drag.update(context.document, input.origin, input.direction, context.dragSnap))
            context.host.changed();
    }
    if (input.leftReleased) {
        if (!context.drag.recorded && context.drag.target == EditTarget::agent)
            context.popup = EditTarget::agent;
        context.drag = {};
    }
}
void select(SelectionContext& context, const PointerInput& input, int actorIndex, bool right) {
    context.tool = EditTool::select;
    context.selection = EditTarget::none;
    context.selectedObject = -1;
    Vec3 position{};
    std::size_t index{};
    if (actorIndex >= 0) {
        context.document.view.selectedActor = actorIndex;
        context.selection = EditTarget::agent;
        index = static_cast<std::size_t>(actorIndex);
        position = context.host.actorPosition(index);
    } else {
        context.selectedObject = context.document.pickObject(input.origin, input.direction);
        if (context.selectedObject >= 0) {
            context.selection = EditTarget::object;
            index = static_cast<std::size_t>(context.selectedObject);
            const auto& transform = context.document.objects()[index].transform;
            position = {transform[12], transform[13], transform[14]};
        }
    }
    if (context.selection != EditTarget::none) {
        context.host.pause();
        if (right)
            context.popup = context.selection;
        else
            static_cast<void>(context.drag.begin(
                context.selection, index, position, input.origin, input.direction));
    }
}
} // namespace bts_editor::selection

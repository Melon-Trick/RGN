#include <cstddef>
#include <limits>

#include "bts_editor/actors/definition.h"
#include "bts_editor/scene/document.h"
#include "bts_editor/scene/editing/scene_edit.h"
#include "bts_editor/view/view_options.h"
#include "bts_editor/viewport/selection.h"
#include "commands.h"
namespace bts_editor::selection {
ActorDefinition* selectedActor(Document& document) {
    const int index = document.view.selectedActor;
    return index >= 0 && static_cast<std::size_t>(index) < document.actors.size()
               ? &document.actors[static_cast<std::size_t>(index)]
               : nullptr;
}
void apply(SelectionContext& context, const PointerInput& input) {
    const float limit =
        input.hit && (context.terrainWorkspace || context.document.view.show(Layer::terrain))
                && !context.document.view.xray
            ? (*input.hit - input.origin).length()
            : std::numeric_limits<float>::max();
    if (!context.terrainWorkspace) {
        inspect(context, input, limit);
        return;
    }
    if (context.drag.target != EditTarget::none) {
        drag(context, input);
        return;
    }
    const int actorIndex = pickActor(context, input.origin, input.direction, limit);
    const bool right = input.rightReleased && !context.rightOrbit;
    if (right || (input.leftClicked && context.tool == EditTool::select)) {
        select(context, input, actorIndex, right);
        return;
    }
    if (!input.leftClicked || !input.hit)
        return;
    if (context.tool == EditTool::agent)
        placeAgent(context, *input.hit);
    else
        placeTarget(context, *input.hit);
}
} // namespace bts_editor::selection

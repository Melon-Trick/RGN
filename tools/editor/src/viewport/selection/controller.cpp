#include <limits>

#include <bts_editor/application.h>

#include "bts_editor/scene/editing/scene_edit.h"
#include "bts_editor/view/view_options.h"
#include "bts_editor/viewport/selection.h"
#include "commands.h"
namespace bts_editor::selection {
void apply(Application& app, const PointerInput& input) {
    const float limit = input.hit
                                && (app.terrainWorkspace || app.document.view.show(Layer::terrain))
                                && !app.document.view.xray
                            ? (*input.hit - input.origin).length()
                            : std::numeric_limits<float>::max();
    if (!app.terrainWorkspace) {
        inspect(app, input, limit);
        return;
    }
    if (app.drag.target != EditTarget::none) {
        drag(app, input);
        return;
    }
    const int actorIndex = pickActor(app, input.origin, input.direction, limit);
    const bool right = input.rightReleased && !app.rightOrbit;
    if (right || (input.leftClicked && app.tool == EditTool::select)) {
        select(app, input, actorIndex, right);
        return;
    }
    if (!input.leftClicked || !input.hit)
        return;
    if (app.tool == EditTool::agent)
        placeAgent(app, *input.hit);
    else
        placeTarget(app, *input.hit);
}
} // namespace bts_editor::selection

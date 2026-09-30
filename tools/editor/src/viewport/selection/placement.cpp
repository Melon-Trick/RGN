#include <beyond_the_stars/navigation/foundation/navigation_domain.h>

#include <cstddef>
#include <string>

#include <bts_editor/actors/body.h>

#include "bts_editor/actors/definition.h"
#include "bts_editor/scene/editing/scene_edit.h"
#include "bts_editor/viewport/selection.h"
#include "commands.h"
namespace bts_editor::selection {
void placeAgent(SelectionContext& context, Vec3 point) {
    if (context.document.actors.size() >= 128) {
        context.host.fail("Maximum 128 agents");
        return;
    }
    ActorDefinition actor;
    actor.name = "Agent " + std::to_string(context.document.actors.size() + 1);
    actor.start = point;
    actor.goal = actor.start + Vec3{4, 0, 0};
    context.document.actors.push_back(actor);
    context.document.view.selectedActor = static_cast<int>(context.document.actors.size() - 1);
    context.selectedObject = -1;
    context.selection = EditTarget::agent;
    context.popup = EditTarget::agent;
    context.tool = EditTool::select;
    context.host.changed();
}
void placeTarget(SelectionContext& context, Vec3 point) {
    auto* actor = selectedActor(context.document);
    if (!actor)
        return;
    if (actor->navigationDomain == beyond_the_stars::navigation_domains::volume)
        point.z +=
            bodyClearanceRadius(actor->body, actor->profile.radius, actor->profile.height, false)
            + context.document.voxelSize;
    if (context.tool == EditTool::start)
        actor->start = point;
    else if (context.tool == EditTool::goal)
        actor->goal = point;
    else if (context.tool == EditTool::waypoint) {
        if (context.pointToPlace >= 0
            && static_cast<std::size_t>(context.pointToPlace) < actor->behavior.points.size())
            actor->behavior.points[static_cast<std::size_t>(context.pointToPlace)] = point;
        else {
            if (actor->behavior.points.size() >= 256) {
                context.host.fail("Maximum 256 points");
                return;
            }
            actor->behavior.points.push_back(point);
        }
    } else if (context.tool == EditTool::center)
        actor->behavior.center = point;
    else
        return;
    context.host.changed();
    if (context.tool != EditTool::waypoint || context.pointToPlace >= 0) {
        context.tool = EditTool::select;
        context.popup = EditTarget::agent;
        context.pointToPlace = -1;
    }
}
} // namespace bts_editor::selection

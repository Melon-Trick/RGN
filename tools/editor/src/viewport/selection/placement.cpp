#include <beyond_the_stars/navigation/foundation/navigation_domain.h>

#include <cstddef>
#include <string>

#include <bts_editor/actors/body.h>
#include <bts_editor/application.h>

#include "bts_editor/actors/definition.h"
#include "bts_editor/scene/editing/scene_edit.h"
#include "commands.h"
namespace bts_editor::selection {
void placeAgent(Application& app, Vec3 point) {
    if (app.document.actors.size() >= 128) {
        app.error = "Maximum 128 agents";
        return;
    }
    ActorDefinition actor;
    actor.name = "Agent " + std::to_string(app.document.actors.size() + 1);
    actor.start = point;
    actor.goal = actor.start + Vec3{4, 0, 0};
    app.document.actors.push_back(actor);
    app.document.view.selectedActor = static_cast<int>(app.document.actors.size() - 1);
    app.selectedObject = -1;
    app.selection = EditTarget::agent;
    app.popup = EditTarget::agent;
    app.tool = EditTool::select;
    app.changed();
}
void placeTarget(Application& app, Vec3 point) {
    auto* actor = app.selectedActor();
    if (!actor)
        return;
    if (actor->navigationDomain == beyond_the_stars::navigation_domains::volume)
        point.z +=
            bodyClearanceRadius(actor->body, actor->profile.radius, actor->profile.height, false)
            + app.document.voxelSize;
    if (app.tool == EditTool::start)
        actor->start = point;
    else if (app.tool == EditTool::goal)
        actor->goal = point;
    else if (app.tool == EditTool::waypoint) {
        if (app.pointToPlace >= 0
            && static_cast<std::size_t>(app.pointToPlace) < actor->behavior.points.size())
            actor->behavior.points[static_cast<std::size_t>(app.pointToPlace)] = point;
        else {
            if (actor->behavior.points.size() >= 256) {
                app.error = "Maximum 256 points";
                return;
            }
            actor->behavior.points.push_back(point);
        }
    } else if (app.tool == EditTool::center)
        actor->behavior.center = point;
    else
        return;
    app.changed();
    if (app.tool != EditTool::waypoint || app.pointToPlace >= 0) {
        app.tool = EditTool::select;
        app.popup = EditTarget::agent;
        app.pointToPlace = -1;
    }
}
} // namespace bts_editor::selection

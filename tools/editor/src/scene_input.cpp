#include <beyond_the_stars/world/spatial/spatial_math.h>

#include <cstddef>
#include <imgui.h>
#include <limits>
#include <optional>
#include <string>

#include <bts_editor/actor_body.h>
#include <bts_editor/application.h>
#include <bts_editor/document.h>
#include <bts_editor/scene_edit.h>
namespace bts_editor {
namespace {
int pickActor(const Application& app, Vec3 origin, Vec3 direction, float limit) {
    int selectedActor = -1;
    for (std::size_t i = 0; i < app.document.actors.size(); ++i) {
        const auto& actor = app.document.actors[i];
        if (!actor.enabled)
            continue;
        const auto position = app.actorPosition(i);
        const auto hit = beyond_the_stars::rayBoxIntersection(
            actorBounds(position, actor.profile.radius, actor.profile.height),
            origin,
            direction,
            limit);
        if (hit && hit->entryDistance < limit) {
            limit = hit->entryDistance;
            selectedActor = static_cast<int>(i);
        }
    }
    return selectedActor;
}
} // namespace
void sceneViewportInput(Application& app, Vec3 origin, Vec3 direction, std::optional<Vec3> hit) {
    const float limit = hit && (app.terrainWorkspace || app.document.view.show(Layer::terrain))
                                && !app.document.view.xray
                            ? (*hit - origin).length()
                            : std::numeric_limits<float>::max();
    if (!app.terrainWorkspace) {
        app.drag = {};
        app.popup = EditTarget::none;
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)
            || ImGui::IsMouseReleased(ImGuiMouseButton_Right)) {
            const int index = pickActor(app, origin, direction, limit);
            if (index >= 0) {
                app.document.view.selectedActor = index;
                app.selection = EditTarget::agent;
            }
        }
        return;
    }
    if (app.drag.target != EditTarget::none) {
        if (ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
            if (app.drag.update(
                    app.document, origin, direction, app.snapEnabled ? app.gridSize : 0))
                app.changed();
        }
        if (ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
            if (!app.drag.recorded && app.drag.target == EditTarget::agent)
                app.popup = EditTarget::agent;
            app.drag = {};
        }
        return;
    }
    const int actorIndex = pickActor(app, origin, direction, limit);
    const bool right = ImGui::IsMouseReleased(ImGuiMouseButton_Right) && !app.rightOrbit;
    const bool left = ImGui::IsMouseClicked(ImGuiMouseButton_Left);
    if (right || (left && app.tool == EditTool::select)) {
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
            app.selectedObject = app.document.pickObject(origin, direction);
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
                    app.drag.begin(app.selection, index, position, origin, direction));
        }
        return;
    }
    if (!left || !hit)
        return;
    if (app.tool == EditTool::agent) {
        if (app.document.actors.size() >= 128) {
            app.error = "Maximum 128 agents";
            return;
        }
        ActorDefinition actor;
        actor.name = "Agent " + std::to_string(app.document.actors.size() + 1);
        actor.start = *hit;
        if (!app.document.groundMode)
            actor.start.z +=
                bodyClearanceRadius(actor.body, actor.profile.radius, actor.profile.height, false)
                + app.document.voxelSize;
        actor.goal = actor.start + Vec3{4, 0, 0};
        app.document.actors.push_back(actor);
        app.document.view.selectedActor = static_cast<int>(app.document.actors.size() - 1);
        app.selectedObject = -1;
        app.selection = EditTarget::agent;
        app.popup = EditTarget::agent;
        app.tool = EditTool::select;
        app.changed();
        return;
    }
    auto* actor = app.selectedActor();
    if (!actor)
        return;
    if (!app.document.groundMode)
        hit->z +=
            bodyClearanceRadius(actor->body, actor->profile.radius, actor->profile.height, false)
            + app.document.voxelSize;
    if (app.tool == EditTool::start)
        actor->start = *hit;
    else if (app.tool == EditTool::goal)
        actor->goal = *hit;
    else if (app.tool == EditTool::waypoint) {
        if (app.pointToPlace >= 0
            && static_cast<std::size_t>(app.pointToPlace) < actor->behavior.points.size())
            actor->behavior.points[static_cast<std::size_t>(app.pointToPlace)] = *hit;
        else {
            if (actor->behavior.points.size() >= 256) {
                app.error = "Maximum 256 points";
                return;
            }
            actor->behavior.points.push_back(*hit);
        }
    } else if (app.tool == EditTool::center)
        actor->behavior.center = *hit;
    else
        return;
    app.changed();
    if (app.tool != EditTool::waypoint || app.pointToPlace >= 0) {
        app.tool = EditTool::select;
        app.popup = EditTarget::agent;
        app.pointToPlace = -1;
    }
}
} // namespace bts_editor

#include "scene_view.h"

#include <cstddef>
#include <vector>

#include <bts_editor/application.h>
#include <bts_editor/inspection_view.h>

#include "beyond_the_stars/navigation/foundation/navigation_inspection.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/coordination/navigation_congestion.h"
#include "bts_editor/rendering/scene_renderer.h"
#include "bts_editor/scene/editing/scene_edit.h"
#include "bts_editor/view/view_options.h"
namespace bts_editor {
rendering::WorldView ApplicationSceneView::world() const {
    const auto& d = app_.document;
    return {d.triangles,
            d.actors,
            d.objects(),
            d.view,
            d.ground.cellSize,
            d.ground.cellHeight,
            d.voxelSize,
            d.formation.enabled};
}
beyond_the_stars::Aabb ApplicationSceneView::bounds() const {
    return app_.document.bounds();
}
rendering::EditorView ApplicationSceneView::editor() const {
    return {terrain_,
            app_.terrainWireframe,
            app_.grid,
            app_.tool == EditTool::select && app_.drag.target == EditTarget::none
                && app_.selection == EditTarget::object,
            app_.selection == EditTarget::agent,
            app_.selectedObject,
            app_.gridSize,
            app_.brushRadius,
            app_.terrainCamera.target,
            app_.brushHit,
            app_.preview ? &*app_.preview : nullptr};
}
bool ApplicationSceneView::current() const {
    return app_.runner.current(app_.document);
}
bool ApplicationSceneView::live() const {
    return app_.timelineIndex < 0;
}
double ApplicationSceneView::seconds() const {
    const auto* frame = app_.timelineFrame();
    return frame ? frame->seconds : app_.runner.seconds;
}
std::size_t ApplicationSceneView::simulatedActors() const {
    return app_.runner.actors().size();
}
int ApplicationSceneView::triangleOwner(std::size_t index) const {
    return app_.document.triangleOwner(index);
}
rendering::ActorView ApplicationSceneView::actor(std::size_t index) const {
    rendering::ActorView result;
    result.position = app_.actorPosition(index);
    if (!current())
        return result;
    const auto& state = app_.runner.actors().at(index);
    result.velocity = app_.actorVelocity(index);
    result.dynamics = app_.actorDynamics(index);
    result.route = &app_.actorRoute(index);
    const auto* frame = app_.timelineFrame();
    if (frame) {
        const auto& observed = frame->actors.at(index);
        result.guides = observed.route->guides;
        result.preview = observed.route->preview.get();
        result.trail = std::span(state.trail).first(observed.trailSize);
        result.reservedPoints =
            observed.route ? observed.route->reservations : state.reservedPoints;
    } else {
        if (state.actions)
            result.guides = state.actions->guides();
        result.preview = state.preview.get();
        result.trail = state.trail;
        result.reservedPoints = state.reservedPoints;
    }
    if (const auto& routing = state.retainedRouting; routing && routing->field)
        result.flow = {routing.get(), routing->field.get(), routing->provider->domain()};
    return result;
}
std::vector<const beyond_the_stars::NavigationInspection*>
ApplicationSceneView::inspections(const ViewOptions& view) const {
    return visibleInspections(app_.runner, view);
}
std::vector<beyond_the_stars::NavigationCongestionObservation>
ApplicationSceneView::traffic() const {
    return app_.runner.trafficObservations();
}
} // namespace bts_editor

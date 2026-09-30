#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <cstddef>

#include <bts_editor/actors/dynamics.h>
#include <bts_editor/application.h>
#include <bts_editor/scene/document.h>
namespace bts_editor {
void Camera::frame(Aabb bounds) {
    target = bounds.center();
    distance = std::max(bounds.size().length() * 1.2F, .01F);
}

void Application::changed() {
    ++document.revision;
    playing = false;
    accumulator = 0;
    timelineIndex = -1;
    replaying = false;
}
ActorDefinition* Application::selectedActor() {
    const int index = document.view.selectedActor;
    return index >= 0 && static_cast<std::size_t>(index) < document.actors.size()
               ? &document.actors[static_cast<std::size_t>(index)]
               : nullptr;
}
Vec3 Application::actorPosition(std::size_t index) const {
    if (!terrainWorkspace && runner.current(document))
        if (const auto* frame = timelineFrame())
            return frame->actors.at(index).position;
    return !terrainWorkspace && runner.current(document) ? runner.actors().at(index).position
                                                         : document.actors.at(index).start;
}
Vec3 Application::actorVelocity(std::size_t index) const {
    if (const auto* frame = timelineFrame())
        return frame->actors.at(index).velocity;
    return runner.actors().at(index).velocity;
}
const beyond_the_stars::PathResult& Application::actorRoute(std::size_t index) const {
    if (const auto* frame = timelineFrame())
        return frame->actors.at(index).route->result;
    return runner.actors().at(index).route;
}
const TimelineFrame* Application::timelineFrame() const {
    const auto& frames = runner.timeline().frames();
    return !terrainWorkspace && runner.current(document) && timelineIndex >= 0
                   && static_cast<std::size_t>(timelineIndex) < frames.size()
               ? &frames[static_cast<std::size_t>(timelineIndex)]
               : nullptr;
}
const DynamicsFrame* Application::actorDynamics(std::size_t index) const {
    if (terrainWorkspace || !runner.current(document))
        return nullptr;
    if (const auto* frame = timelineFrame()) {
        if (index < frame->actors.size() && frame->actors[index].dynamics)
            return &*frame->actors[index].dynamics;
        return nullptr;
    }
    if (index < runner.actors().size() && runner.actors()[index].model)
        return &runner.actors()[index].dynamics;
    return nullptr;
}
} // namespace bts_editor

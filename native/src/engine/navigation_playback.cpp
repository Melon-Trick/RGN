#include <rgn/engine/navigation_engine_frame.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/engine/navigation_playback.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/motion/control/movement_controller.h>

#include <utility>
namespace rgn::engine_detail {
namespace {
NavigationEngineAgentState facadeState(NavigationServiceState state) noexcept {
    switch (state) {
        case NavigationServiceState::idle:
            return NavigationEngineAgentState::idle;
        case NavigationServiceState::followingPath:
            return NavigationEngineAgentState::moving;
        case NavigationServiceState::executingTransition:
            return NavigationEngineAgentState::traversing;
        case NavigationServiceState::succeeded:
            return NavigationEngineAgentState::succeeded;
        case NavigationServiceState::failed:
            return NavigationEngineAgentState::failed;
        case NavigationServiceState::cancelled:
            return NavigationEngineAgentState::cancelled;
    }
    return NavigationEngineAgentState::unknown;
}

} // namespace
NavigationEngineFrame playbackFrame(NavigationEngineAgentHandle agent,
                                    NavigationServiceOutput output) {
    NavigationEngineFrame frame;
    frame.agent = agent;
    frame.request = output.request;
    frame.state = facadeState(output.state);
    frame.movement = std::move(output.movement);
    frame.progress = output.progress;
    frame.traversal = std::move(output.transition);
    frame.pathStatus = output.pathStatus;
    frame.destination = output.destination;
    frame.segmentIndex = output.segmentIndex;
    frame.segmentCount = output.segmentCount;
    frame.message = std::move(output.message);
    frame.driven = std::move(output.driven);
    return frame;
}

} // namespace rgn::engine_detail
namespace rgn {
NavigationEngineFrame NavigationPlayback::update(const MovementState& state, float deltaTime) {
    return engine_detail::playbackFrame(origin_, service_->update(agent_, state, deltaTime));
}
NavigationEngineFrame NavigationPlayback::status() const {
    return engine_detail::playbackFrame(origin_, service_->status(agent_));
}
} // namespace rgn

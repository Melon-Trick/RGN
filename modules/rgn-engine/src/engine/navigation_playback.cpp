#include <rgn/engine/agents/destination_queue.h>
#include <rgn/engine/navigation_engine_frame.h>
#include <rgn/engine/navigation_engine_runtime.h>
#include <rgn/engine/navigation_engine_scheduler.h>
#include <rgn/engine/navigation_engine_state.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/engine/navigation_playback.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>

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
NavigationEngineFrame requestFrame(NavigationEngineAgentHandle agent,
                                   const AgentRuntime& runtime,
                                   const AsyncRequestState& request) {
    NavigationEngineFrame frame;
    frame.agent = agent;
    const auto* destination = runtime.destinations.current();
    frame.destination = destination ? *destination : Vec3{};
    frame.state = NavigationEngineAgentState::awaitingPath;
    frame.message = "navigation request queued or planning";
    if (request.ready()) {
        const auto result = request.result();
        frame.state = request.state() == NavigationEngineRequestState::cancelled
                          ? NavigationEngineAgentState::cancelled
                          : NavigationEngineAgentState::failed;
        frame.pathStatus = result ? result->pathStatus : PathStatus::cancelled;
        frame.request = result ? result->request : 0;
        frame.message = result ? result->message : "navigation request cancelled before planning";
        if (frame.pathStatus == PathStatus::staleVolume)
            frame.state = NavigationEngineAgentState::awaitingPath;
    }
    return frame;
}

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

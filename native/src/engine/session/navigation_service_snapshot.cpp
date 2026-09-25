#include <beyond_the_stars/engine/session/navigation_service.h>
#include <beyond_the_stars/engine/session/navigation_service_state.h>
#include <beyond_the_stars/motion/control/navigation_motion_schedule.h>
#include <beyond_the_stars/navigation/foundation/memory/budget_allocator.h>

#include <cstddef>
#include <memory>
#include <utility>

namespace beyond_the_stars {
std::unique_ptr<NavigationService>
NavigationService::snapshotPlayback(NavigationAgentHandle handle) const {
    const auto* source = implementation_ ? implementation_->resolve(handle) : nullptr;
    if (!source || !source->plan || source->observation.noLocomotion
        || (source->state != NavigationServiceState::followingPath
            && source->state != NavigationServiceState::executingTransition
            && source->state != NavigationServiceState::succeeded)
        || !implementation_->remainingRouteCurrent(*source, source->segmentIndex))
        return {};
    auto result = std::make_unique<NavigationService>(implementation_->settings);
    auto& copy = *result->implementation_;
    if (!implementation_->actions.snapshotExternalTo(copy.actions, source->actionExecution))
        return {};
    copy.playbackSnapshot = true;
    copy.agents.resize(static_cast<std::size_t>(handle.index()) + 1);
    auto& slot = copy.agents[handle.index()];
    slot.generation = handle.generation();
    slot.value = foundation_detail::makeBudgetUnique<Implementation::Agent>(
        copy.agentMemory.get(), source->profile, source->controllerSettings, source->observation);
    auto& agent = *slot.value;
    if (source->controller.motionPlan()) {
        auto controller = snapshotMotionController(source->controller);
        if (!controller)
            return {};
        agent.controller = std::move(*controller);
    }
    agent.observedProgress = source->observedProgress;
    agent.arrivalTolerance = source->arrivalTolerance;
    agent.observationSeconds = source->observationSeconds;
    agent.observedEdge = source->observedEdge;
    agent.replanRequired = source->replanRequired;
    agent.state = source->state;
    agent.request = source->request;
    agent.destination = source->destination;
    agent.pathStatus = source->pathStatus;
    agent.route = source->route;
    agent.plan = source->plan;
    agent.segmentIndex = source->segmentIndex;
    agent.actionExecution = source->actionExecution;
    agent.message = source->message;
    copy.liveAgents = 1;
    copy.nextRequest = implementation_->nextRequest;
    for (const auto& segment : source->route.segments) {
        auto provider = segment.providerSnapshot.lock();
        if (provider)
            copy.playbackProviders.push_back(std::move(provider));
    }
    return result;
}
} // namespace beyond_the_stars

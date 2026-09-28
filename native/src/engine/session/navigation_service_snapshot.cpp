#include <beyond_the_stars/engine/session/navigation_service.h>
#include <beyond_the_stars/engine/session/navigation_service_state.h>
#include <beyond_the_stars/motion/actions/navigation_action_system.h>
#include <beyond_the_stars/motion/control/navigation_motion_schedule.h>
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/navigation/foundation/memory/budget_allocator.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>

#include <cstddef>
#include <memory>
#include <optional>
#include <utility>

namespace beyond_the_stars {
std::unique_ptr<NavigationService>
NavigationService::snapshotPlayback(NavigationAgentHandle handle) const {
    return implementation_ ? implementation_->snapshotPlayback(handle) : nullptr;
}
std::unique_ptr<NavigationService> NavigationService::Implementation::snapshotPlayback(
    NavigationAgentHandle handle,
    const MultiDomainPathResult* replacementRoute,
    const MotionPlan* replacementPlan,
    NavigationMoveRequestId replacementRequest) const {
    const auto* source = resolve(handle);
    const bool replacing = replacementRoute && replacementPlan;
    if (!source || source->observation.noLocomotion)
        return {};
    if (replacing) {
        if (source->actionExecution || !routeCurrent(*replacementRoute))
            return {};
    } else if (!source->plan
               || (source->state != NavigationServiceState::followingPath
                   && source->state != NavigationServiceState::executingTransition
                   && source->state != NavigationServiceState::succeeded
                   && !source->reservationRecoverable)
               || !remainingRouteCurrent(*source, source->segmentIndex))
        return {};
    auto result = std::make_unique<NavigationService>(settings);
    auto& copy = *result->implementation_;
    if (!actions.snapshotExternalTo(copy.actions,
                                    replacing ? std::nullopt : source->actionExecution))
        return {};
    copy.playbackSnapshot = true;
    copy.agents.resize(static_cast<std::size_t>(handle.index()) + 1);
    auto& slot = copy.agents[handle.index()];
    slot.generation = handle.generation();
    slot.value = foundation_detail::makeBudgetUnique<Implementation::Agent>(
        copy.agentMemory.get(), source->profile, source->controllerSettings, source->observation);
    auto& agent = *slot.value;
    if (!replacing)
        agent.controller.braking(source->controller.isBraking());
    if (!replacing && source->controller.motionPlan()) {
        auto controller = snapshotMotionController(source->controller);
        if (!controller)
            return {};
        agent.controller = std::move(*controller);
    }
    if (replacing) {
        agent.route = *replacementRoute;
        agent.plan = *replacementPlan;
        agent.request = replacementRequest;
        agent.pathStatus = agent.route.query.status;
        if (!copy.activateSegment(agent, 0))
            return {};
    } else {
        agent.observedProgress = source->observedProgress;
        agent.arrivalTolerance = source->arrivalTolerance;
        agent.observationSeconds = source->observationSeconds;
        agent.observedEdge = source->observedEdge;
        agent.replanRequired = source->replanRequired;
        agent.state =
            source->reservationRecoverable ? NavigationServiceState::followingPath : source->state;
        agent.request = source->request;
        agent.destination = source->destination;
        agent.pathStatus = source->pathStatus;
        agent.route = source->route;
        agent.plan = source->plan;
        agent.segmentIndex = source->segmentIndex;
        agent.actionExecution = source->actionExecution;
        agent.message = source->message;
    }
    copy.liveAgents = 1;
    copy.nextRequest = nextRequest;
    for (const auto& segment : agent.route.segments) {
        auto provider = segment.providerSnapshot.lock();
        if (provider)
            copy.playbackProviders.push_back(std::move(provider));
    }
    return result;
}
} // namespace beyond_the_stars

#include <beyond_the_stars/engine/diagnostics/navigation_diagnostics.h>
#include <beyond_the_stars/engine/routing/agent_route_planner.h>
#include <beyond_the_stars/engine/session/navigation_service.h>
#include <beyond_the_stars/engine/session/navigation_service_state.h>
#include <beyond_the_stars/motion/actions/navigation_action_system.h>
#include <beyond_the_stars/motion/agent/agent_profile.h>
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <limits>
#include <memory>
#include <mutex>
#include <optional>
#include <utility>

namespace beyond_the_stars {

std::optional<NavigationMoveRequestId>
NavigationService::navigate(NavigationAgentHandle agent,
                            Vec3 currentPosition,
                            Vec3 destination,
                            NavigationServiceRequestSettings settings) {
    if (!implementation_ || !currentPosition.finite() || !destination.finite() || !settings.valid())
        return std::nullopt;
    auto* selected = implementation_->resolve(agent);
    if (!selected || implementation_->nextRequest == 0
        || implementation_->nextRequest == std::numeric_limits<NavigationMoveRequestId>::max())
        return std::nullopt;

    const auto cancellation = std::make_shared<std::atomic_bool>(false);
    NavigationMoveRequestId request{};
    NavigationAgentProfile profile;
    {
        std::scoped_lock lock(selected->requestMutex);
        implementation_->resetRequest(*selected);
        selected->request = implementation_->nextRequest++;
        selected->destination = destination;
        selected->planningCancellation = cancellation;
        request = selected->request;
        profile = selected->profile;
    }
    AgentRouteQuery query;
    query.start = currentPosition;
    query.goal = destination;
    query.agent = std::move(profile);
    query.pathfinding = std::move(settings.pathfinding);
    query.pathfinding.execution.addRuntimeCancellationFlag(cancellation);
    query.routing = std::move(settings.routing);
    MultiDomainPathResult route = AgentRoutePlanner(implementation_->planner).findPath(query);

    // Fitting may be expensive. Do not hold requestMutex: cancellation must remain callable while
    // preparing a plan, and the cancellation check below prevents publishing abandoned work.
    std::optional<MotionPlan> prepared;
    if (route && !route.segments.empty() && !cancellation->load(std::memory_order_relaxed))
        prepared = MotionPlan::buildRoute(
            route,
            std::max(selected->profile.radius, query.pathfinding.traversal.agentRadius),
            selected->profile.height,
            selected->motionSettings,
            query.pathfinding.execution,
            [&](NavProviderId providerId, const Path& path) {
                const auto provider = implementation_->planner.provider(providerId);
                return provider ? provider->captureMotionConstraint(path) : nullptr;
            },
            implementation_->retainedBudget);

    std::scoped_lock lock(selected->requestMutex);
    selected->planningCancellation.reset();
    if (query.pathfinding.execution.cancellationRequested()
        || route.query.status == PathStatus::cancelled) {
        selected->route = {};
        selected->pathStatus = PathStatus::cancelled;
        selected->state = NavigationServiceState::cancelled;
        selected->message = "navigation request cancelled during planning";
        return request;
    }
    if (std::chrono::steady_clock::now() >= query.pathfinding.execution.deadline) {
        implementation_->fail(*selected,
                              PathStatus::timedOut,
                              "navigation deadline expired during motion preparation");
        return request;
    }
    if (prepared && prepared->status() == MotionPlanStatus::budgetExceeded) {
        implementation_->fail(
            *selected, PathStatus::budgetExceeded, "MotionPlan retained-payload budget exceeded");
        return request;
    }
    if (route && !implementation_->routeCurrent(route)) {
        implementation_->fail(
            *selected, PathStatus::staleVolume, "provider changed while preparing the motion plan");
        return request;
    }
    selected->route = std::move(route);
    selected->plan = std::move(prepared);
    selected->pathStatus = selected->route.query.status;
    if (!selected->route) {
        implementation_->fail(*selected,
                              selected->route.query.status,
                              selected->route.query.message.empty()
                                  ? "navigation route failed"
                                  : selected->route.query.message);
        return request;
    }
    if (selected->route.segments.empty() || !implementation_->activateSegment(*selected, 0)) {
        implementation_->fail(
            *selected, PathStatus::invalidRequest, "route contains no executable provider segment");
        return request;
    }
    selected->message.clear();
    implementation_->log(NavigationLogLevel::information, "navigation route accepted");
    return request;
}

} // namespace beyond_the_stars

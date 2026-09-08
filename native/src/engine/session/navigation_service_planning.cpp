#include <beyond_the_stars/engine/diagnostics/navigation_diagnostics.h>
#include <beyond_the_stars/engine/routing/agent_route_planner.h>
#include <beyond_the_stars/engine/session/navigation_service.h>
#include <beyond_the_stars/engine/session/navigation_service_state.h>
#include <beyond_the_stars/engine/session/service_planning.h>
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
#include <type_traits>
#include <utility>

namespace beyond_the_stars {

std::optional<NavigationMoveRequestId>
NavigationService::navigate(NavigationAgentHandle agent,
                            Vec3 currentPosition,
                            Vec3 destination,
                            NavigationServiceRequestSettings settings) {
    auto work = engine_detail::ServicePlanning::begin(
        *this, agent, currentPosition, destination, std::move(settings));
    if (!work)
        return std::nullopt;
    const auto request = work->request;
    engine_detail::ServicePlanning::prepare(*this, *work);
    static_cast<void>(engine_detail::ServicePlanning::publish(*this, std::move(*work)));
    return request;
}

std::optional<engine_detail::ServicePlanning::Work>
engine_detail::ServicePlanning::begin(NavigationService& service,
                                      NavigationAgentHandle agent,
                                      Vec3 start,
                                      Vec3 destination,
                                      NavigationServiceRequestSettings settings) {
    auto* implementation_ = service.implementation_.get();
    if (!implementation_ || !start.finite() || !destination.finite() || !settings.valid())
        return std::nullopt;
    auto* selected = implementation_->resolve(agent);
    if (!selected || implementation_->nextRequest == 0
        || implementation_->nextRequest == std::numeric_limits<NavigationMoveRequestId>::max())
        return std::nullopt;

    const auto cancellation = std::make_shared<std::atomic_bool>(false);
    Work work;
    static_assert(std::is_nothrow_move_constructible_v<Work>);
    work.agent = agent;
    work.cancellation = cancellation;
    auto& query = work.query;
    query.start = start;
    query.goal = destination;
    query.pathfinding = std::move(settings.pathfinding);
    query.pathfinding.execution.addRuntimeCancellationFlag(cancellation);
    query.routing = std::move(settings.routing);
    {
        std::scoped_lock lock(selected->requestMutex);
        // Stage every owning copy before cancelling/resetting the live request. Returning Work
        // after the acceptance boundary is a non-allocating move, including its optional owner.
        query.agent = selected->profile;
        work.motionSettings = selected->motionSettings;
        if (selected->planningCancellation)
            selected->planningCancellation->store(true, std::memory_order_relaxed);
        implementation_->resetRequest(*selected);
        selected->request = implementation_->nextRequest++;
        selected->destination = destination;
        selected->planningCancellation = cancellation;
        work.request = selected->request;
        selected->state = NavigationServiceState::idle;
    }
    return work;
}

void engine_detail::ServicePlanning::prepare(NavigationService& service, Work& work) {
    auto* implementation_ = service.implementation_.get();
    const auto& query = work.query;
    work.route = AgentRoutePlanner(implementation_->planner).findPath(query);
    auto& route = work.route;

    // Fitting may be expensive. Do not hold requestMutex: cancellation must remain callable while
    // preparing a plan, and the cancellation check below prevents publishing abandoned work.
    if (route && !route.segments.empty() && !query.pathfinding.execution.cancellationRequested())
        work.plan = MotionPlan::buildRoute(
            route,
            std::max(query.agent.radius, query.pathfinding.traversal.agentRadius),
            query.agent.height,
            work.motionSettings,
            query.pathfinding.execution,
            [&](NavProviderId providerId, const Path& path) {
                const auto provider = implementation_->planner.provider(providerId);
                return provider ? provider->captureMotionConstraint(path) : nullptr;
            },
            implementation_->retainedBudget);
}

bool engine_detail::ServicePlanning::publish(NavigationService& service, Work work) {
    auto* implementation_ = service.implementation_.get();
    auto* selected = implementation_->resolve(work.agent);
    if (!selected)
        return false;
    std::scoped_lock lock(selected->requestMutex);
    if (selected->request != work.request || selected->planningCancellation != work.cancellation)
        return false;
    auto& query = work.query;
    auto& route = work.route;
    auto& prepared = work.plan;
    selected->planningCancellation.reset();
    if (query.pathfinding.execution.cancellationRequested()
        || route.query.status == PathStatus::cancelled) {
        selected->route = {};
        selected->pathStatus = PathStatus::cancelled;
        selected->state = NavigationServiceState::cancelled;
        selected->message = "navigation request cancelled during planning";
        return true;
    }
    if (std::chrono::steady_clock::now() >= query.pathfinding.execution.deadline) {
        implementation_->fail(*selected,
                              PathStatus::timedOut,
                              "navigation deadline expired during motion preparation");
        return true;
    }
    if (prepared && prepared->status() == MotionPlanStatus::budgetExceeded) {
        implementation_->fail(
            *selected, PathStatus::budgetExceeded, "MotionPlan retained-payload budget exceeded");
        return true;
    }
    if (route && !implementation_->routeCurrent(route)) {
        implementation_->fail(*selected,
                              PathStatus::staleVolume,
                              "provider or transition changed while preparing the motion plan");
        return true;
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
        return true;
    }
    if (selected->route.segments.empty() || !implementation_->activateSegment(*selected, 0)) {
        implementation_->fail(
            *selected, PathStatus::invalidRequest, "route contains no executable provider segment");
        return true;
    }
    selected->message.clear();
    implementation_->log(NavigationLogLevel::information, "navigation route accepted");
    return true;
}

} // namespace beyond_the_stars

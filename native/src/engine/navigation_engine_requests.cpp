#include <beyond_the_stars/engine/navigation_engine_runtime.h>
#include <beyond_the_stars/engine/navigation_engine_scheduler.h>
#include <beyond_the_stars/engine/navigation_engine_settings.h>
#include <beyond_the_stars/engine/navigation_engine_state.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/engine/session/navigation_service.h>
#include <beyond_the_stars/engine/session/service_planning.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/coordination/navigation_congestion.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <memory>
#include <mutex>
#include <optional>
#include <utility>

namespace beyond_the_stars::engine_detail {

NavigationServiceRequestSettings captureRequestSettings(const NavigationEngineState& state,
                                                        const NavigationRequestSettings& settings) {
    NavigationServiceRequestSettings query{settings.pathfinding, settings.routing};
    // No observations means no added policy: preserve the provider's ordinary shortcuts/cache.
    // A concurrent update after empty() belongs to the next request, like any later observation.
    const NavigationCongestion* congestion = state.congestion.get();
    if (congestion && !congestion->empty())
        query.pathfinding.policies.generic =
            congestion->capture(query.pathfinding.policies.generic);
    return query;
}

std::shared_ptr<AsyncRequestState> scheduleAgentRequest(NavigationEngineState& state,
                                                        NavigationEngineAgentHandle agent,
                                                        Vec3 start,
                                                        Vec3 destination,
                                                        const NavigationRequestSettings& settings) {
    const auto binding = state.agents.resolve(agent);
    if (!binding || !binding->runtime)
        return {};
    auto request = state.scheduler.submit(
        settings.priority, [&state, agent, start, destination, settings](const auto& async) {
            const auto rejectCancelled = [&] {
                async->reject({NavigationEngineStatus::cancelled,
                               0,
                               PathStatus::cancelled,
                               "navigation request cancelled or superseded"});
            };
            std::optional<ServicePlanning::Work> work;
            {
                std::scoped_lock lock(state.operationMutex);
                const auto current = state.agents.resolve(agent);
                if (async->cancelled() || !current || !current->runtime
                    || current->runtime->asyncRequest.load() != async) {
                    rejectCancelled();
                    return;
                }
                auto query = captureRequestSettings(state, settings);
                query.pathfinding.execution.addRuntimeCancellationFlag(async->cancellationFlag());
                work = ServicePlanning::begin(
                    state.service, current->serviceAgent, start, destination, std::move(query));
            }
            if (!work) {
                async->reject({NavigationEngineStatus::invalidInput,
                               0,
                               PathStatus::invalidRequest,
                               "navigation request could not be prepared"});
                return;
            }
            // Only owned request data and internally synchronized planner/provider snapshots.
            // Agent updates, cancellation and other agents do not wait for search or fitting.
            ServicePlanning::prepare(state.service, *work);
            std::scoped_lock lock(state.operationMutex);
            const auto current = state.agents.resolve(agent);
            if (!current || !current->runtime || current->runtime->asyncRequest.load() != async
                || !ServicePlanning::publish(state.service, std::move(*work))) {
                rejectCancelled();
                return;
            }
            auto output = state.service.status(current->serviceAgent);
            if (output.state == NavigationServiceState::cancelled || async->cancelled()) {
                async->reject({NavigationEngineStatus::cancelled,
                               output.request,
                               PathStatus::cancelled,
                               std::move(output.message)});
            } else if (output.state == NavigationServiceState::failed) {
                async->reject({output.pathStatus == PathStatus::budgetExceeded
                                   ? NavigationEngineStatus::budgetExceeded
                                   : NavigationEngineStatus::noRoute,
                               output.request,
                               output.pathStatus,
                               std::move(output.message)});
            } else {
                async->complete({NavigationEngineStatus::success,
                                 output.request,
                                 output.pathStatus,
                                 std::move(output.message)});
            }
        });
    if (request)
        binding->runtime->asyncRequest.store(request);
    return request;
}

} // namespace beyond_the_stars::engine_detail

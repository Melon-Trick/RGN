#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_state.h>
#include <rgn/engine/session/service_planning.h>
#include <rgn/planning/coordination/navigation_congestion.h> // IWYU pragma: keep -- complete captured congestion source.
#include <rgn/planning/coordination/traffic_query_policy.h>

#include <cstddef>
#include <memory>
#include <mutex>
#include <new>
#include <optional>
#include <span>
#include <utility>
#include <vector>

#include "rgn/engine/navigation_engine_types.h"
#include "rgn/engine/session/navigation_service.h"
#include "rgn/motion/actions/navigation_action_system.h"
#include "rgn/motion/control/navigation_reservation_recovery.h"
#include "rgn/motion/control/navigation_reserved_traffic.h"
#include "rgn/motion/control/navigation_traffic_arbitration.h"
#include "rgn/navigation/foundation/navigation_types.h"
#include "rgn/planning/coordination/navigation_reservations.h"
#include "rgn/planning/core/navigation_pathing_types.h"

namespace rgn {
NavigationReservedTrafficResult NavigationEngine::reconsiderReservations(
    NavigationReservations& table,
    std::span<const NavigationReservationObservation<NavigationEngineAgentHandle>> observations,
    const NavigationTrafficSettings& traffic,
    const NavigationReservationRecoverySettings& recovery) {
    NavigationReservedTrafficResult result;
    result.traffic.decision = NavigationTrafficDecision::failed;
    result.traffic.status = PathStatus::invalidRequest;
    if (!implementation_ || observations.empty() || !traffic.valid() || !recovery.valid()
        || recovery.braking || traffic.forecastTimeStep != recovery.timeStep)
        return result;
    if (observations.size() > recovery.maximumAgents) {
        result.traffic.status = PathStatus::budgetExceeded;
        return result;
    }
    std::scoped_lock lock(implementation_->operationMutex);
    try {
        if (!implementation_->congestion)
            return result;
        const auto capture = implementation_->congestion->capture();
        const auto stamp = table.info();
        if (!capture || !stamp.revision)
            return result;
        std::vector<engine_detail::AgentBinding> bindings;
        std::vector<NavigationMoveRequestId> requests;
        std::vector<engine_detail::ServicePlanning::ReservationReplan> queries;
        bindings.reserve(observations.size());
        requests.reserve(observations.size());
        queries.reserve(observations.size());
        for (const auto& observation : observations) {
            const auto binding = implementation_->agents.resolve(observation.agent);
            if (!binding || !binding->runtime || !observation.valid())
                return result;
            const auto& runtime = *binding->runtime;
            if (runtime.pendingRepath) {
                result.traffic.status = PathStatus::staleVolume;
                return result;
            }
            if (runtime.asyncRequest.load()) {
                result.traffic = {};
                return result;
            }
            const auto request = implementation_->service.status(binding->serviceAgent).request;
            const auto& clock = runtime.groupTrafficClock;
            if (clock && clock->table == &table && clock->revision == stamp.revision
                && clock->request == request && stamp.seconds >= clock->attempted
                && (stamp.seconds - clock->attempted < traffic.intervalSeconds
                    || (clock->switched
                        && stamp.seconds - *clock->switched < traffic.cooldownSeconds))) {
                result.traffic = {};
                return result;
            }
            NavigationServiceRequestSettings query{runtime.requestSettings.pathfinding,
                                                   runtime.requestSettings.routing};
            query.pathfinding.policies.generic =
                std::make_shared<planning_detail::TrafficQueryPolicy>(
                    capture, query.pathfinding.policies.generic);
            const auto* destination = runtime.destinations.current();
            queries.push_back({{binding->serviceAgent,
                                observation.state(),
                                observation.dynamics,
                                observation.actionPrediction},
                               destination ? std::optional<Vec3>{*destination} : std::nullopt,
                               std::move(query)});
            bindings.push_back(*binding);
            requests.push_back(request);
        }
        for (std::size_t i = 0; i < bindings.size(); ++i) {
            auto& clock = bindings[i].runtime->groupTrafficClock;
            const bool same = clock && clock->table == &table && clock->revision == stamp.revision
                              && clock->request == requests[i] && stamp.seconds >= clock->attempted;
            clock = engine_detail::AgentRuntime::GroupTrafficClock{&table,
                                                                   stamp.revision,
                                                                   requests[i],
                                                                   stamp.seconds,
                                                                   same ? clock->switched
                                                                        : std::nullopt};
        }
        result = engine_detail::ServicePlanning::reconsiderReservations(
            implementation_->service, table, queries, traffic, recovery, capture);
        if (result.traffic.decision == NavigationTrafficDecision::replaced)
            for (std::size_t i = 0; i < bindings.size(); ++i) {
                auto& runtime = *bindings[i].runtime;
                runtime.groupTrafficClock->switched = stamp.seconds;
                runtime.lastPosition = observations[i].state().position;
                runtime.hasObservation = true;
            }
    } catch (const std::bad_alloc&) {
        result.traffic.decision = NavigationTrafficDecision::failed;
        result.traffic.status = PathStatus::budgetExceeded;
    } catch (...) {
        result.traffic.decision = NavigationTrafficDecision::failed;
        result.traffic.status = PathStatus::invalidRequest;
    }
    return result;
}
} // namespace rgn

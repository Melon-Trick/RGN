#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_state.h>
#include <rgn/engine/session/service_planning.h>
#include <rgn/planning/coordination/navigation_congestion.h> // IWYU pragma: keep -- complete captured congestion source.
#include <rgn/planning/coordination/traffic_query_policy.h>
#include <rgn/planning/core/navigation_query_policy.h>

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
namespace {
// A synchronous attempt under Engine's existing operation lock. The native
// ServicePlanning port owns candidate preparation, physical comparison and
// admission. This owner freezes the Engine read-set and distinguishes the fact
// "attempt charged" from "replacement published"; a refusal refunds neither
// the attempt clock nor native work. Borrowed inputs/callbacks cannot escape or
// reenter Engine. Typed traffic results retain their existing meanings.
class ReservedTrafficAttempt final {
public:
    ReservedTrafficAttempt(
        engine_detail::NavigationEngineState& selectedEngine,
        NavigationReservations& selectedTable,
        std::span<const NavigationReservationObservation<NavigationEngineAgentHandle>>
            selectedObservations,
        const NavigationTrafficSettings& selectedTraffic,
        const NavigationReservationRecoverySettings& selectedRecovery,
        NavigationReservedTrafficResult& selectedResult)
        : engine(selectedEngine), table(selectedTable), observations(selectedObservations),
          traffic(selectedTraffic), recovery(selectedRecovery), result(selectedResult) {}
    ReservedTrafficAttempt(const ReservedTrafficAttempt&) = delete;
    ReservedTrafficAttempt& operator=(const ReservedTrafficAttempt&) = delete;
    ReservedTrafficAttempt(ReservedTrafficAttempt&&) = delete;
    ReservedTrafficAttempt& operator=(ReservedTrafficAttempt&&) = delete;
    ~ReservedTrafficAttempt() = default;

    void run() {
        if (!captureSource())
            return;
        bindings.reserve(observations.size());
        requests.reserve(observations.size());
        queries.reserve(observations.size());
        if (!captureMembers())
            return;
        recordAttempts();
        result = engine_detail::ServicePlanning::reconsiderReservations(
            engine.service, table, queries, traffic, recovery, capture);
        if (result.traffic.decision == NavigationTrafficDecision::replaced)
            publishReplacement();
    }

private:
    engine_detail::NavigationEngineState& engine;
    NavigationReservations& table;
    std::span<const NavigationReservationObservation<NavigationEngineAgentHandle>> observations;
    const NavigationTrafficSettings& traffic;
    const NavigationReservationRecoverySettings& recovery;
    NavigationReservedTrafficResult& result;
    // Queries release captured policy borrowers before the source and bindings,
    // in the same reverse destruction order as the original operation.
    std::shared_ptr<const NavigationQueryPolicy> capture;
    NavigationReservationInfo stamp;
    std::vector<engine_detail::AgentBinding> bindings;
    std::vector<NavigationMoveRequestId> requests;
    std::vector<engine_detail::ServicePlanning::ReservationReplan> queries;

    bool captureSource() {
        if (!engine.congestion)
            return false;
        capture = engine.congestion->capture();
        stamp = table.info();
        return capture && stamp.revision;
    }
    bool cooling(const engine_detail::AgentRuntime& runtime,
                 NavigationMoveRequestId request) const {
        const auto& clock = runtime.groupTrafficClock;
        return clock && clock->table == &table && clock->revision == stamp.revision
               && clock->request == request && stamp.seconds >= clock->attempted
               && (stamp.seconds - clock->attempted < traffic.intervalSeconds
                   || (clock->switched
                       && stamp.seconds - *clock->switched < traffic.cooldownSeconds));
    }
    bool captureMember(
        const NavigationReservationObservation<NavigationEngineAgentHandle>& observation) {
        const auto binding = engine.agents.resolve(observation.agent);
        if (!binding || !binding->runtime || !observation.valid())
            return false;
        const auto& runtime = *binding->runtime;
        if (runtime.pendingRepath) {
            result.traffic.status = PathStatus::staleVolume;
            return false;
        }
        if (runtime.asyncRequest.load()) {
            result.traffic = {};
            return false;
        }
        const auto request = engine.service.status(binding->serviceAgent).request;
        if (cooling(runtime, request)) {
            result.traffic = {};
            return false;
        }
        NavigationServiceRequestSettings query{runtime.requestSettings.pathfinding,
                                               runtime.requestSettings.routing};
        query.pathfinding.policies.generic = std::make_shared<planning_detail::TrafficQueryPolicy>(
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
        return true;
    }
    bool captureMembers() {
        for (const auto& observation : observations)
            if (!captureMember(observation))
                return false;
        return true;
    }
    void recordAttempts() {
        // Only a complete captured group may publish attempt metadata. This is
        // an attempt fact, before admission, and does not grant movement authority.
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
    }
    void publishReplacement() {
        // ServicePlanning has already published and installed the replacement.
        // This nonallocating metadata publication neither advances a body nor
        // acknowledges any external host effect.
        for (std::size_t i = 0; i < bindings.size(); ++i) {
            auto& runtime = *bindings[i].runtime;
            runtime.groupTrafficClock->switched = stamp.seconds;
            runtime.lastPosition = observations[i].state().position;
            runtime.hasObservation = true;
        }
    }
};
} // namespace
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
        ReservedTrafficAttempt attempt(
            *implementation_, table, observations, traffic, recovery, result);
        attempt.run();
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

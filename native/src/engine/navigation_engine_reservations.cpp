#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_runtime.h>
#include <beyond_the_stars/engine/navigation_engine_state.h>
#include <beyond_the_stars/engine/session/service_planning.h>

#include <cstddef>
#include <mutex>
#include <optional>
#include <span>
#include <vector>

#include "beyond_the_stars/engine/navigation_engine_types.h"
#include "beyond_the_stars/engine/session/navigation_service.h"
#include "beyond_the_stars/motion/control/navigation_reservation_recovery.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/coordination/navigation_reservations.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"

namespace beyond_the_stars {
namespace {
NavigationReservationRecovery reconcileReservations(
    engine_detail::NavigationEngineState* implementation_,
    NavigationReservations& table,
    std::span<const NavigationReservationObservation<NavigationEngineAgentHandle>> observations,
    const NavigationReservationRecoverySettings& settings,
    bool replan) {
    NavigationReservationRecovery result;
    if (!implementation_ || !settings.valid() || observations.empty())
        return result;
    if (observations.size() > settings.maximumAgents) {
        result.status = PathStatus::budgetExceeded;
        result.conflict.status = ReservationStatus::budgetExceeded;
        return result;
    }
    std::scoped_lock lock(implementation_->operationMutex);
    std::vector<NavigationReservationObservation<NavigationAgentHandle>> group;
    group.reserve(observations.size());
    std::vector<engine_detail::ServicePlanning::ReservationReplan> requests;
    if (replan)
        requests.reserve(observations.size());
    for (std::size_t i = 0; i < observations.size(); ++i) {
        result.failedAgent = i;
        const auto binding = implementation_->agents.resolve(observations[i].agent);
        if (!binding || !binding->runtime)
            return result;
        if (!replan && binding->runtime->pendingRepath) {
            result.status = PathStatus::staleVolume;
            result.conflict.status = ReservationStatus::stale;
            return result;
        }
        const auto pending = binding->runtime->asyncRequest.load();
        if (pending)
            return result;
        group.push_back({binding->serviceAgent, observations[i].observed});
        if (replan) {
            const auto* destination = binding->runtime->destinations.current();
            requests.push_back({group.back(),
                                destination ? std::optional<Vec3>{*destination} : std::nullopt,
                                engine_detail::captureRequestSettings(
                                    *implementation_, binding->runtime->requestSettings)});
        }
    }
    result = replan ? engine_detail::ServicePlanning::replanReservations(
                          implementation_->service, table, requests, settings)
                    : implementation_->service.recoverReservations(table, group, settings);
    if (result.status == PathStatus::success)
        for (const auto& observation : observations) {
            const auto binding = implementation_->agents.resolve(observation.agent);
            binding->runtime->lastPosition = observation.observed.position;
            binding->runtime->hasObservation = true;
            if (replan)
                binding->runtime->pendingRepath = false;
        }
    return result;
}
} // namespace
NavigationReservationRecovery NavigationEngine::recoverReservations(
    NavigationReservations& table,
    std::span<const NavigationReservationObservation<NavigationEngineAgentHandle>> observations,
    const NavigationReservationRecoverySettings& settings) {
    return reconcileReservations(implementation_.get(), table, observations, settings, false);
}
NavigationReservationRecovery NavigationEngine::replanReservations(
    NavigationReservations& table,
    std::span<const NavigationReservationObservation<NavigationEngineAgentHandle>> observations,
    const NavigationReservationRecoverySettings& settings) {
    return reconcileReservations(implementation_.get(), table, observations, settings, true);
}
} // namespace beyond_the_stars

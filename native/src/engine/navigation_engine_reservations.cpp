#include <beyond_the_stars/engine/agents/destination_queue.h>
#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_runtime.h>
#include <beyond_the_stars/engine/navigation_engine_state.h>
#include <beyond_the_stars/engine/session/service_planning.h>
#include <beyond_the_stars/planning/coordination/formation_alternatives.h>

#include <cstddef>
#include <functional>
#include <limits>
#include <mutex>
#include <optional>
#include <span>
#include <utility>
#include <vector>

#include "beyond_the_stars/engine/navigation_engine_types.h"
#include "beyond_the_stars/engine/navigation_formation_execution.h"
#include "beyond_the_stars/engine/routing/navigation_reservation_route_catalog.h"
#include "beyond_the_stars/engine/session/navigation_service.h"
#include "beyond_the_stars/motion/control/navigation_reservation_recovery.h"
#include "beyond_the_stars/navigation/foundation/navigation_transform.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/coordination/navigation_formation.h"
#include "beyond_the_stars/planning/coordination/navigation_reservations.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"

namespace beyond_the_stars {
namespace {
struct FormationOperation {
    const NavigationTransform& frame;
    const NavigationFormationSettings& settings;
    std::span<const NavigationFormationSlot> slots;
    NavigationFormationResult& placement;
};
struct RouteAdmission {
    NavigationReservationRecovery
    operator()(NavigationService& service,
               NavigationReservations& table,
               std::span<const engine_detail::ServicePlanning::ReservationReplan> requests,
               const NavigationReservationRecoverySettings& settings,
               const std::function<PathStatus()>& generationCheck) const {
        return engine_detail::ServicePlanning::replanReservations(
            service, table, requests, settings, generationCheck);
    }
};
template <class Admission = RouteAdmission>
NavigationReservationRecovery reconcileReservations(
    engine_detail::NavigationEngineState* implementation_,
    NavigationReservations& table,
    std::span<const NavigationReservationObservation<NavigationEngineAgentHandle>> observations,
    const NavigationReservationRecoverySettings& settings,
    bool replan,
    std::span<const Vec3> destinations,
    FormationOperation* formation,
    Admission admission = {}) {
    NavigationReservationRecovery result;
    if (!implementation_ || !settings.valid() || observations.empty()
        || (!destinations.empty() && destinations.size() != observations.size()))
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
        group.push_back({binding->serviceAgent,
                         observations[i].state(),
                         observations[i].dynamics,
                         observations[i].actionPrediction});
        if (replan) {
            const auto* destination =
                destinations.empty() ? binding->runtime->destinations.current() : &destinations[i];
            requests.push_back({group.back(),
                                destination ? std::optional<Vec3>{*destination} : std::nullopt,
                                engine_detail::captureRequestSettings(
                                    *implementation_, binding->runtime->requestSettings),
                                !destinations.empty(),
                                binding->runtime->formationSlot});
        }
    }
    std::vector<Vec3> goals;
    engine_detail::ServicePlanning::FormationWork formed;
    if (formation) {
        result.failedAgent = std::numeric_limits<std::size_t>::max();
        formed =
            engine_detail::ServicePlanning::assignFormation(implementation_->service,
                                                            requests,
                                                            formation->frame,
                                                            formation->settings,
                                                            settings,
                                                            formation->slots,
                                                            implementation_->settings.workerCount);
        formation->placement = std::move(formed.placement);
        if (formation->placement.status != PathStatus::success) {
            result.status = formation->placement.status;
            return result;
        }
        goals.resize(observations.size());
        for (const auto& assignment : formation->placement.assignments)
            goals.at(assignment.agent - 1) = assignment.position;
        destinations = goals;
    }
    std::vector<runtime_detail::DestinationQueue> preparedDestinations;
    for (;;) {
        preparedDestinations.clear();
        if (!destinations.empty()) {
            preparedDestinations.reserve(destinations.size());
            for (std::size_t i = 0; i < destinations.size(); ++i) {
                preparedDestinations.emplace_back(implementation_->retention->retainedBudget.get());
                if (!preparedDestinations.back().reset(destinations[i]))
                    return result;
                requests[i].destination = destinations[i];
                requests[i].newRequest = true;
            }
        }
        result =
            replan
                ? admission(
                      implementation_->service, table, requests, settings, formed.generationCheck)
                : implementation_->service.recoverReservations(table, group, settings);
        if (!formation || result.status == PathStatus::success
            || (result.conflict.status != ReservationStatus::conflict
                && (result.conflict.status != ReservationStatus::budgetExceeded
                    || result.conflict.otherAgent == 0))
            || formation->settings.maximumAssignments == 1)
            break;
        formation_detail::Alternatives& alternatives = *formed.alternatives;
        auto next = alternatives.next(formed.control);
        next.evaluations += formed.evaluationOffset;
        next.shape = formation->placement.shape;
        next.columns = formation->placement.columns;
        next.narrowed = formation->placement.narrowed;
        formation->placement = std::move(next);
        if (formation->placement.status != PathStatus::success) {
            result.status = formation->placement.status;
            break;
        }
        for (const auto& assignment : formation->placement.assignments)
            goals.at(assignment.agent - 1) = assignment.position;
        destinations = goals;
    }
    if (result.status == PathStatus::success)
        for (std::size_t i = 0; i < observations.size(); ++i) {
            const auto& observation = observations[i];
            const auto binding = implementation_->agents.resolve(observation.agent);
            binding->runtime->lastPosition = observation.state().position;
            binding->runtime->hasObservation = true;
            if (replan)
                binding->runtime->pendingRepath = false;
            if (!destinations.empty()) {
                binding->runtime->destinations.swap(preparedDestinations[i]);
                binding->runtime->formationSlot =
                    formation ? formation->placement.assignments[i].slot : 0;
            }
        }
    return result;
}
} // namespace
NavigationReservationRecovery NavigationEngine::recoverReservations(
    NavigationReservations& table,
    std::span<const NavigationReservationObservation<NavigationEngineAgentHandle>> observations,
    const NavigationReservationRecoverySettings& settings) {
    return reconcileReservations(
        implementation_.get(), table, observations, settings, false, {}, nullptr);
}
NavigationReservationRecovery NavigationEngine::replanReservations(
    NavigationReservations& table,
    std::span<const NavigationReservationObservation<NavigationEngineAgentHandle>> observations,
    const NavigationReservationRecoverySettings& settings) {
    return reconcileReservations(
        implementation_.get(), table, observations, settings, true, {}, nullptr);
}
NavigationReservationRecovery NavigationEngine::navigateReservations(
    NavigationReservations& table,
    std::span<const NavigationReservationObservation<NavigationEngineAgentHandle>> observations,
    std::span<const Vec3> destinations,
    const NavigationReservationRecoverySettings& settings) {
    if (destinations.empty())
        return {};
    return reconcileReservations(
        implementation_.get(), table, observations, settings, true, destinations, nullptr);
}
NavigationReservationRouteCatalogResult NavigationEngine::replanReservationCatalog(
    NavigationReservations& table,
    std::span<const NavigationReservationObservation<NavigationEngineAgentHandle>> observations,
    const NavigationReservationRouteCatalogSettings& catalog,
    const NavigationReservationRecoverySettings& recovery) {
    NavigationReservationRouteCatalogResult result;
    result.catalog.recovery = reconcileReservations(
        implementation_.get(),
        table,
        observations,
        recovery,
        true,
        {},
        nullptr,
        [&](auto& service, auto& reservations, auto requests, const auto& settings, const auto&) {
            result = engine_detail::ServicePlanning::replanReservationCatalog(
                service, reservations, requests, settings, catalog);
            return std::move(result.catalog.recovery);
        });
    return result;
}
NavigationReservationRouteCatalogResult NavigationEngine::navigateReservationCatalog(
    NavigationReservations& table,
    std::span<const NavigationReservationObservation<NavigationEngineAgentHandle>> observations,
    std::span<const Vec3> destinations,
    const NavigationReservationRouteCatalogSettings& catalog,
    const NavigationReservationRecoverySettings& recovery) {
    NavigationReservationRouteCatalogResult result;
    if (destinations.empty())
        return result;
    result.catalog.recovery = reconcileReservations(
        implementation_.get(),
        table,
        observations,
        recovery,
        true,
        destinations,
        nullptr,
        [&](auto& service, auto& reservations, auto requests, const auto& settings, const auto&) {
            result = engine_detail::ServicePlanning::replanReservationCatalog(
                service, reservations, requests, settings, catalog);
            return std::move(result.catalog.recovery);
        });
    return result;
}
NavigationFormationExecution NavigationEngine::navigateFormation(
    NavigationReservations& table,
    std::span<const NavigationReservationObservation<NavigationEngineAgentHandle>> observations,
    const NavigationTransform& frame,
    const NavigationFormationSettings& formation,
    const NavigationReservationRecoverySettings& recovery,
    std::span<const NavigationFormationSlot> slots) {
    NavigationFormationExecution result;
    FormationOperation operation{frame, formation, slots, result.placement};
    result.admission = reconcileReservations(
        implementation_.get(), table, observations, recovery, true, {}, &operation);
    return result;
}
} // namespace beyond_the_stars

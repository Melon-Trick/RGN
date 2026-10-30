#include <rgn/engine/agents/destination_queue.h>
#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_runtime.h>
#include <rgn/engine/navigation_engine_state.h>
#include <rgn/engine/session/service_planning.h>
#include <rgn/planning/coordination/formation_alternatives.h>

#include <concepts>
#include <cstddef>
#include <functional>
#include <limits>
#include <mutex>
#include <optional>
#include <span>
#include <utility>
#include <vector>

#include "rgn/engine/navigation_engine_types.h"
#include "rgn/engine/navigation_formation_execution.h"
#include "rgn/engine/routing/navigation_reservation_route_catalog.h"
#include "rgn/engine/session/navigation_service.h"
#include "rgn/motion/control/navigation_reservation_recovery.h"
#include "rgn/navigation/foundation/navigation_transform.h"
#include "rgn/navigation/foundation/navigation_types.h"
#include "rgn/planning/coordination/navigation_formation.h"
#include "rgn/planning/coordination/navigation_reservations.h"
#include "rgn/planning/core/navigation_pathing_types.h"

namespace rgn {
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
// Admission is a synchronous statically substituted port: ordinary route recovery
// and catalog preparation return the same typed publication/refusal fact. Inputs
// and generation checks are borrowed only for the call; Engine's operationMutex
// stays held. Implementations must not reenter Engine or retain these views.
template <class Admission>
concept ReservationAdmissionPolicy =
    requires(Admission& admission,
             NavigationService& service,
             NavigationReservations& table,
             std::span<const engine_detail::ServicePlanning::ReservationReplan> requests,
             const NavigationReservationRecoverySettings& settings,
             const std::function<PathStatus()>& generationCheck) {
        {
            admission(service, table, requests, settings, generationCheck)
        } -> std::same_as<NavigationReservationRecovery>;
    };

// One owner for this serialized operation's captured intent, private destination
// queues and formation work. ServicePlanning owns route candidates/certification
// and native admission; only a successful result permits Engine state publication.
// Destroy private queues/formation before captured requests, still under the lock.
template <ReservationAdmissionPolicy Admission>
class ReservationReconciliation final {
public:
    ReservationReconciliation(
        engine_detail::NavigationEngineState& selectedImplementation,
        NavigationReservations& selectedTable,
        std::span<const NavigationReservationObservation<NavigationEngineAgentHandle>>
            selectedObservations,
        const NavigationReservationRecoverySettings& selectedSettings,
        bool selectedReplan,
        std::span<const Vec3> selectedDestinations,
        FormationOperation* selectedFormation,
        Admission& selectedAdmission,
        NavigationReservationRecovery& selectedResult)
        : implementation(selectedImplementation), table(selectedTable),
          observations(selectedObservations), settings(selectedSettings), replan(selectedReplan),
          destinations(selectedDestinations), formation(selectedFormation),
          admission(selectedAdmission), result(selectedResult) {}
    ReservationReconciliation(const ReservationReconciliation&) = delete;
    ReservationReconciliation& operator=(const ReservationReconciliation&) = delete;
    ReservationReconciliation(ReservationReconciliation&&) = delete;
    ReservationReconciliation& operator=(ReservationReconciliation&&) = delete;
    ~ReservationReconciliation() = default;

    void run() {
        group.reserve(observations.size());
        if (replan)
            requests.reserve(observations.size());
        if (!captureMembers() || !prepareFormation())
            return;
        for (;;) {
            if (!stageDestinations())
                return;
            admit();
            if (!mayTryFormationAlternative() || !advanceFormation())
                break;
        }
        if (result.status == PathStatus::success)
            publish();
    }

private:
    engine_detail::NavigationEngineState& implementation;
    NavigationReservations& table;
    std::span<const NavigationReservationObservation<NavigationEngineAgentHandle>> observations;
    const NavigationReservationRecoverySettings& settings;
    bool replan;
    std::span<const Vec3> destinations;
    FormationOperation* formation;
    Admission& admission;
    NavigationReservationRecovery& result;
    std::vector<NavigationReservationObservation<NavigationAgentHandle>> group;
    std::vector<engine_detail::ServicePlanning::ReservationReplan> requests;
    std::vector<Vec3> goals;
    engine_detail::ServicePlanning::FormationWork formed;
    std::vector<runtime_detail::DestinationQueue> preparedDestinations;

    bool captureMember(std::size_t i) {
        result.failedAgent = i;
        const auto binding = implementation.agents.resolve(observations[i].agent);
        if (!binding || !binding->runtime)
            return false;
        if (!replan && binding->runtime->pendingRepath) {
            result.status = PathStatus::staleVolume;
            result.conflict.status = ReservationStatus::stale;
            return false;
        }
        const auto pending = binding->runtime->asyncRequest.load();
        if (pending)
            return false;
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
                                    implementation, binding->runtime->requestSettings),
                                !destinations.empty(),
                                binding->runtime->formationSlot});
        }
        return true;
    }
    bool captureMembers() {
        for (std::size_t i = 0; i < observations.size(); ++i)
            if (!captureMember(i))
                return false;
        return true;
    }
    void captureFormationGoals() {
        for (const auto& assignment : formation->placement.assignments)
            goals.at(assignment.agent - 1) = assignment.position;
        destinations = goals;
    }
    bool prepareFormation() {
        if (!formation)
            return true;
        result.failedAgent = std::numeric_limits<std::size_t>::max();
        formed =
            engine_detail::ServicePlanning::assignFormation(implementation.service,
                                                            requests,
                                                            formation->frame,
                                                            formation->settings,
                                                            settings,
                                                            formation->slots,
                                                            implementation.settings.workerCount);
        formation->placement = std::move(formed.placement);
        if (formation->placement.status != PathStatus::success) {
            result.status = formation->placement.status;
            return false;
        }
        goals.resize(observations.size());
        captureFormationGoals();
        return true;
    }
    bool stageDestinations() {
        preparedDestinations.clear();
        if (destinations.empty())
            return true;
        preparedDestinations.reserve(destinations.size());
        for (std::size_t i = 0; i < destinations.size(); ++i) {
            preparedDestinations.emplace_back(implementation.retention->retainedBudget.get());
            if (!preparedDestinations.back().reset(destinations[i]))
                return false;
            requests[i].destination = destinations[i];
            requests[i].newRequest = true;
        }
        return true;
    }
    void admit() {
        result =
            replan ? admission(
                         implementation.service, table, requests, settings, formed.generationCheck)
                   : implementation.service.recoverReservations(table, group, settings);
    }
    bool mayTryFormationAlternative() const {
        return formation && result.status != PathStatus::success
               && (result.conflict.status == ReservationStatus::conflict
                   || (result.conflict.status == ReservationStatus::budgetExceeded
                       && result.conflict.otherAgent != 0))
               && formation->settings.maximumAssignments != 1;
    }
    bool advanceFormation() {
        formation_detail::Alternatives& alternatives = *formed.alternatives;
        auto next = alternatives.next(formed.control);
        next.evaluations += formed.evaluationOffset;
        next.shape = formation->placement.shape;
        next.columns = formation->placement.columns;
        next.narrowed = formation->placement.narrowed;
        formation->placement = std::move(next);
        if (formation->placement.status != PathStatus::success) {
            result.status = formation->placement.status;
            return false;
        }
        captureFormationGoals();
        return true;
    }
    void publish() {
        // Admission has already published the full native group. These nonallocating
        // updates transfer only Engine intent/observation state; they do not advance
        // a body or acknowledge any external physics transaction.
        for (std::size_t i = 0; i < observations.size(); ++i) {
            const auto& observation = observations[i];
            const auto binding = implementation.agents.resolve(observation.agent);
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
    }
};

template <ReservationAdmissionPolicy Admission = RouteAdmission>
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
    ReservationReconciliation preparation(*implementation_,
                                          table,
                                          observations,
                                          settings,
                                          replan,
                                          destinations,
                                          formation,
                                          admission,
                                          result);
    preparation.run();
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
} // namespace rgn

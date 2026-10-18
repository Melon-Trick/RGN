#include <rgn/engine/routing/navigation_reservation_route_catalog.h>
#include <rgn/engine/session/reservation_route_candidates.h>
#include <rgn/engine/session/reservation_route_occupancy.h>
#include <rgn/framework/memory/admission_peak_memory_resource.h>
#include <rgn/framework/memory/budget_memory_resource.h>
#include <rgn/motion/control/arrival/controller.h>
#include <rgn/motion/control/navigation_reservation_catalog.h>
#include <rgn/motion/control/reservation/candidate_view.h>
#include <rgn/motion/control/reservation/catalog_publication.h>
#include <rgn/motion/control/reservation/forecast.h>
#include <rgn/motion/control/reservation/forecast_view.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/planning/core/navigation_path.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <limits>
#include <memory>
#include <memory_resource>
#include <new>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include <rgn_editor/actors/definition.h>
#include <rgn_editor/actors/runtime/actor_state.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/timing.h>

#include "rgn/motion/control/movement_controller.h"
#include "rgn/motion/control/navigation_reservation_recovery.h"
#include "rgn/planning/coordination/navigation_reservations.h"
#include "rgn/planning/core/navigation_pathing_types.h"
#include "rgn_editor/scene/document.h"

namespace rgn_editor {
using namespace rgn;
namespace {
// Value adaptation only: a placed region remains authoritative for every route.
// Native subset containment and physical forecast admission remain mandatory;
// these helpers retain no actor, plan or callback and do not validate geometry.
std::optional<NavigationReservationDestination>
placedDestination(const ActorState& actor) noexcept {
    if (!actor.arrivalSubset)
        return std::nullopt;
    return NavigationReservationDestination{actor.arrivalSubset->position,
                                            actor.arrivalSubset->tolerance};
}
// Keep the captured region unless the alternative explicitly declares a new one.
// Two optional fixed-size regions: O(1) time/stack, no allocation or retention.
// Native geometry, route queries, forecasts and eventual destruction are separate.
std::optional<NavigationReservationDestination>
catalogRouteDestination(std::optional<NavigationReservationDestination> captured,
                        std::optional<NavigationReservationDestination> proposed) noexcept {
    return proposed ? proposed : captured;
}
NavigationReservationDestination catalogDestination(const ActorState& live,
                                                    const MotionPlan* base,
                                                    const ActorDefinition& definition) {
    if (const auto placed = placedDestination(live))
        return *placed;
    return {base ? base->path().points.back().position : live.position,
            base ? definition.controller.effectiveArrivalTolerance() : 0.F};
}
// Apply an arrival only to an unpublished candidate. Native containment and the
// controller factory own validation/construction and their costs; this adapter
// neither publishes a route nor changes the captured live region.
PathStatus prepareCatalogArrival(ActorState& candidate,
                                 const ActorState& live,
                                 const ActorState* base,
                                 const ActorDefinition& definition,
                                 const std::optional<NavigationReservationDestination>& arrival,
                                 bool formation) {
    if (!arrival)
        return PathStatus::success;
    const auto* plan = candidate.controller.motionPlan();
    if (candidate.actions || candidate.model || formation || !plan)
        return PathStatus::invalidRequest;
    const auto* basePlan =
        base ? (base->actions ? base->actions->motionPlan() : base->controller.motionPlan())
             : nullptr;
    if (!engine_detail::reservationArrivalSubsetFits(
            catalogDestination(live, basePlan, definition),
            {plan->path().points.back().position, arrival->tolerance}))
        return PathStatus::noPath;
    auto controller = motion_detail::makeArrivalRegionController(
        *plan, candidate.controller.agent(), definition.controller, arrival->tolerance);
    if (!controller)
        return PathStatus::invalidRequest;
    candidate.controller = std::move(*controller);
    return PathStatus::success;
}
} // namespace
bool Runner::prepareReservationCatalog(const Document& document) {
    reservationCatalog = {};
    if (actors_.empty())
        return true;
    const auto started = std::chrono::steady_clock::now();
    ++reservationRecoveryAttempts;
    reservationRecoverySeconds = seconds;
    const auto& limits = document.reservationRouteCatalog;
    auto settings = document.reservationRecovery;
    settings.step(timeStep);
    const auto reject = [&](std::size_t index, PathStatus status, const char* reason) {
        reservationCatalog.catalog.recovery.status = status;
        // Exhausting a physical route catalog can reject only this assignment. Keep the
        // native witness so the shared formation loop may try its configured alternatives.
        // Capacity, cancellation and invalid-input failures must not trigger that retry.
        if (status == PathStatus::noPath)
            actors_[index].reservationResult = reservationCatalog.catalog.recovery.conflict;
        reservationRecoveryMs = elapsedMilliseconds(started);
        return failReservation(index, "reservation_catalog_failed", reason);
    };
    if (!limits.valid() || !settings.valid() || settings.braking)
        return reject(0, PathStatus::invalidRequest, "Catalogue : configuration invalide");
    std::vector<std::size_t> indices, offsets;
    for (std::size_t i = 0; i < actors_.size(); ++i)
        if (actors_[i].reservation)
            indices.push_back(i);
    if (indices.empty())
        return true;
    if (indices.size() > settings.maximumAgents
        || indices.size() > std::numeric_limits<std::size_t>::max() / limits.maximumRoutes)
        return reject(indices.front(), PathStatus::budgetExceeded, "Catalogue : plafond d'agents");
    auto control = settings.cbsSettings.execution;
    for (const auto index : indices) {
        const auto& execution = document.actors[index].query.execution;
        control.deadline = std::min(control.deadline, execution.deadline);
        control.addRuntimeCancellationFlag(execution.cancellationFlag);
        for (const auto& flag : execution.runtimeCancellationFlags)
            control.addRuntimeCancellationFlag(flag);
    }
    settings.cbsSettings.control(control);
    const auto capacity = indices.size() * limits.maximumRoutes;
    RetainedMemoryBudget budget(limits.maximumBytes);
    std::optional<foundation_detail::BudgetMemoryResource> sharedMemory;
    if (settings.cbsSettings.sharedMemory())
        sharedMemory.emplace(*settings.cbsSettings.sharedMemory());
    foundation_detail::BudgetMemoryResource admission(
        budget,
        foundation_detail::BudgetMemoryResource::Reclamation::forbidden,
        sharedMemory ? &*sharedMemory : std::pmr::get_default_resource());
    foundation_detail::AdmissionPeakMemoryResource memory(
        budget, &admission, reservationCatalog.peakRetainedPreparationBytes);
    const auto overhead = sizeof(ActorState);
    if (capacity > limits.maximumBytes / overhead)
        return reject(indices.front(), PathStatus::budgetExceeded, "Catalogue : plafond memoire");
    auto retained = budget.tryReserve(capacity * overhead);
    std::vector<ActorState> candidates;
    std::pmr::vector<motion_detail::PreparedMotionForecast> prepared(&memory);
    std::pmr::vector<motion_detail::ReservationPreparedReadView> views(&memory);
    std::pmr::vector<motion_detail::ReservationCatalogReadView> catalogs(&memory);
    std::vector<engine_detail::ReservationRouteOccupant> occupants;
    if (indices.size() > (limits.maximumBytes - retained->bytes())
                             / sizeof(engine_detail::ReservationRouteOccupant)
        || !retained->resize(retained->bytes()
                             + indices.size() * sizeof(engine_detail::ReservationRouteOccupant)))
        return reject(indices.front(), PathStatus::budgetExceeded, "Catalogue : plafond de corps");
    occupants.reserve(indices.size());
    for (const auto index : indices) {
        const auto& actor = actors_[index];
        const auto placed = placedDestination(actor);
        occupants.push_back({actor.position,
                             actor.executionGoal(),
                             actor.reservation->centerOffset,
                             actor.reservation->radius,
                             actor.observedMovement().up,
                             placed ? placed->tolerance
                                    : document.actors[index].controller.effectiveArrivalTolerance(),
                             document.actors[index].controller.waypointTolerance});
    }
    candidates.reserve(capacity);
    try {
        // Admit actual forecast/adapter capacities before allocation. Owners and
        // their borrowed views stay stable through search and publication.
        prepared.reserve(capacity);
        views.reserve(capacity);
        catalogs.reserve(indices.size());
    } catch (const std::bad_alloc&) {
        return reject(
            indices.front(), PathStatus::budgetExceeded, "Catalogue : plafond de previsions");
    }
    offsets.reserve(indices.size());
    std::size_t points{};
    for (const auto index : indices) {
        const auto& live = actors_[index];
        const auto& definition = document.actors[index];
        if (live.actions && !live.actions->canWait())
            return reject(
                index, PathStatus::invalidRequest, "Catalogue : terminer l'action engagee");
        const auto begin = prepared.size();
        offsets.push_back(begin);
        const auto movable = live.runnable && !live.arrived && !live.parked;
        std::optional<QueryOptions> occupancy;
        for (std::size_t route = 0; route < (movable ? limits.maximumRoutes : 1); ++route) {
            auto queryDefinition = definition;
            auto& execution = queryDefinition.query.execution;
            execution.deadline = std::min(execution.deadline, control.deadline);
            execution.addRuntimeCancellationFlag(control.cancellationFlag);
            for (const auto& flag : control.runtimeCancellationFlags)
                execution.addRuntimeCancellationFlag(flag);
            if (traffic_ && !traffic_->empty())
                queryDefinition.query.policies.generic =
                    traffic_->capture(queryDefinition.query.policies.generic);
            // A private requery must retain the active execution region. Original
            // requested goals remain in live.targets and in the immutable document.
            // A held member needs no new controller. Its immutable observation is
            // forecast by the stationary schedule path and checked in the source region.
            auto arrival = movable ? placedDestination(live) : std::nullopt;
            if (route) {
                const auto& base = candidates[begin];
                const auto* plan =
                    base.actions ? base.actions->motionPlan() : base.controller.motionPlan();
                if (!plan)
                    break;
                try {
                    const auto alternative = engine_detail::prepareReservationRouteCandidate(
                        {*plan,
                         queryDefinition.query,
                         occupants,
                         catalogs.size(),
                         route,
                         limits,
                         settings.trackingMargin,
                         budget,
                         settings.cbsSettings.sharedMemory().get(),
                         occupancy});
                    if (alternative.status == PathStatus::noPath)
                        continue;
                    if (alternative.status != PathStatus::success || !alternative.query)
                        return reject(index, alternative.status, "Catalogue : capacite refusee");
                    queryDefinition.query = *alternative.query;
                    arrival = catalogRouteDestination(arrival, alternative.arrival);
                } catch (const std::bad_alloc&) {
                    return reject(
                        index, PathStatus::budgetExceeded, "Catalogue : plafond de corps");
                }
            }
            ActorState candidate;
            candidate.position = live.position;
            candidate.velocity = live.velocity;
            candidate.acceleration = live.acceleration;
            candidate.dynamics = live.dynamics;
            candidate.physicalSupport = live.physicalSupport;
            candidate.model = live.model;
            candidate.groundProvider = live.groundProvider;
            candidate.targets = live.targets;
            candidate.targetIndex = live.targetIndex;
            if (arrival)
                candidate.targets[candidate.targetIndex] = arrival->position;
            candidate.formationSlot = live.formationSlot;
            candidate.reservation = live.reservation;
            if (movable) {
                ++reservationCatalog.fineQueries;
                if (!planLeg(candidate, queryDefinition, document, false, false)) {
                    const auto status = candidate.route.status == PathStatus::success
                                            ? PathStatus::noPath
                                            : candidate.route.status;
                    if (route && status == PathStatus::noPath)
                        continue;
                    return reject(index, status, "Catalogue : route physique refusee");
                }
            } else {
                candidate.runnable = false;
                candidate.arrived = live.arrived;
                candidate.parked = live.parked;
            }
            const auto arrivalStatus = prepareCatalogArrival(candidate,
                                                             live,
                                                             route ? &candidates[begin] : nullptr,
                                                             definition,
                                                             arrival,
                                                             document.formation.enabled);
            if (arrivalStatus != PathStatus::success) {
                // Alternatives can be skipped, but every later route needs an admitted
                // base. Refuse an invalid base before indexing candidates[begin].
                if (route && arrivalStatus == PathStatus::noPath)
                    continue;
                return reject(index, arrivalStatus, "Catalogue : region d'arrivee refusee");
            }
            // A variant's exclusion policy is private to this candidate. Its immutable
            // path/field and physical plan suffice for CBS; keeping every solver capture
            // multiplies the terrain budget by agents * alternatives. Preserve the service
            // configuration so a selected variant can rebuild it on a later query.
            // The base route may share live agents' solved costs and must remain untouched.
            if (route && candidate.retainedRouting)
                candidate.retainedRouting->routes->clear();
            if (route && !arrival
                && std::ranges::equal(candidate.route.path.points,
                                      candidates[begin].route.path.points,
                                      {},
                                      &PathPoint::position,
                                      &PathPoint::position))
                continue;
            const auto forecast = NavigationMotionScheduleSettings{}
                                      .start(seconds)
                                      .step(timeStep)
                                      .steps(std::min(settings.maximumSteps,
                                                      settings.maximumPoints - points > 2
                                                          ? settings.maximumPoints - points - 2
                                                          : 1))
                                      .hold(settings.goalHoldSeconds)
                                      .offset(live.reservation->centerOffset);
            auto schedule = candidate.reservationForecast(definition, forecast, &memory, control);
            if (route && schedule.metadata.status == PathStatus::noPath)
                continue;
            if (schedule.metadata.status != PathStatus::success)
                return reject(index, schedule.metadata.status, "Catalogue : prevision refusee");
            if (schedule.points().size() > settings.maximumPoints - points)
                return reject(index, PathStatus::budgetExceeded, "Catalogue : plafond de points");
            const auto pathBytes = pathDynamicStorageBytes(candidate.route.path);
            const auto previous = retained->bytes();
            if (pathBytes > limits.maximumBytes - previous
                || schedule.metadata.points.capacity()
                       > (limits.maximumBytes - previous - pathBytes) / sizeof(NavigationTimedPoint)
                || !retained->resize(previous + pathBytes
                                     + schedule.metadata.points.capacity()
                                           * sizeof(NavigationTimedPoint)))
                return reject(
                    index, PathStatus::budgetExceeded, "Catalogue : plafond de previsions");
            points += schedule.points().size();
            prepared.push_back({*live.reservation,
                                live.observedMovement(),
                                std::move(schedule),
                                candidate.reservationCanWait(definition)});
            views.push_back(prepared.back().view());
            candidate.status = "Trajet CBS " + std::to_string(route);
            candidates.push_back(std::move(candidate));
            ++reservationCatalog.preparedRoutes;
        }
        const auto& base = candidates[begin];
        const auto* plan = base.actions ? base.actions->motionPlan() : base.controller.motionPlan();
        catalogs.push_back(
            {std::span<const motion_detail::ReservationPreparedReadView>{views}.subspan(begin),
             catalogDestination(live, plan, definition)});
    }
    reservationCatalog.peakRetainedPreparationBytes =
        std::max(reservationCatalog.peakRetainedPreparationBytes, budget.used());
    auto cbs = settings.cbsSettings;
    cbs.maximumBytes = std::min(cbs.maximumBytes, limits.maximumBytes - budget.used());
    if (cbs.maximumBytes == 0)
        return reject(indices.front(), PathStatus::budgetExceeded, "Catalogue : plafond CBS");
    reservationCatalog.catalog =
        motion_detail::publishCbsCatalogChecked(*reservations_,
                                                motion_detail::ReservationCandidateView(catalogs),
                                                settings,
                                                cbs,
                                                {},
                                                {},
                                                {});
    auto& result = reservationCatalog.catalog;
    reservationRecoveryMs = elapsedMilliseconds(started);
    if (result.recovery.status != PathStatus::success)
        return reject(
            indices[result.recovery.failedAgent < indices.size() ? result.recovery.failedAgent : 0],
            result.recovery.status,
            "Catalogue : aucune admission du groupe");
    for (std::size_t a = 0; a < indices.size(); ++a) {
        auto& live = actors_[indices[a]];
        const auto selected = offsets[a] + result.selectedRoutes[a];
        auto& candidate = candidates[selected];
        const auto forecast = prepared[selected].schedule.points();
        const auto& scheduled = result.recovery.schedules[a].points;
        live.actionReservationStart = seconds + scheduled[scheduled.size() - 2].seconds
                                      - forecast[forecast.size() - 2].seconds;
        if (candidate.runnable) {
            live.route = std::move(candidate.route);
            live.controller = std::move(candidate.controller);
            live.actions = std::move(candidate.actions);
            live.preview = std::move(candidate.preview);
            live.effectiveQuery = std::move(candidate.effectiveQuery);
            live.retainedRouting = std::move(candidate.retainedRouting);
            live.queryMs = candidate.queryMs;
            live.runnable = true;
        }
        live.reservedPoints = std::move(result.recovery.schedules[a].points);
        live.reservationResult = result.recovery.conflict;
        live.status.swap(candidate.status);
        ++live.routeRevision;
    }
    ++reservationRecoverySuccesses;
    return true;
}
} // namespace rgn_editor

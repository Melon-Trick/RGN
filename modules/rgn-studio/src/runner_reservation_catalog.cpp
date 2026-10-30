#include <rgn/engine/routing/navigation_reservation_route_catalog.h>
#include <rgn/engine/session/reservation_route_candidates.h>
#include <rgn/engine/session/reservation_route_occupancy.h>
#include <rgn/framework/memory/admission_peak_memory_resource.h>
#include <rgn/framework/memory/budget_memory_resource.h>
#include <rgn/motion/control/arrival/controller.h>
#include <rgn/motion/control/navigation_reservation_catalog.h>
#include <rgn/motion/control/navigation_reservation_execution.h>
#include <rgn/motion/control/reservation/candidate_view.h>
#include <rgn/motion/control/reservation/catalog/acquisition.h>
#include <rgn/motion/control/reservation/catalog_publication.h>
#include <rgn/motion/control/reservation/forecast.h>
#include <rgn/motion/control/reservation/forecast_view.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/planning/coordination/navigation_congestion.h>
#include <rgn/planning/core/navigation_path.h>
#include <rgn/planning/core/query_interruption.h>
#include <rgn/planning/core/query_options.h>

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
#include <rgn_editor/reporting/run_failure_code.h>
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
using RoutePreparation = motion_detail::CatalogRoutePreparation;
// Adapt native status into one synchronous private preparation transition. This
// preserves explicit optional noPath skips; other causes remain terminal.
std::optional<RoutePreparation> catalogRouteStatus(PathStatus status,
                                                   bool alternative,
                                                   const char* reason,
                                                   const char*& failureReason) {
    if (status == PathStatus::success)
        return std::nullopt;
    if (alternative && status == PathStatus::noPath)
        return RoutePreparation::skipped();
    failureReason = reason;
    return RoutePreparation::refused(status);
}
// Interpret only the native typed limit; foreign failures remain terminal.
// A successful forecast still has to fit the shared logical point grant.
std::optional<RoutePreparation> catalogForecastStatus(const motion_detail::MotionForecast& schedule,
                                                      motion_detail::MotionForecastLimit limit,
                                                      bool clampedSteps,
                                                      bool alternative,
                                                      std::size_t remaining,
                                                      const char*& failureReason) {
    if (limit == motion_detail::MotionForecastLimit::steps && clampedSteps)
        return RoutePreparation::pointLimited();
    if (auto outcome = catalogRouteStatus(
            schedule.metadata.status, alternative, "Catalogue : prevision refusee", failureReason))
        return outcome;
    if (schedule.points().size() > remaining)
        return RoutePreparation::pointLimited();
    return std::nullopt;
}
// Borrow the existing query-control/traffic ports; no polling, quota reset or
// observer is added. Traffic captures retain their original ownership contract.
void prepareCatalogQuery(QueryOptions& query,
                         const QueryControl& control,
                         const std::shared_ptr<NavigationCongestion>& traffic) {
    auto& execution = query.execution;
    query_detail::inheritQueryInterruption(execution, control);
    if (traffic && !traffic->empty())
        query.policies.generic = traffic->capture(query.policies.generic);
}
// Retain the adapter's existing dynamic payload on its owning lease. Packed
// points remain admitted by the forecast's PMR; only raw public point capacity
// is accounted here. The same overlap and overflow checks precede the resize.
bool retainCatalogForecast(RetainedMemoryBudget::Reservation& retained,
                           std::size_t maximumBytes,
                           std::size_t pathBytes,
                           std::size_t rawPointCapacity) {
    const auto previous = retained.bytes();
    return pathBytes <= maximumBytes - previous
           && rawPointCapacity
                  <= (maximumBytes - previous - pathBytes) / sizeof(NavigationTimedPoint)
           && retained.resize(previous + pathBytes
                              + rawPointCapacity * sizeof(NavigationTimedPoint));
}
NavigationMotionScheduleSettings
catalogForecastSettings(const NavigationReservationRecoverySettings& settings,
                        double seconds,
                        float timeStep,
                        std::size_t remaining,
                        const NavigationReservationExecution& execution) {
    // Preserve the existing structural allowance: two boundary knots and at
    // least one forecast step. This is not an increase of the user's point cap;
    // the caller still rejects an oversized physical result before retention.
    return NavigationMotionScheduleSettings{}
        .start(seconds)
        .step(timeStep)
        .steps(std::min(settings.maximumSteps, remaining > 2 ? remaining - 2 : 1))
        .hold(settings.goalHoldSeconds)
        .offset(execution.centerOffset);
}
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
RoutePreparation
catalogRouteRefusal(PathStatus status, const char* reason, const char*& failureReason) {
    failureReason = reason;
    return RoutePreparation::refused(status);
}
std::optional<RoutePreparation>
prepareCatalogAlternative(const engine_detail::ReservationRouteCandidateContext& context,
                          QueryOptions& query,
                          std::optional<NavigationReservationDestination>& arrival,
                          const char*& failureReason) {
    try {
        const auto alternative = engine_detail::prepareReservationRouteCandidate(context);
        if (alternative.status == PathStatus::noPath)
            return RoutePreparation::skipped();
        if (alternative.status != PathStatus::success || !alternative.query)
            return catalogRouteRefusal(
                alternative.status, "Catalogue : capacite refusee", failureReason);
        query = *alternative.query;
        arrival = catalogRouteDestination(arrival, alternative.arrival);
    } catch (const std::bad_alloc&) {
        return catalogRouteRefusal(
            PathStatus::budgetExceeded, "Catalogue : plafond de corps", failureReason);
    }
    return std::nullopt;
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
// A single synchronous Candidate owner under Runner's existing build/recovery
// call. Document, controls and actor indices are borrowed; private actors,
// forecasts and their views remain stable until publication/install or refusal.
// This context adds no execution authority, queue, navigation policy or retry.
struct Runner::ReservationCatalogPreparation {
    Runner& runner;
    const Document& document;
    const NavigationReservationRouteCatalogSettings& limits;
    const NavigationReservationRecoverySettings& settings;
    const QueryControl& control;
    std::span<const std::size_t> indices;
    std::chrono::steady_clock::time_point started;

    // Data dies before its lease, resources and ledgers. No borrowed catalog
    // view or producer callback escapes the synchronous publication call.
    RetainedMemoryBudget budget;
    std::optional<foundation_detail::BudgetMemoryResource> sharedMemory;
    foundation_detail::BudgetMemoryResource admission;
    foundation_detail::AdmissionPeakMemoryResource memory;
    std::optional<RetainedMemoryBudget::Reservation> retained;
    std::vector<ActorState> candidates;
    std::pmr::vector<motion_detail::PreparedMotionForecast> prepared;
    std::pmr::vector<motion_detail::ReservationPreparedReadView> views;
    std::pmr::vector<motion_detail::ReservationCatalogReadView> catalogs;
    std::pmr::vector<std::size_t> ownerSlots;
    std::pmr::vector<motion_detail::CatalogMemberAcquisition> members;
    // Keep one admitted occupancy capture per member across optional rounds.
    // N members retain O(N) query values plus O(N*N + sum(S_i)) region/stamp
    // payload, where S_i is that member's captured topology-stamp capacity.
    // Host policy captures, allocation and last-owner reclamation have separate
    // costs. All native payload stays charged; this is not a memory reduction.
    std::pmr::vector<std::optional<QueryOptions>> occupancy;
    motion_detail::CatalogAcquisitionResult acquisition;
    const char* failureReason{"Catalogue : preparation refusee"};
    std::vector<engine_detail::ReservationRouteOccupant> occupants;

    ReservationCatalogPreparation(Runner& selectedRunner,
                                  const Document& selectedDocument,
                                  const NavigationReservationRecoverySettings& selectedSettings,
                                  const QueryControl& selectedControl,
                                  std::span<const std::size_t> selectedIndices,
                                  std::chrono::steady_clock::time_point selectedStarted)
        : runner(selectedRunner), document(selectedDocument),
          limits(document.reservationRouteCatalog), settings(selectedSettings),
          control(selectedControl), indices(selectedIndices), started(selectedStarted),
          budget(limits.maximumBytes),
          sharedMemory(
              settings.cbsSettings.sharedMemory()
                  ? std::optional<foundation_detail::BudgetMemoryResource>{std::in_place,
                                                                           *settings.cbsSettings
                                                                                .sharedMemory()}
                  : std::optional<foundation_detail::BudgetMemoryResource>{}),
          admission(budget,
                    foundation_detail::BudgetMemoryResource::Reclamation::forbidden,
                    sharedMemory ? &*sharedMemory : std::pmr::get_default_resource()),
          memory(budget, &admission, runner.reservationCatalog.peakRetainedPreparationBytes),
          prepared(&memory), views(&memory), catalogs(&memory), ownerSlots(&memory),
          members(&memory), occupancy(&memory) {}
    ReservationCatalogPreparation(const ReservationCatalogPreparation&) = delete;
    ReservationCatalogPreparation& operator=(const ReservationCatalogPreparation&) = delete;
    ReservationCatalogPreparation(ReservationCatalogPreparation&&) = delete;
    ReservationCatalogPreparation& operator=(ReservationCatalogPreparation&&) = delete;
    ~ReservationCatalogPreparation() = default;

    static bool reject(Runner& runner,
                       std::size_t index,
                       PathStatus status,
                       const char* reason,
                       std::chrono::steady_clock::time_point started) {
        runner.reservationCatalog.catalog.recovery.status = status;
        // Preserve the native witness for the existing formation assignment loop.
        // Only noPath may permit that caller's configured alternatives; resource,
        // cancellation and invalid-input refusals never become implicit retries.
        if (status == PathStatus::noPath)
            runner.actors_[index].reservationResult =
                runner.reservationCatalog.catalog.recovery.conflict;
        runner.reservationRecoveryMs = elapsedMilliseconds(started);
        return runner.failReservation(index, RunFailureKind::reservationCatalogFailed, reason);
    }
    bool run() {
        if (!reserveStorage())
            return false;
        if (!prepareMembers())
            return false;
        return publish();
    }

private:
    bool reject(std::size_t index, PathStatus status, const char* reason) {
        return reject(runner, index, status, reason, started);
    }
    bool reserveStorage() {
        const auto capacity = indices.size() * limits.maximumRoutes;
        const auto overhead = sizeof(ActorState);
        if (capacity > limits.maximumBytes / overhead)
            return reject(
                indices.front(), PathStatus::budgetExceeded, "Catalogue : plafond memoire");
        retained = budget.tryReserve(capacity * overhead);
        if (!captureOccupants())
            return false;
        candidates.reserve(capacity);
        try {
            // Preserve actual PMR capacity admission and the original catch boundary.
            prepared.reserve(capacity);
            views.reserve(capacity);
            catalogs.reserve(indices.size());
            ownerSlots.resize(capacity);
            members.resize(indices.size());
            occupancy.resize(indices.size());
        } catch (const std::bad_alloc&) {
            return reject(
                indices.front(), PathStatus::budgetExceeded, "Catalogue : plafond de previsions");
        }
        return true;
    }
    bool captureOccupants() {
        if (indices.size() > (limits.maximumBytes - retained->bytes())
                                 / sizeof(engine_detail::ReservationRouteOccupant)
            || !retained->resize(retained->bytes()
                                 + indices.size()
                                       * sizeof(engine_detail::ReservationRouteOccupant)))
            return reject(
                indices.front(), PathStatus::budgetExceeded, "Catalogue : plafond de corps");
        occupants.reserve(indices.size());
        for (const auto index : indices) {
            const auto& actor = runner.actors_[index];
            const auto placed = placedDestination(actor);
            occupants.push_back(
                {actor.position,
                 actor.executionGoal(),
                 actor.reservation->centerOffset,
                 actor.reservation->radius,
                 actor.observedMovement().up,
                 placed ? placed->tolerance
                        : document.actors[index].controller.effectiveArrivalTolerance(),
                 document.actors[index].controller.waypointTolerance});
        }
        return true;
    }
    struct MemberProducer {
        ReservationCatalogPreparation& owner;
        const ActorState& live;
        const ActorDefinition& definition;
        std::size_t member, begin;
        bool movable;
        std::optional<QueryOptions>& occupancy;
        const char* failureReason{"Catalogue : preparation refusee"};
        ActorState
        makeCandidate(const std::optional<NavigationReservationDestination>& arrival) const {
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
            return candidate;
        }
        RoutePreparation prepare(std::size_t route, std::size_t remaining) {
            auto queryDefinition = definition;
            prepareCatalogQuery(queryDefinition.query, owner.control, owner.runner.traffic_);
            // A private requery must retain the active execution region. Original
            // requested goals remain in live.targets and in the immutable document.
            // A held member needs no new controller. Its immutable observation is
            // forecast by the stationary schedule path and checked in the source region.
            auto arrival = movable ? placedDestination(live) : std::nullopt;
            if (route) {
                const auto& base = owner.candidates[begin];
                const auto* plan =
                    base.actions ? base.actions->motionPlan() : base.controller.motionPlan();
                if (!plan)
                    return RoutePreparation::complete();
                if (auto outcome =
                        prepareCatalogAlternative({*plan,
                                                   queryDefinition.query,
                                                   owner.occupants,
                                                   member,
                                                   route,
                                                   owner.limits,
                                                   owner.settings.trackingMargin,
                                                   owner.budget,
                                                   owner.settings.cbsSettings.sharedMemory().get(),
                                                   occupancy},
                                                  queryDefinition.query,
                                                  arrival,
                                                  failureReason))
                    return *outcome;
            }
            auto candidate = makeCandidate(arrival);
            if (movable) {
                ++owner.runner.reservationCatalog.fineQueries;
                if (!owner.runner.planLeg(
                        candidate, queryDefinition, owner.document, false, false)) {
                    const auto status = candidate.route.status == PathStatus::success
                                            ? PathStatus::noPath
                                            : candidate.route.status;
                    return *catalogRouteStatus(
                        status, route != 0, "Catalogue : route physique refusee", failureReason);
                }
            } else {
                candidate.runnable = false;
                candidate.arrived = live.arrived;
                candidate.parked = live.parked;
            }
            const auto arrivalStatus =
                prepareCatalogArrival(candidate,
                                      live,
                                      route ? &owner.candidates[begin] : nullptr,
                                      definition,
                                      arrival,
                                      owner.document.formation.enabled);
            if (auto outcome = catalogRouteStatus(arrivalStatus,
                                                  route != 0,
                                                  "Catalogue : region d'arrivee refusee",
                                                  failureReason))
                return *outcome;
            // A variant's exclusion policy is private to this candidate. Its immutable
            // path/field and physical plan suffice for CBS; keeping every solver capture
            // multiplies the terrain budget by agents * alternatives. Preserve the service
            // configuration so a selected variant can rebuild it on a later query.
            // The base route may share live agents' solved costs and must remain untouched.
            if (route && candidate.retainedRouting)
                candidate.retainedRouting->routes->clear();
            if (route && !arrival
                && std::ranges::equal(candidate.route.path.points,
                                      owner.candidates[begin].route.path.points,
                                      {},
                                      &PathPoint::position,
                                      &PathPoint::position))
                return RoutePreparation::skipped();
            const auto forecast = catalogForecastSettings(
                owner.settings, owner.runner.seconds, timeStep, remaining, *live.reservation);
            motion_detail::MotionForecastLimit forecastLimit{};
            auto schedule = candidate.reservationForecast(
                definition, forecast, &owner.memory, owner.control, &forecastLimit);
            if (auto outcome =
                    catalogForecastStatus(schedule,
                                          forecastLimit,
                                          forecast.maximumSteps < owner.settings.maximumSteps,
                                          route != 0,
                                          remaining,
                                          failureReason))
                return *outcome;
            const auto pathBytes = pathDynamicStorageBytes(candidate.route.path);
            if (!retainCatalogForecast(*owner.retained,
                                       owner.limits.maximumBytes,
                                       pathBytes,
                                       schedule.metadata.points.capacity()))
                return catalogRouteRefusal(
                    PathStatus::budgetExceeded, "Catalogue : plafond de previsions", failureReason);
            const auto suppliedPoints = schedule.points().size();
            owner.prepared.push_back({*live.reservation,
                                      live.observedMovement(),
                                      std::move(schedule),
                                      candidate.reservationCanWait(definition)});
            candidate.status = "Trajet CBS " + std::to_string(route);
            owner.candidates.push_back(std::move(candidate));
            ++owner.runner.reservationCatalog.preparedRoutes;
            return RoutePreparation::retained(suppliedPoints);
        }
    };
    void captureReceipt() noexcept {
        runner.reservationCatalog.preparation = {
            acquisition.preparedMembers, acquisition.points, acquisition.pointLimited};
    }
    struct CohortProducer {
        ReservationCatalogPreparation& owner;
        motion_detail::CatalogRoutePreparation prepare(motion_detail::CatalogRouteRequest slot) {
            const auto index = owner.indices[slot.member];
            const auto& live = owner.runner.actors_[index];
            if (!slot.option && live.actions && !live.actions->canWait()) {
                owner.failureReason = "Catalogue : terminer l'action engagee";
                return {};
            }
            const auto begin = slot.option ? slot.base : owner.prepared.size();
            MemberProducer producer{owner,
                                    live,
                                    owner.document.actors[index],
                                    slot.member,
                                    begin,
                                    live.runnable && !live.arrived && !live.parked,
                                    owner.occupancy[slot.member]};
            const auto route = producer.prepare(slot.option, slot.remainingPoints);
            owner.failureReason = producer.failureReason;
            return route;
        }
        std::size_t routeLimit(std::size_t member, std::size_t baseIndex) const noexcept {
            const auto& live = owner.runner.actors_[owner.indices[member]];
            const auto& base = owner.candidates[baseIndex];
            const auto* plan =
                base.actions ? base.actions->motionPlan() : base.controller.motionPlan();
            return live.runnable && !live.arrived && !live.parked && plan
                       ? owner.limits.maximumRoutes
                       : 1;
        }
    };
    static_assert(motion_detail::CatalogAcquisitionDriver<CohortProducer>);
    bool prepareMembers() {
        CohortProducer producer{*this};
        try {
            motion_detail::acquireReservationCatalog(producer,
                                                     indices.size(),
                                                     limits.maximumRoutes,
                                                     settings.maximumPoints,
                                                     ownerSlots,
                                                     members,
                                                     acquisition,
                                                     control);
        } catch (...) {
            captureReceipt();
            throw;
        }
        captureReceipt();
        if (acquisition.status != PathStatus::success)
            return reject(
                indices[acquisition.failedMember < indices.size() ? acquisition.failedMember : 0],
                acquisition.status,
                failureReason);
        for (std::size_t member = 0; member < indices.size(); ++member)
            appendCatalog(member);
        return true;
    }
    void appendCatalog(std::size_t member) {
        const auto begin = views.size();
        for (std::size_t option = 0; option < members[member].routes; ++option)
            views.push_back(prepared[ownerSlots[member * limits.maximumRoutes + option]].view());
        const auto& base = candidates[ownerSlots[member * limits.maximumRoutes]];
        const auto* plan = base.actions ? base.actions->motionPlan() : base.controller.motionPlan();
        catalogs.push_back(
            {std::span<const motion_detail::ReservationPreparedReadView>{views}.subspan(
                 begin, members[member].routes),
             catalogDestination(
                 runner.actors_[indices[member]], plan, document.actors[indices[member]])});
    }
    bool publish() {
        auto& catalog = runner.reservationCatalog;
        catalog.peakRetainedPreparationBytes =
            std::max(catalog.peakRetainedPreparationBytes, budget.used());
        auto cbs = settings.cbsSettings;
        cbs.maximumBytes = std::min(cbs.maximumBytes, limits.maximumBytes - budget.used());
        if (cbs.maximumBytes == 0)
            return reject(indices.front(), PathStatus::budgetExceeded, "Catalogue : plafond CBS");
        catalog.catalog = motion_detail::publishCbsCatalogChecked(
            *runner.reservations_,
            motion_detail::ReservationCandidateView(catalogs),
            settings,
            cbs,
            {},
            {},
            {});
        const auto& result = catalog.catalog;
        runner.reservationRecoveryMs = elapsedMilliseconds(started);
        if (result.recovery.status != PathStatus::success)
            return reject(
                indices[result.recovery.failedAgent < indices.size() ? result.recovery.failedAgent
                                                                     : 0],
                result.recovery.status,
                "Catalogue : aucune admission du groupe");
        install();
        ++runner.reservationRecoverySuccesses;
        return true;
    }
    void install() {
        auto& result = runner.reservationCatalog.catalog;
        for (std::size_t a = 0; a < indices.size(); ++a) {
            auto& live = runner.actors_[indices[a]];
            const auto selected = ownerSlots[a * limits.maximumRoutes + result.selectedRoutes[a]];
            auto& candidate = candidates[selected];
            const auto forecast = prepared[selected].schedule.points();
            const auto& scheduled = result.recovery.schedules[a].points;
            live.actionReservationStart = runner.seconds + scheduled[scheduled.size() - 2].seconds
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
    }
};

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
        return ReservationCatalogPreparation::reject(*this, index, status, reason, started);
    };
    if (!limits.valid() || !settings.valid() || settings.braking)
        return reject(0, PathStatus::invalidRequest, "Catalogue : configuration invalide");
    std::vector<std::size_t> indices;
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
        query_detail::inheritQueryInterruption(control, execution);
    }
    settings.cbsSettings.control(control);
    ReservationCatalogPreparation preparation(*this, document, settings, control, indices, started);
    return preparation.run();
}
} // namespace rgn_editor

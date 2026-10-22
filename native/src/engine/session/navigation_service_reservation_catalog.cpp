#include <rgn/engine/session/reservation_replacement.h>
#include <rgn/engine/session/reservation_route_candidates.h>
#include <rgn/engine/session/reservation_route_occupancy.h>
#include <rgn/framework/memory/admission_peak_memory_resource.h>
#include <rgn/framework/memory/budget_memory_resource.h>
#include <rgn/motion/control/reservation/candidate_view.h>
#include <rgn/motion/control/reservation/catalog/member_preparation.h>
#include <rgn/motion/control/reservation/catalog_publication.h>
#include <rgn/motion/control/reservation/forecast.h>
#include <rgn/motion/control/reservation/forecast_view.h>
#include <rgn/motion/control/reservation/recovery_forecast.h>
#include <rgn/planning/core/navigation_path.h>
#include <rgn/planning/core/query_interruption.h>
#include <rgn/planning/core/query_options.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <limits>
#include <memory_resource>
#include <new>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include "rgn/engine/routing/navigation_reservation_route_catalog.h"
#include "rgn/engine/session/navigation_service.h"
#include "rgn/engine/session/service_planning.h"
#include "rgn/motion/actions/navigation_action_system.h"
#include "rgn/motion/control/navigation_reservation_catalog.h"
#include "rgn/motion/control/navigation_reservation_recovery.h"
#include "rgn/planning/coordination/navigation_reservations.h"
#include "rgn/planning/core/navigation_pathing_types.h"

namespace rgn::engine_detail {
namespace {
// Pure comparison of unpublished routes. Existing endpoint/arrival-region and
// duplicate guarantees stay with the Engine adapter, outside catalog traversal.
PathStatus
catalogReplacementStatus(const ServicePlanning::ReservationReplan& candidate,
                         const ServicePlanning::ReservationReplacement& replacement,
                         std::span<const ServicePlanning::ReservationReplacement> previous,
                         std::size_t begin,
                         const ReservationRouteOccupant& occupant,
                         bool alternative) {
    if (alternative && !candidate.arrival
        && replacement.work.plan->path().points.back().position
               != previous[begin].work.plan->path().points.back().position)
        return PathStatus::invalidRequest;
    if (candidate.arrival
        && !reservationArrivalSubsetFits(
            {previous[begin].work.plan->path().points.back().position, occupant.arrivalTolerance},
            {replacement.work.plan->path().points.back().position, candidate.arrival->tolerance}))
        return PathStatus::noPath;
    if (alternative && !candidate.arrival
        && std::ranges::equal(replacement.work.route.query.path.points,
                              previous[begin].work.route.query.path.points,
                              {},
                              &PathPoint::position,
                              &PathPoint::position))
        return PathStatus::noPath;
    return PathStatus::success;
}
void rejectCatalog(NavigationReservationRouteCatalogResult& result,
                   PathStatus status,
                   std::size_t agent = std::numeric_limits<std::size_t>::max()) {
    auto& recovery = result.catalog.recovery;
    recovery.status = status;
    recovery.failedAgent = agent;
    recovery.conflict.status =
        status == PathStatus::budgetExceeded ? ReservationStatus::budgetExceeded
        : status == PathStatus::staleVolume  ? ReservationStatus::stale
                                             : ReservationStatus::invalidRequest;
}
} // namespace
// One synchronous Candidate preparation owner under ServicePlanning's existing
// session lock. Inputs and result are borrowed for this call; stable private
// candidates/views never escape. There is no new Engine, queue, search policy or
// global work grant. run() is invoked once by the existing service entry point.
struct ServicePlanning::ReservationCatalogPreparation {
    ReservationCatalogPreparation(NavigationService& selectedService,
                                  NavigationService::Implementation& selectedImplementation,
                                  NavigationReservations& selectedTable,
                                  std::span<const ReservationReplan> selectedRequests,
                                  const NavigationReservationRecoverySettings& selectedSettings,
                                  const NavigationReservationRouteCatalogSettings& selectedLimits,
                                  NavigationReservationRouteCatalogResult& selectedResult)
        : service(selectedService), implementation(selectedImplementation), table(selectedTable),
          requests(selectedRequests), settings(selectedSettings), limits(selectedLimits),
          result(selectedResult), budget(limits.maximumBytes),
          sharedMemory(
              settings.cbsSettings.sharedMemory()
                  ? std::optional<foundation_detail::BudgetMemoryResource>{std::in_place,
                                                                           *settings.cbsSettings
                                                                                .sharedMemory()}
                  : std::optional<foundation_detail::BudgetMemoryResource>{}),
          admission(budget,
                    foundation_detail::BudgetMemoryResource::Reclamation::forbidden,
                    sharedMemory ? &*sharedMemory : std::pmr::get_default_resource()),
          memory(budget, &admission, result.peakRetainedPreparationBytes), retained(&memory),
          replacements(&memory), prepared(&memory), views(&memory), catalogs(&memory),
          offsets(&memory), occupants(&memory) {}
    ReservationCatalogPreparation(const ReservationCatalogPreparation&) = delete;
    ReservationCatalogPreparation& operator=(const ReservationCatalogPreparation&) = delete;
    ReservationCatalogPreparation(ReservationCatalogPreparation&&) = delete;
    ReservationCatalogPreparation& operator=(ReservationCatalogPreparation&&) = delete;
    ~ReservationCatalogPreparation() = default;

    void run() {
        reserveStorage();
        auto nextRequest = implementation.nextRequest;
        const auto stamp = table.info();
        if (!captureOccupants() || !prepareMembers(nextRequest, stamp))
            return;
        publish();
        if (result.catalog.recovery.status == PathStatus::success)
            install(nextRequest);
    }

private:
    NavigationService& service;
    NavigationService::Implementation& implementation;
    NavigationReservations& table;
    std::span<const ReservationReplan> requests;
    const NavigationReservationRecoverySettings& settings;
    const NavigationReservationRouteCatalogSettings& limits;
    NavigationReservationRouteCatalogResult& result;

    // Destruction order is part of the contract: occupants/views and forecast/
    // replacement owners die before their leases, then resources and ledgers.
    RetainedMemoryBudget budget;
    std::optional<foundation_detail::BudgetMemoryResource> sharedMemory;
    foundation_detail::BudgetMemoryResource admission;
    foundation_detail::AdmissionPeakMemoryResource memory;
    std::pmr::vector<RetainedMemoryBudget::Reservation> retained;
    std::pmr::vector<ReservationReplacement> replacements;
    std::pmr::vector<motion_detail::PreparedMotionForecast> prepared;
    std::pmr::vector<motion_detail::ReservationPreparedReadView> views;
    std::pmr::vector<motion_detail::ReservationCatalogReadView> catalogs;
    std::pmr::vector<std::size_t> offsets;
    std::pmr::vector<ReservationRouteOccupant> occupants;

    void reserveStorage() {
        const auto capacity = requests.size() * limits.maximumRoutes;
        // A route can retain two dynamic payloads (path and raw forecast), each
        // with one local and one shared ledger lease. This structural capacity
        // preserves the original reserve and overflow admission, not a setting.
        constexpr std::size_t leasesPerRoute = 4;
        if (capacity > std::numeric_limits<std::size_t>::max() / leasesPerRoute)
            throw foundation_detail::MemoryBudgetExceeded{};
        replacements.reserve(capacity);
        prepared.reserve(capacity);
        views.reserve(capacity);
        retained.reserve(capacity * leasesPerRoute);
        catalogs.reserve(requests.size());
        offsets.reserve(requests.size());
    }
    void observe() {
        result.peakRetainedPreparationBytes =
            std::max(result.peakRetainedPreparationBytes, budget.used());
    }
    void retain(std::size_t bytes) {
        auto lease = budget.tryReserve(bytes);
        if (!lease)
            throw foundation_detail::MemoryBudgetExceeded{};
        retained.push_back(std::move(*lease));
        if (settings.cbsSettings.sharedMemory()) {
            auto shared = settings.cbsSettings.sharedMemory()->tryReserve(bytes);
            if (!shared)
                throw foundation_detail::MemoryBudgetExceeded{};
            retained.push_back(std::move(*shared));
        }
        observe();
    }
    bool captureOccupants() {
        occupants.reserve(requests.size());
        for (const auto& request : requests) {
            const auto* body = implementation.resolve(request.observation.agent);
            if (!body || !body->reservationExecution)
                return false;
            const auto position = request.observation.state().position;
            occupants.push_back({position,
                                 request.destination.value_or(position),
                                 body->reservationExecution->centerOffset,
                                 body->reservationExecution->radius,
                                 request.observation.state().up,
                                 body->controllerSettings.effectiveArrivalTolerance(),
                                 body->controllerSettings.waypointTolerance});
        }
        return true;
    }
    struct MemberProducer {
        ReservationCatalogPreparation& owner;
        const ReservationReplan& request;
        const NavigationReservationInfo& stamp;
        std::size_t agent, begin;
        NavigationMoveRequestId requestId;
        std::optional<QueryOptions> occupancy;
        using RoutePreparation = motion_detail::CatalogRoutePreparation;
        RoutePreparation prepare(std::size_t option, std::size_t remaining) {
            auto candidate = request;
            if (option) {
                if (!request.destination || !owner.replacements[begin].work.plan)
                    return RoutePreparation::complete();
                const auto alternative = prepareReservationRouteCandidate(
                    {*owner.replacements[begin].work.plan,
                     request.settings.pathfinding,
                     owner.occupants,
                     agent,
                     option,
                     owner.limits,
                     owner.settings.trackingMargin,
                     owner.budget,
                     owner.settings.cbsSettings.sharedMemory().get(),
                     occupancy});
                if (alternative.status == PathStatus::noPath)
                    return RoutePreparation::skipped();
                if (alternative.status != PathStatus::success || !alternative.query) {
                    return RoutePreparation::refused(alternative.status);
                }
                candidate.settings.pathfinding = *alternative.query;
                candidate.arrival = alternative.arrival;
            }
            ReservationReplacement replacement;
            owner.result.fineQueries += static_cast<std::size_t>(request.destination.has_value());
            const auto status = ServicePlanning::prepareReservationReplacement(
                owner.service, candidate, owner.settings, requestId, replacement);
            if (option && status == PathStatus::noPath)
                return RoutePreparation::skipped();
            if (status != PathStatus::success) {
                return RoutePreparation::refused(status);
            }
            const auto comparison = catalogReplacementStatus(candidate,
                                                             replacement,
                                                             owner.replacements,
                                                             begin,
                                                             owner.occupants[agent],
                                                             option != 0);
            if (comparison == PathStatus::noPath)
                return RoutePreparation::skipped();
            if (comparison != PathStatus::success)
                return RoutePreparation::refused(comparison);
            owner.retain(pathDynamicStorageBytes(replacement.work.route.query.path));
            owner.replacements.push_back(std::move(replacement));
            auto& owned = owner.replacements.back();
            const auto forecast = ServicePlanning::forecastReservationReplacement(owned, candidate);
            NavigationReservationRecoveryAgent body{owned.controller ? &*owned.controller : nullptr,
                                                    *owned.agent->reservationExecution,
                                                    request.observation.state(),
                                                    request.observation.dynamics};
            auto schedule =
                motion_detail::forecastRecoveryStorage(body,
                                                       stamp,
                                                       owner.settings,
                                                       remaining,
                                                       forecast.predict ? &forecast : nullptr,
                                                       &owner.memory);
            if (option && schedule.metadata.status == PathStatus::noPath) {
                owner.replacements.pop_back();
                owner.retained.pop_back();
                if (owner.settings.cbsSettings.sharedMemory())
                    owner.retained.pop_back();
                return RoutePreparation::skipped();
            }
            if (schedule.metadata.status != PathStatus::success) {
                return RoutePreparation::refused(schedule.metadata.status);
            }
            if (schedule.metadata.points.capacity()
                > std::numeric_limits<std::size_t>::max() / sizeof(NavigationTimedPoint))
                throw foundation_detail::MemoryBudgetExceeded{};
            owner.retain(schedule.metadata.points.capacity() * sizeof(NavigationTimedPoint));
            const auto suppliedPoints = schedule.points().size();
            owner.prepared.push_back({body.execution,
                                      body.observation(),
                                      std::move(schedule),
                                      body.canHold() && (!forecast.predict || forecast.canWait)});
            owner.views.push_back(owner.prepared.back().view());
            ++owner.result.preparedRoutes;
            return RoutePreparation::retained(suppliedPoints);
        }
    };
    static_assert(motion_detail::CatalogRouteProducer<MemberProducer>);

    bool prepareMember(std::size_t agent,
                       NavigationMoveRequestId& nextRequest,
                       const NavigationReservationInfo& stamp,
                       std::size_t& remainingPoints) {
        const auto& request = requests[agent];
        if (request.newRequest
            && (!nextRequest || nextRequest == std::numeric_limits<NavigationMoveRequestId>::max()))
            return false;
        const auto begin = prepared.size();
        offsets.push_back(begin);
        MemberProducer producer{*this, request, stamp, agent, begin, nextRequest, {}};
        const auto member =
            motion_detail::prepareCatalogMember(producer, limits.maximumRoutes, remainingPoints);
        if (member.status != PathStatus::success) {
            rejectCatalog(result, member.status, agent);
            return false;
        }
        appendCatalog(agent, begin);
        if (request.newRequest)
            ++nextRequest;
        return true;
    }
    bool prepareMembers(NavigationMoveRequestId& nextRequest,
                        const NavigationReservationInfo& stamp) {
        auto remainingPoints = settings.maximumPoints;
        for (std::size_t agent = 0; agent < requests.size(); ++agent) {
            result.catalog.recovery.failedAgent = agent;
            if (!prepareMember(agent, nextRequest, stamp, remainingPoints))
                return false;
        }
        return true;
    }
    void appendCatalog(std::size_t agent, std::size_t begin) {
        const auto& first = replacements[begin];
        catalogs.push_back(
            {std::span<const motion_detail::ReservationPreparedReadView>{views}.subspan(begin),
             NavigationReservationDestination{
                 first.work.plan ? first.work.plan->path().points.back().position
                                 : requests[agent].observation.state().position,
                 first.work.plan ? first.agent->controllerSettings.effectiveArrivalTolerance()
                                 : 0.F}});
    }
    PathStatus interrupt() const {
        for (const auto& replacement : replacements) {
            const auto& execution = replacement.work.query.pathfinding.execution;
            if (execution.cancellationRequested())
                return PathStatus::cancelled;
            if (std::chrono::steady_clock::now() >= execution.deadline)
                return PathStatus::timedOut;
        }
        return PathStatus::success;
    }
    PathStatus validate() const {
        const auto status = interrupt();
        if (status != PathStatus::success)
            return status;
        for (const auto& replacement : replacements)
            if (replacement.controller && !implementation.routeCurrent(replacement.work.route))
                return PathStatus::staleVolume;
        return PathStatus::success;
    }
    void publish() {
        observe();
        auto searchSettings = settings.cbsSettings;
        searchSettings.maximumBytes =
            std::min(searchSettings.maximumBytes, limits.maximumBytes - budget.used());
        if (searchSettings.maximumBytes == 0)
            throw foundation_detail::MemoryBudgetExceeded{};
        result.catalog = motion_detail::publishCbsCatalogChecked(
            table,
            motion_detail::ReservationCandidateView(catalogs),
            settings,
            searchSettings,
            {},
            [this] { return validate(); },
            [this] { return interrupt(); });
    }
    void install(NavigationMoveRequestId nextRequest) {
        for (std::size_t agent = 0; agent < requests.size(); ++agent)
            ServicePlanning::installReservationReplacement(
                replacements[offsets[agent] + result.catalog.selectedRoutes[agent]],
                settings,
                result.catalog.recovery.conflict);
        implementation.nextRequest = nextRequest;
    }
};

NavigationReservationRouteCatalogResult ServicePlanning::replanReservationCatalog(
    NavigationService& service,
    NavigationReservations& table,
    std::span<const ReservationReplan> requests,
    const NavigationReservationRecoverySettings& settings,
    const NavigationReservationRouteCatalogSettings& catalogSettings) {
    NavigationReservationRouteCatalogResult result;
    auto* implementation = service.implementation_.get();
    if (!implementation || !catalogSettings.valid() || !settings.valid() || settings.braking
        || requests.empty())
        return result;
    if (requests.size() > settings.maximumAgents
        || requests.size()
               > std::numeric_limits<std::size_t>::max() / catalogSettings.maximumRoutes) {
        rejectCatalog(result, PathStatus::budgetExceeded);
        return result;
    }
    const auto interrupted = query_detail::interruptionStatus(settings.cbsSettings.execution);
    if (interrupted != PathStatus::success) {
        rejectCatalog(result, interrupted);
        return result;
    }
    try {
        ReservationCatalogPreparation preparation(
            service, *implementation, table, requests, settings, catalogSettings, result);
        preparation.run();
    } catch (const std::bad_alloc&) {
        rejectCatalog(result, PathStatus::budgetExceeded);
    } catch (const std::length_error&) {
        rejectCatalog(result, PathStatus::budgetExceeded);
    }
    return result;
}
} // namespace rgn::engine_detail

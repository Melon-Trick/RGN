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
} // namespace
NavigationReservationRouteCatalogResult ServicePlanning::replanReservationCatalog(
    NavigationService& service,
    NavigationReservations& table,
    std::span<const ReservationReplan> requests,
    const NavigationReservationRecoverySettings& settings,
    const NavigationReservationRouteCatalogSettings& catalogSettings) {
    NavigationReservationRouteCatalogResult result;
    auto& recovery = result.catalog.recovery;
    const auto fail = [&](PathStatus status,
                          std::size_t agent = std::numeric_limits<std::size_t>::max()) {
        recovery.status = status;
        recovery.failedAgent = agent;
        recovery.conflict.status =
            status == PathStatus::budgetExceeded ? ReservationStatus::budgetExceeded
            : status == PathStatus::staleVolume  ? ReservationStatus::stale
                                                 : ReservationStatus::invalidRequest;
    };
    auto* implementation = service.implementation_.get();
    if (!implementation || !catalogSettings.valid() || !settings.valid() || settings.braking
        || requests.empty())
        return result;
    if (requests.size() > settings.maximumAgents
        || requests.size()
               > std::numeric_limits<std::size_t>::max() / catalogSettings.maximumRoutes) {
        fail(PathStatus::budgetExceeded);
        return result;
    }
    const auto interrupted = query_detail::interruptionStatus(settings.cbsSettings.execution);
    if (interrupted != PathStatus::success) {
        fail(interrupted);
        return result;
    }
    try {
        RetainedMemoryBudget preparationBudget(catalogSettings.maximumBytes);
        std::optional<foundation_detail::BudgetMemoryResource> sharedMemory;
        if (settings.cbsSettings.sharedMemory())
            sharedMemory.emplace(*settings.cbsSettings.sharedMemory());
        foundation_detail::BudgetMemoryResource admission(
            preparationBudget,
            foundation_detail::BudgetMemoryResource::Reclamation::forbidden,
            sharedMemory ? &*sharedMemory : std::pmr::get_default_resource());
        foundation_detail::AdmissionPeakMemoryResource memory(
            preparationBudget, &admission, result.peakRetainedPreparationBytes);
        std::pmr::vector<RetainedMemoryBudget::Reservation> retained(&memory);
        std::pmr::vector<ReservationReplacement> replacements(&memory);
        std::pmr::vector<motion_detail::PreparedMotionForecast> prepared(&memory);
        std::pmr::vector<motion_detail::ReservationPreparedReadView> views(&memory);
        std::pmr::vector<motion_detail::ReservationCatalogReadView> catalogs(&memory);
        std::pmr::vector<std::size_t> offsets(&memory);
        const auto capacity = requests.size() * catalogSettings.maximumRoutes;
        if (capacity > std::numeric_limits<std::size_t>::max() / 4)
            throw foundation_detail::MemoryBudgetExceeded{};
        replacements.reserve(capacity);
        prepared.reserve(capacity);
        views.reserve(capacity);
        retained.reserve(capacity * 4);
        catalogs.reserve(requests.size());
        offsets.reserve(requests.size());
        const auto observe = [&] {
            result.peakRetainedPreparationBytes =
                std::max(result.peakRetainedPreparationBytes, preparationBudget.used());
        };
        const auto retain = [&](std::size_t bytes) {
            auto lease = preparationBudget.tryReserve(bytes);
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
        };
        auto nextRequest = implementation->nextRequest;
        const auto stamp = table.info();
        std::pmr::vector<ReservationRouteOccupant> occupants(&memory);
        occupants.reserve(requests.size());
        for (const auto& request : requests) {
            const auto* body = implementation->resolve(request.observation.agent);
            if (!body || !body->reservationExecution)
                return result;
            const auto position = request.observation.state().position;
            occupants.push_back({position,
                                 request.destination.value_or(position),
                                 body->reservationExecution->centerOffset,
                                 body->reservationExecution->radius,
                                 request.observation.state().up,
                                 body->controllerSettings.effectiveArrivalTolerance(),
                                 body->controllerSettings.waypointTolerance});
        }
        auto remainingPoints = settings.maximumPoints;
        for (std::size_t agent = 0; agent < requests.size(); ++agent) {
            recovery.failedAgent = agent;
            const auto& request = requests[agent];
            if (request.newRequest
                && (!nextRequest
                    || nextRequest == std::numeric_limits<NavigationMoveRequestId>::max()))
                return result;
            const auto begin = prepared.size();
            offsets.push_back(begin);
            std::optional<QueryOptions> occupancy;
            using RoutePreparation = motion_detail::CatalogRoutePreparation;
            auto producer = motion_detail::CatalogRouteCallbacks{
                [&](std::size_t option, std::size_t remaining) -> RoutePreparation {
                    auto candidate = request;
                    if (option) {
                        if (!request.destination || !replacements[begin].work.plan)
                            return RoutePreparation::complete();
                        const auto alternative = prepareReservationRouteCandidate(
                            {*replacements[begin].work.plan,
                             request.settings.pathfinding,
                             occupants,
                             agent,
                             option,
                             catalogSettings,
                             settings.trackingMargin,
                             preparationBudget,
                             settings.cbsSettings.sharedMemory().get(),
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
                    result.fineQueries += static_cast<std::size_t>(request.destination.has_value());
                    const auto status = prepareReservationReplacement(
                        service, candidate, settings, nextRequest, replacement);
                    if (option && status == PathStatus::noPath)
                        return RoutePreparation::skipped();
                    if (status != PathStatus::success) {
                        return RoutePreparation::refused(status);
                    }
                    const auto comparison = catalogReplacementStatus(
                        candidate, replacement, replacements, begin, occupants[agent], option != 0);
                    if (comparison == PathStatus::noPath)
                        return RoutePreparation::skipped();
                    if (comparison != PathStatus::success)
                        return RoutePreparation::refused(comparison);
                    retain(pathDynamicStorageBytes(replacement.work.route.query.path));
                    replacements.push_back(std::move(replacement));
                    auto& owned = replacements.back();
                    const auto forecast = forecastReservationReplacement(owned, candidate);
                    NavigationReservationRecoveryAgent body{owned.controller ? &*owned.controller
                                                                             : nullptr,
                                                            *owned.agent->reservationExecution,
                                                            request.observation.state(),
                                                            request.observation.dynamics};
                    auto schedule = motion_detail::forecastRecoveryStorage(
                        body,
                        stamp,
                        settings,
                        remaining,
                        forecast.predict ? &forecast : nullptr,
                        &memory);
                    if (option && schedule.metadata.status == PathStatus::noPath) {
                        replacements.pop_back();
                        retained.pop_back();
                        if (settings.cbsSettings.sharedMemory())
                            retained.pop_back();
                        return RoutePreparation::skipped();
                    }
                    if (schedule.metadata.status != PathStatus::success) {
                        return RoutePreparation::refused(schedule.metadata.status);
                    }
                    if (schedule.metadata.points.capacity()
                        > std::numeric_limits<std::size_t>::max() / sizeof(NavigationTimedPoint))
                        throw foundation_detail::MemoryBudgetExceeded{};
                    retain(schedule.metadata.points.capacity() * sizeof(NavigationTimedPoint));
                    const auto suppliedPoints = schedule.points().size();
                    prepared.push_back({body.execution,
                                        body.observation(),
                                        std::move(schedule),
                                        body.canHold() && (!forecast.predict || forecast.canWait)});
                    views.push_back(prepared.back().view());
                    ++result.preparedRoutes;
                    return RoutePreparation::retained(suppliedPoints);
                }};
            const auto member = motion_detail::prepareCatalogMember(
                producer, catalogSettings.maximumRoutes, remainingPoints);
            if (member.status != PathStatus::success) {
                fail(member.status, agent);
                return result;
            }
            const auto& first = replacements[begin];
            catalogs.push_back(
                {std::span<const motion_detail::ReservationPreparedReadView>{views}.subspan(begin),
                 NavigationReservationDestination{
                     first.work.plan ? first.work.plan->path().points.back().position
                                     : request.observation.state().position,
                     first.work.plan ? first.agent->controllerSettings.effectiveArrivalTolerance()
                                     : 0.F}});
            if (request.newRequest)
                ++nextRequest;
        }
        const auto interrupt = [&] {
            for (const auto& replacement : replacements) {
                const auto& execution = replacement.work.query.pathfinding.execution;
                if (execution.cancellationRequested())
                    return PathStatus::cancelled;
                if (std::chrono::steady_clock::now() >= execution.deadline)
                    return PathStatus::timedOut;
            }
            return PathStatus::success;
        };
        const auto validate = [&] {
            const auto status = interrupt();
            if (status != PathStatus::success)
                return status;
            for (const auto& replacement : replacements)
                if (replacement.controller && !implementation->routeCurrent(replacement.work.route))
                    return PathStatus::staleVolume;
            return PathStatus::success;
        };
        observe();
        auto searchSettings = settings.cbsSettings;
        searchSettings.maximumBytes = std::min(
            searchSettings.maximumBytes, catalogSettings.maximumBytes - preparationBudget.used());
        if (searchSettings.maximumBytes == 0)
            throw foundation_detail::MemoryBudgetExceeded{};
        result.catalog = motion_detail::publishCbsCatalogChecked(
            table,
            motion_detail::ReservationCandidateView(catalogs),
            settings,
            searchSettings,
            {},
            validate,
            interrupt);
        if (recovery.status != PathStatus::success)
            return result;
        for (std::size_t agent = 0; agent < requests.size(); ++agent)
            installReservationReplacement(
                replacements[offsets[agent] + result.catalog.selectedRoutes[agent]],
                settings,
                recovery.conflict);
        implementation->nextRequest = nextRequest;
    } catch (const std::bad_alloc&) {
        fail(PathStatus::budgetExceeded);
    } catch (const std::length_error&) {
        fail(PathStatus::budgetExceeded);
    }
    return result;
}
} // namespace rgn::engine_detail

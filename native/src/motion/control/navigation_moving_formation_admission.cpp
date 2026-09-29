#include <beyond_the_stars/motion/control/navigation_moving_formation.h>
#include <beyond_the_stars/planning/core/query_interruption.h>

#include <cstdint>
#include <new>
#include <span>
#include <stdexcept>

#include "beyond_the_stars/navigation/foundation/memory/shared_budget_allocator.h"
#include "beyond_the_stars/navigation/foundation/navigation_transform.h"
#include "beyond_the_stars/planning/coordination/navigation_reservations.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/planning/core/query_options.h"

namespace beyond_the_stars {
using foundation_detail::SharedBudgetAllocator;
using foundation_detail::SharedBudgetVector;
using Reason = NavigationMovingFormationFailure;
NavigationReservationConflict
reserveMovingFormation(NavigationReservations& table,
                       std::uint64_t revision,
                       const NavigationMovingFormationResult& timeline,
                       const QueryControl& execution) {
    if (timeline.status != PathStatus::success)
        return {ReservationStatus::invalidRequest};
    try {
        SharedBudgetVector<SharedBudgetVector<NavigationTimedPoint>> shifted{
            SharedBudgetAllocator<SharedBudgetVector<NavigationTimedPoint>>{
                execution.memoryBudget.get()}};
        SharedBudgetVector<NavigationReservationRequest> requests{
            SharedBudgetAllocator<NavigationReservationRequest>{execution.memoryBudget.get()}};
        shifted.reserve(timeline.tracks.size());
        requests.reserve(timeline.tracks.size());
        for (const auto& track : timeline.tracks) {
            if (query_detail::interruptionStatus(execution) != PathStatus::success)
                return {ReservationStatus::invalidRequest};
            if (track.reservationOffset == Vec3{}) {
                requests.push_back({track.agent, track.radius, track.points});
                continue;
            }
            shifted.emplace_back(
                SharedBudgetAllocator<NavigationTimedPoint>{execution.memoryBudget.get()});
            auto& points = shifted.back();
            points.reserve(track.points.size());
            for (const auto& point : track.points)
                points.push_back({point.position + track.reservationOffset, point.seconds});
            requests.push_back({track.agent, track.radius, points});
        }
        if (query_detail::interruptionStatus(execution) != PathStatus::success)
            return {ReservationStatus::invalidRequest};
        return table.reserveAll(revision, requests);
    } catch (const std::bad_alloc&) {
        return {ReservationStatus::budgetExceeded};
    } catch (const std::length_error&) {
        return {ReservationStatus::budgetExceeded};
    }
}
NavigationMovingFormationResult
reserveMovingFormation(NavigationReservations& table,
                       std::uint64_t revision,
                       std::span<const NavigationMovingFormationAgent> agents,
                       std::span<const NavigationTransform> guide,
                       const NavigationMovingFormationSettings& settings,
                       const QueryControl& execution) {
    auto result = buildMovingFormation(agents, guide, settings, execution);
    if (result.status != PathStatus::success)
        return result;
    try {
        const auto interrupted = query_detail::interruptionStatus(execution);
        if (interrupted != PathStatus::success) {
            result.status = interrupted;
            result.failure = Reason::interrupted;
        } else {
            result.admission = reserveMovingFormation(table, revision, result, execution);
            if (result.admission.status != ReservationStatus::success) {
                result.failure = Reason::reservation;
                result.status = result.admission.status == ReservationStatus::stale
                                    ? PathStatus::staleVolume
                                : result.admission.status == ReservationStatus::budgetExceeded
                                    ? PathStatus::budgetExceeded
                                : result.admission.status == ReservationStatus::conflict
                                    ? PathStatus::noPath
                                    : PathStatus::invalidRequest;
            }
        }
    } catch (const std::bad_alloc&) {
        result.status = PathStatus::budgetExceeded;
        result.failure = Reason::reservation;
    } catch (const std::length_error&) {
        result.status = PathStatus::budgetExceeded;
        result.failure = Reason::reservation;
    }
    if (result.status != PathStatus::success) {
        result.frames = SharedBudgetVector<NavigationMovingFormationFrame>{
            SharedBudgetAllocator<NavigationMovingFormationFrame>{execution.memoryBudget.get()}};
        result.tracks = SharedBudgetVector<NavigationMovingFormationTrack>{
            SharedBudgetAllocator<NavigationMovingFormationTrack>{execution.memoryBudget.get()}};
    }
    return result;
}
} // namespace beyond_the_stars

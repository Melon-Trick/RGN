#pragma once

#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_interruption.h>

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <limits>
#include <span>

namespace rgn::motion_detail {
enum class CatalogRouteTransition {
    retained,
    skipped,
    complete,
    refused
};
enum class CatalogPreparationLimit {
    none,
    points
};
struct CatalogRoutePreparation {
    CatalogRouteTransition transition{CatalogRouteTransition::refused};
    PathStatus status{PathStatus::invalidRequest};
    std::size_t points{};
    CatalogPreparationLimit limit{CatalogPreparationLimit::none};
    static CatalogRoutePreparation retained(std::size_t points) noexcept {
        return {CatalogRouteTransition::retained, PathStatus::success, points};
    }
    static CatalogRoutePreparation skipped() noexcept {
        return {CatalogRouteTransition::skipped, PathStatus::success};
    }
    static CatalogRoutePreparation complete() noexcept {
        return {CatalogRouteTransition::complete, PathStatus::success};
    }
    static CatalogRoutePreparation refused(PathStatus status) noexcept {
        return {CatalogRouteTransition::refused, status};
    }
    static CatalogRoutePreparation pointLimited() noexcept {
        return {CatalogRouteTransition::refused,
                PathStatus::budgetExceeded,
                0,
                CatalogPreparationLimit::points};
    }
};
struct CatalogRouteRequest {
    std::size_t member{}, option{}, base{}, remainingPoints{};
};
/// Borrowed synchronous port. Retained appends exactly one stable private owner;
/// skipped/complete/pointLimited append none. Fatal refusals and exceptions may
/// leave private scratch for their owner to discard, never publish a live change.
/// base identifies the member's original append index; no base exists at option0.
/// option is a geometric ordinal, independent of packed successful selections.
/// routeLimit(member, base) is pure, in [1, maximumRoutes], after the base exists.
/// points identifies ONLY proven logical-point exhaustion, never work, allocator,
/// source, control or an unknown external predictor refusal. Work is not refunded.
/// Callbacks must not reenter or mutate the borrowed acquisition state.
template <class Driver>
concept CatalogAcquisitionDriver =
    requires(Driver& driver, CatalogRouteRequest request, std::size_t member, std::size_t base) {
        { driver.prepare(request) } -> std::same_as<CatalogRoutePreparation>;
        { driver.routeLimit(member, base) } -> std::same_as<std::size_t>;
    };
template <class Prepare, class RouteLimit>
struct CatalogAcquisitionCallbacks {
    Prepare prepare;
    RouteLimit routeLimit;
};
struct CatalogMemberAcquisition {
    std::size_t routes{};
    bool complete{};
};
struct CatalogAcquisitionResult {
    PathStatus status{PathStatus::invalidRequest};
    std::size_t failedMember{std::numeric_limits<std::size_t>::max()};
    std::size_t preparedMembers{}, routes{}, points{};
    bool pointLimited{};
};
namespace catalog_detail {
// A reservation interval needs an initial and a strictly later knot.
inline constexpr std::size_t minimumRoutePoints = 2;
/// One checked transition, O(1) time/storage, no callback/allocation. Index writes
/// address caller-admitted storage; producer-owned costs and reclamation are separate.
inline bool retainRoute(const CatalogRoutePreparation& route,
                        const CatalogRouteRequest& request,
                        std::size_t maximumRoutes,
                        std::span<std::size_t> ownerSlots,
                        CatalogMemberAcquisition& member,
                        CatalogAcquisitionResult& result) {
    if (route.status != PathStatus::success || route.points < minimumRoutePoints
        || route.limit != CatalogPreparationLimit::none) {
        result.status = PathStatus::invalidRequest;
        return false;
    }
    if (route.points > request.remainingPoints) {
        result.status = PathStatus::budgetExceeded;
        return false;
    }
    ownerSlots[request.member * maximumRoutes + member.routes++] = result.routes++;
    result.points += route.points;
    result.preparedMembers += static_cast<std::size_t>(request.option == 0);
    return true;
}
inline bool observeRoute(const CatalogRoutePreparation& route,
                         const CatalogRouteRequest& request,
                         std::size_t maximumRoutes,
                         std::span<std::size_t> ownerSlots,
                         CatalogMemberAcquisition& member,
                         CatalogAcquisitionResult& result) {
    if (route.transition == CatalogRouteTransition::retained)
        return retainRoute(route, request, maximumRoutes, ownerSlots, member, result);
    if (route.points) {
        result.status = PathStatus::invalidRequest;
        return false;
    }
    if (route.transition == CatalogRouteTransition::refused) {
        result.status =
            route.status == PathStatus::success ? PathStatus::invalidRequest : route.status;
        if (route.limit != CatalogPreparationLimit::none
            && route.limit != CatalogPreparationLimit::points) {
            result.status = PathStatus::invalidRequest;
        } else if (route.limit == CatalogPreparationLimit::points) {
            if (route.status != PathStatus::budgetExceeded)
                result.status = PathStatus::invalidRequest;
            else if (request.option) {
                result.status = PathStatus::success;
                result.pointLimited = true;
            }
        }
        return false;
    }
    if ((route.transition != CatalogRouteTransition::skipped
         && route.transition != CatalogRouteTransition::complete)
        || route.status != PathStatus::success || route.limit != CatalogPreparationLimit::none) {
        result.status = PathStatus::invalidRequest;
        return false;
    }
    if (!request.option) {
        result.status = PathStatus::noPath;
        return false;
    }
    member.complete = route.transition == CatalogRouteTransition::complete;
    return true;
}
enum class CatalogVisit {
    prepare,
    skip,
    stop
};
template <CatalogAcquisitionDriver Driver>
CatalogVisit selectVisit(Driver& driver,
                         const CatalogRouteRequest& request,
                         std::size_t maximumRoutes,
                         const CatalogMemberAcquisition& member,
                         CatalogAcquisitionResult& result) {
    if (!request.option)
        return CatalogVisit::prepare;
    if (member.complete)
        return CatalogVisit::skip;
    const auto limit = driver.routeLimit(request.member, request.base);
    if (!limit || limit > maximumRoutes) {
        result.status = PathStatus::invalidRequest;
        return CatalogVisit::stop;
    }
    if (request.option >= limit)
        return CatalogVisit::skip;
    if (request.remainingPoints < minimumRoutePoints) {
        result.pointLimited = true;
        result.failedMember = std::numeric_limits<std::size_t>::max();
        return CatalogVisit::stop;
    }
    return CatalogVisit::prepare;
}
template <CatalogAcquisitionDriver Driver>
bool prepareRoute(Driver& driver,
                  const CatalogRouteRequest& request,
                  std::size_t maximumRoutes,
                  std::span<std::size_t> ownerSlots,
                  CatalogMemberAcquisition& member,
                  CatalogAcquisitionResult& result,
                  const QueryControl& control) {
    const auto route = driver.prepare(request);
    result.status = query_detail::interruptionStatus(control);
    if (result.status != PathStatus::success)
        return false;
    if (observeRoute(route, request, maximumRoutes, ownerSlots, member, result))
        return true;
    if (result.status == PathStatus::success)
        result.failedMember = std::numeric_limits<std::size_t>::max();
    return false;
}
} // namespace catalog_detail
/// Complete the mandatory base cohort before considering any alternatives, then
/// visit members once per geometric ordinal. All successful forecasts remain in
/// append-only storage; ownerSlots maps grouped selections back to these owners.
/// A certified optional point limit stops acquisition with its explicit receipt.
/// All other refusals stop the attempt; this kernel never publishes, retries or
/// changes the owning query/forecast/control grants. CBS certifies supplied routes.
/// For N members/R ordinals: O(N*R) orchestration/index time, O(N*R) caller-owned
/// indices, O(N) member state and O(1) local storage, no kernel allocation/copy of
/// forecasts or owner relocation. This improves coverage over member-first order,
/// not asymptotic CPU cost. Callbacks, control polls, queries, forecasts, allocation
/// and eventual reclamation retain their own costs and cumulative quota scopes.
/// result is the caller-owned attempt receipt, updated after each retained route
/// even when a later producer throws; invoking this once does not refund work.
template <CatalogAcquisitionDriver Driver>
void acquireReservationCatalog(Driver& driver,
                               std::size_t members,
                               std::size_t maximumRoutes,
                               std::size_t maximumPoints,
                               std::span<std::size_t> ownerSlots,
                               std::span<CatalogMemberAcquisition> states,
                               CatalogAcquisitionResult& result,
                               const QueryControl& control = {}) {
    result = {};
    if (!members || !maximumRoutes || !maximumPoints
        || members > std::numeric_limits<std::size_t>::max() / maximumRoutes)
        return;
    if (ownerSlots.size() < members * maximumRoutes || states.size() < members) {
        result.status = PathStatus::budgetExceeded;
        return;
    }
    std::fill_n(states.begin(), members, CatalogMemberAcquisition{});
    for (std::size_t option = 0; option < maximumRoutes; ++option) {
        for (std::size_t member = 0; member < members; ++member) {
            result.failedMember = member;
            result.status = query_detail::interruptionStatus(control);
            if (result.status != PathStatus::success)
                return;
            const auto base = option ? ownerSlots[member * maximumRoutes]
                                     : std::numeric_limits<std::size_t>::max();
            const CatalogRouteRequest request{member, option, base, maximumPoints - result.points};
            switch (catalog_detail::selectVisit(
                driver, request, maximumRoutes, states[member], result)) {
                case catalog_detail::CatalogVisit::skip:
                    continue;
                case catalog_detail::CatalogVisit::stop:
                    return;
                case catalog_detail::CatalogVisit::prepare:
                    break;
            }
            if (!catalog_detail::prepareRoute(
                    driver, request, maximumRoutes, ownerSlots, states[member], result, control))
                return;
        }
    }
    result.status = PathStatus::success;
    result.failedMember = std::numeric_limits<std::size_t>::max();
}
} // namespace rgn::motion_detail

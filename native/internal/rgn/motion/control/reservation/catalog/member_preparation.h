#pragma once

#include <rgn/planning/core/navigation_pathing_types.h>

#include <concepts>
#include <cstddef>

namespace rgn::motion_detail {
/// A private route producer reports one synchronous transition. Skipping an
/// unavailable alternative differs from completing the member's route domain;
/// neither transition converts a refusal into a retry or renews any work grant.
enum class CatalogRouteTransition {
    retained,
    skipped,
    complete,
    refused
};

struct CatalogRoutePreparation {
    CatalogRouteTransition transition{CatalogRouteTransition::refused};
    PathStatus status{PathStatus::invalidRequest};
    std::size_t points{};

    static CatalogRoutePreparation retained(std::size_t points) noexcept {
        return {CatalogRouteTransition::retained, PathStatus::success, points};
    }
    static CatalogRoutePreparation skipped() noexcept {
        return {CatalogRouteTransition::skipped, PathStatus::success, 0};
    }
    static CatalogRoutePreparation complete() noexcept {
        return {CatalogRouteTransition::complete, PathStatus::success, 0};
    }
    static CatalogRoutePreparation refused(PathStatus status) noexcept {
        return {CatalogRouteTransition::refused, status, 0};
    }
};

/// Synchronous borrowed port: append exactly one stable, unpublished route on
/// retained; append none on skipped/complete/refused. The producer owns routing,
/// source/physical validation, allocations, cancellation and their existing
/// quota scopes. An exception propagates to that owner's existing boundary.
/// option is the geometric ordinal (skips do not pack subsequent ordinals).
/// remainingPoints is the unspent logical cohort grant, never a fresh grant.
/// No callback may publish a controller, reservation table or physical command.
template <class Producer>
concept CatalogRouteProducer =
    requires(Producer& producer, std::size_t option, std::size_t remainingPoints) {
        { producer.prepare(option, remainingPoints) } -> std::same_as<CatalogRoutePreparation>;
    };

template <class Prepare>
struct CatalogRouteCallbacks {
    Prepare prepare;
};

struct CatalogMemberPreparation {
    PathStatus status{PathStatus::noPath};
    std::size_t retainedRoutes{};
};

/// Preserve the existing member-first acquisition policy: the caller completes
/// each member before starting the next. The first route is mandatory; skips or
/// completion before a base fail. All refusals stop immediately, including point
/// exhaustion. No polling, fallback, publication or new scheduling policy is added.
/// For R requested ordinals this orchestration is O(R) time and O(1) stack, with
/// no allocation/retention. Producer query, forecast, allocation and reclamation
/// costs are excluded. This extraction changes ownership of the loop, not its
/// asymptotic cost, route order or performance guarantees.
template <CatalogRouteProducer Producer>
[[nodiscard]] CatalogMemberPreparation
prepareCatalogMember(Producer& producer, std::size_t maximumRoutes, std::size_t& remainingPoints) {
    CatalogMemberPreparation result;
    for (std::size_t option = 0; option < maximumRoutes; ++option) {
        const auto route = producer.prepare(option, remainingPoints);
        switch (route.transition) {
            case CatalogRouteTransition::retained:
                if (route.status != PathStatus::success || !route.points)
                    return {PathStatus::invalidRequest, result.retainedRoutes};
                if (route.points > remainingPoints)
                    return {PathStatus::budgetExceeded, result.retainedRoutes};
                remainingPoints -= route.points;
                ++result.retainedRoutes;
                break;
            case CatalogRouteTransition::skipped:
                if (!result.retainedRoutes)
                    return result;
                break;
            case CatalogRouteTransition::complete:
                result.status = result.retainedRoutes ? PathStatus::success : PathStatus::noPath;
                return result;
            case CatalogRouteTransition::refused:
                return {route.status == PathStatus::success ? PathStatus::invalidRequest
                                                            : route.status,
                        result.retainedRoutes};
        }
    }
    result.status = result.retainedRoutes ? PathStatus::success : PathStatus::noPath;
    return result;
}
} // namespace rgn::motion_detail

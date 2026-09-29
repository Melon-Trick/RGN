#include <beyond_the_stars/engine/plugins/plugin_query_configuration.h>
#include <beyond_the_stars/ffi/abi/structure_sizes.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/queries/path_conversion.h>
#include <beyond_the_stars/ffi/queries/path_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/queries/policy_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>

#include <cmath>
#include <cstddef>
#include <cstring>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>

namespace beyond_the_stars::ffi_detail {
BtsPathPoint convert(const PathPoint& point) noexcept {
    return {convert(point.position),
            convert(point.direction),
            convert(point.facingDirection),
            point.clearance,
            point.recommendedSpeed};
}

std::optional<SearchAlgorithm> convertAlgorithm(BtsNavigationSearchAlgorithm algorithm) noexcept {
    switch (algorithm) {
        case BTS_NAVIGATION_SEARCH_DIJKSTRA:
            return SearchAlgorithm::dijkstra;
        case BTS_NAVIGATION_SEARCH_A_STAR:
            return SearchAlgorithm::aStar;
        case BTS_NAVIGATION_SEARCH_THETA_STAR:
            return SearchAlgorithm::thetaStar;
        case BTS_NAVIGATION_SEARCH_LAZY_THETA_STAR:
            return SearchAlgorithm::lazyThetaStar;
        case BTS_NAVIGATION_SEARCH_KINEMATIC_A_STAR:
            return SearchAlgorithm::kinematicAStar;
        default:
            return std::nullopt;
    }
}

std::optional<QueryOptions> convertQuery(const BtsNavigationPathQuery* query) noexcept {
    if (!validStructure(query, legacyPathQuerySize) || !convert(query->start).finite()
        || !convert(query->goal).finite())
        return std::nullopt;
    QueryOptions options;
    if (!abi_detail::readPathPolicy(*query, options))
        return std::nullopt;
    if (hasField(query,
                 offsetof(BtsNavigationPathQuery, custom_policy),
                 sizeof(const BtsNavigationQueryPolicy*))
        && query->custom_policy)
        options.policies.generic = query->custom_policy->value;
    if (hasField(query,
                 offsetof(BtsNavigationObservedPathQuery, observer),
                 sizeof(const BtsNavigationQueryObserver*))) {
        const auto* extended = reinterpret_cast<const BtsNavigationObservedPathQuery*>(query);
        if (extended->observer)
            options.execution.observer = extended->observer->value;
    }
    if (hasField(query,
                 offsetof(BtsNavigationObservedPathQuery, costs),
                 sizeof(BtsNavigationTraversalCosts)))
        applyTraversalCosts(options,
                            reinterpret_cast<const BtsNavigationObservedPathQuery*>(query)->costs);
    if (!options.valid())
        return std::nullopt;
    return options;
}

float maximumInterVolumeGap(const BtsNavigationPathQuery* query) noexcept {
    if (!hasField(query,
                  offsetof(BtsNavigationPathQuery, maximum_inter_volume_gap),
                  sizeof(query->maximum_inter_volume_gap)))
        return 0.0F;
    return std::isfinite(query->maximum_inter_volume_gap) && query->maximum_inter_volume_gap >= 0.0F
               ? query->maximum_inter_volume_gap
               : -1.0F;
}

BtsNavigationStatus pathStatus(const PathResult& result) noexcept {
    switch (result.status) {
        case PathStatus::success:
        case PathStatus::partial:
            return BTS_NAVIGATION_SUCCESS;
        case PathStatus::noPath:
        case PathStatus::staleVolume:
            return BTS_NAVIGATION_NO_PATH;
        case PathStatus::invalidRequest:
            return BTS_NAVIGATION_INVALID_ARGUMENT;
        case PathStatus::budgetExceeded:
            return BTS_NAVIGATION_BUDGET_EXCEEDED;
        case PathStatus::cancelled:
            return BTS_NAVIGATION_CANCELLED;
        case PathStatus::timedOut:
            return BTS_NAVIGATION_TIMED_OUT;
    }
    return BTS_NAVIGATION_INTERNAL_ERROR;
}

BtsNavigationStatus createPath(PathResult result, BtsNavigationPath** outputPath) noexcept {
    if (!outputPath)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "output path is null");
    *outputPath = nullptr;
    const BtsNavigationStatus status = pathStatus(result);
    if (status != BTS_NAVIGATION_SUCCESS)
        return fail(status, result.message.empty() ? "path query failed" : result.message);
    return protect([&]() -> BtsNavigationStatus {
        auto path = std::make_unique<BtsNavigationPath>();
        path->value = std::move(result.path);
        *outputPath = path.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}
} // namespace beyond_the_stars::ffi_detail

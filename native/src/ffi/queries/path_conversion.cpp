#include <rgn/engine/plugins/plugin_query_configuration.h>
#include <rgn/ffi/abi/structure_sizes.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/queries/path_conversion.h>
#include <rgn/ffi/queries/path_handle.h>    // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/queries/policy_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>

#include <cmath>
#include <cstddef>
#include <cstring>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>

namespace rgn::ffi_detail {
RgnPathPoint convert(const PathPoint& point) noexcept {
    return {convert(point.position),
            convert(point.direction),
            convert(point.facingDirection),
            point.clearance,
            point.recommendedSpeed};
}

std::optional<SearchAlgorithm> convertAlgorithm(RgnNavigationSearchAlgorithm algorithm) noexcept {
    switch (algorithm) {
        case RGN_NAVIGATION_SEARCH_DIJKSTRA:
            return SearchAlgorithm::dijkstra;
        case RGN_NAVIGATION_SEARCH_A_STAR:
            return SearchAlgorithm::aStar;
        case RGN_NAVIGATION_SEARCH_THETA_STAR:
            return SearchAlgorithm::thetaStar;
        case RGN_NAVIGATION_SEARCH_LAZY_THETA_STAR:
            return SearchAlgorithm::lazyThetaStar;
        case RGN_NAVIGATION_SEARCH_KINEMATIC_A_STAR:
            return SearchAlgorithm::kinematicAStar;
        default:
            return std::nullopt;
    }
}

std::optional<QueryOptions> convertQuery(const RgnNavigationPathQuery* query) noexcept {
    if (!validStructure(query, legacyPathQuerySize) || !convert(query->start).finite()
        || !convert(query->goal).finite())
        return std::nullopt;
    QueryOptions options;
    if (!abi_detail::readPathPolicy(*query, options))
        return std::nullopt;
    if (hasField(query,
                 offsetof(RgnNavigationPathQuery, custom_policy),
                 sizeof(const RgnNavigationQueryPolicy*))
        && query->custom_policy)
        options.policies.generic = query->custom_policy->value;
    if (hasField(query,
                 offsetof(RgnNavigationObservedPathQuery, observer),
                 sizeof(const RgnNavigationQueryObserver*))) {
        const auto* extended = reinterpret_cast<const RgnNavigationObservedPathQuery*>(query);
        if (extended->observer)
            options.execution.observer = extended->observer->value;
    }
    if (hasField(query,
                 offsetof(RgnNavigationObservedPathQuery, costs),
                 sizeof(RgnNavigationTraversalCosts)))
        applyTraversalCosts(options,
                            reinterpret_cast<const RgnNavigationObservedPathQuery*>(query)->costs);
    if (!options.valid())
        return std::nullopt;
    return options;
}

float maximumInterVolumeGap(const RgnNavigationPathQuery* query) noexcept {
    if (!hasField(query,
                  offsetof(RgnNavigationPathQuery, maximum_inter_volume_gap),
                  sizeof(query->maximum_inter_volume_gap)))
        return 0.0F;
    return std::isfinite(query->maximum_inter_volume_gap) && query->maximum_inter_volume_gap >= 0.0F
               ? query->maximum_inter_volume_gap
               : -1.0F;
}

RgnNavigationStatus pathStatus(const PathResult& result) noexcept {
    switch (result.status) {
        case PathStatus::success:
        case PathStatus::partial:
            return RGN_NAVIGATION_SUCCESS;
        case PathStatus::noPath:
        case PathStatus::staleVolume:
            return RGN_NAVIGATION_NO_PATH;
        case PathStatus::invalidRequest:
            return RGN_NAVIGATION_INVALID_ARGUMENT;
        case PathStatus::budgetExceeded:
            return RGN_NAVIGATION_BUDGET_EXCEEDED;
        case PathStatus::cancelled:
            return RGN_NAVIGATION_CANCELLED;
        case PathStatus::timedOut:
            return RGN_NAVIGATION_TIMED_OUT;
    }
    return RGN_NAVIGATION_INTERNAL_ERROR;
}

RgnNavigationStatus createPath(PathResult result, RgnNavigationPath** outputPath) noexcept {
    if (!outputPath)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "output path is null");
    *outputPath = nullptr;
    const RgnNavigationStatus status = pathStatus(result);
    if (status != RGN_NAVIGATION_SUCCESS)
        return fail(status, result.message.empty() ? "path query failed" : result.message);
    return protect([&]() -> RgnNavigationStatus {
        auto path = std::make_unique<RgnNavigationPath>();
        path->value = std::move(result.path);
        *outputPath = path.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}
} // namespace rgn::ffi_detail

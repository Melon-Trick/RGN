// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/movement_route.h>
#include <rgn/support/interval_arithmetic.h>
#include <algorithm>
#include <limits>

namespace rgn::studio::simulation::clearance_detail {
inline SearchSourceStatus sourceStatus(MovementStatus status) noexcept {
    switch (status) {
        case MovementStatus::ready:
            return SearchSourceStatus::ready;
        case MovementStatus::workLimit:
            return SearchSourceStatus::workLimit;
        case MovementStatus::memoryLimit:
            return SearchSourceStatus::memoryLimit;
        case MovementStatus::numericRange:
            return SearchSourceStatus::numericRange;
        case MovementStatus::stale:
            return SearchSourceStatus::stale;
        case MovementStatus::missingData:
            return SearchSourceStatus::missingData;
        case MovementStatus::unsupported:
            return SearchSourceStatus::unsupported;
        case MovementStatus::allocationFailure:
            return SearchSourceStatus::allocationFailure;
        case MovementStatus::callbackFailure:
            return SearchSourceStatus::callbackFailure;
        default:
            return SearchSourceStatus::invalid;
    }
}

inline MovementRouteClearance sceneClearance(const Aabb& swept,
                                             const std::optional<Aabb>& domain,
                                             std::span<const Aabb> solids,
                                             WorkBudget& work) noexcept {
    const auto low = swept.minimum(), high = swept.maximum();
    auto gap = std::numeric_limits<double>::infinity();
    if (domain) {
        const auto fromLowerFace = low - domain->minimum();
        const auto fromUpperFace = domain->maximum() - high;
        gap = std::min({fromLowerFace.x,
                        fromLowerFace.y,
                        fromLowerFace.z,
                        fromUpperFace.x,
                        fromUpperFace.y,
                        fromUpperFace.z});
    }
    // B solids: O(B) charged work worst case, O(1) stack and no allocation.
    // The largest axis gap is the L-infinity distance between two boxes.
    // Each subtraction is rounded once, and min/max select an existing value.
    // Round the final positive minimum outwards once. The enclosing sweep and
    // this norm both bound Euclidean clearance from below. Zero is conclusive.
    for (const auto& obstacle : solids) {
        if (gap <= 0)
            break;
        if (!work.consume(1))
            return {SearchSourceStatus::workLimit};
        const auto forward = obstacle.minimum() - high;
        const auto backward = low - obstacle.maximum();
        gap = std::min(
            gap, std::max({forward.x, forward.y, forward.z, backward.x, backward.y, backward.z}));
    }
    return {SearchSourceStatus::ready, gap > 0 ? interval_detail::down(gap) : 0};
}
} // namespace rgn::studio::simulation::clearance_detail

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/avoidance.h>
#include <rgn/support/interval_arithmetic.h>

namespace rgn::motion_detail {
inline std::optional<Aabb>
expandedBounds(Vec3 low, Vec3 high, interval_detail::Interval reach) noexcept {
    using namespace interval_detail;
    if (!reach.valid())
        return {};
    return Aabb::fromCorners(
        {down(low.x - reach.hi), down(low.y - reach.hi), down(low.z - reach.hi)},
        {up(high.x + reach.hi), up(high.y + reach.hi), up(high.z + reach.hi)});
}
inline std::optional<Aabb> peerQueryBounds(Vec3 low,
                                           Vec3 high,
                                           double radius,
                                           interval_detail::Interval travel,
                                           const AvoidancePopulationSettings& settings) noexcept {
    using namespace interval_detail;
    const auto otherDiameter =
        mul({2, 2}, {settings.maximumActorRadius, settings.maximumActorRadius});
    const auto clearance = settings.clearance;
    const auto reach =
        add(add(add({radius, radius}, otherDiameter), travel), {clearance, clearance});
    // One peer radius reaches the peer center, the second reaches its observed
    // AABB even when the center lies outside it. O(1) work and scratch.
    return expandedBounds(low, high, reach);
}
} // namespace rgn::motion_detail

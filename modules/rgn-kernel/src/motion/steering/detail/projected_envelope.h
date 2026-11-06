// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/support/interval_arithmetic.h>
#include <rgn/world/geometry.h>

namespace rgn::steering_detail {
// Bounds min(to·axis) - max(from·axis). Fixed 3D support corners, O(1)
// work and scratch. Subtract before projecting to avoid cancellation
// from two large absolute dot products, then round outward.
inline interval_detail::Interval
projectedGap(const Aabb& from, const Aabb& to, Vec3 axis) noexcept {
    using namespace interval_detail;
    const auto axisGap =
        [](double direction, double fromLow, double fromHigh, double toLow, double toHigh) {
            if (direction == 0)
                return Interval{0, 0};
            const auto rear = direction > 0 ? toLow : toHigh;
            const auto front = direction > 0 ? fromHigh : fromLow;
            return mul({direction, direction}, add({rear, rear}, {-front, -front}));
        };
    const auto low = from.minimum(), high = from.maximum();
    const auto otherLow = to.minimum(), otherHigh = to.maximum();
    const auto x = axisGap(axis.x, low.x, high.x, otherLow.x, otherHigh.x);
    const auto y = axisGap(axis.y, low.y, high.y, otherLow.y, otherHigh.y);
    const auto z = axisGap(axis.z, low.z, high.z, otherLow.z, otherHigh.z);
    return add(add(x, y), z);
}
} // namespace rgn::steering_detail

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/world/geometry.h>
#include <cstddef>
#include <cmath>

namespace rgn::steering_detail {
inline Vec3 interpolate(Vec3 left, Vec3 right, double amount) noexcept {
    return {std::lerp(left.x, right.x, amount),
            std::lerp(left.y, right.y, amount),
            std::lerp(left.z, right.z, amount)};
}
struct VectorMean {
    std::size_t count{};
    std::optional<Vec3> value;
    void offer(std::optional<Vec3> sample) noexcept {
        if (!sample)
            return;
        ++count;
        // O(1) update and storage. Interpolate finite components to avoid
        // overflowing sums, with rounding in the caller's observation order.
        value = value ? interpolate(*value, *sample, 1 / static_cast<double>(count)) : *sample;
    }
};
} // namespace rgn::steering_detail

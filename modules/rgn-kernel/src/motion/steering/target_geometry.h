// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/steering.h>
#include <cmath>

namespace rgn::steering_detail {
struct TargetOffset {
    Vec3 offset;
    double distance;
};
// Fixed-dimensional geometry only: no arrival or speed policy. O(1) time and
// local storage, no temporary/retained allocation or callbacks. Keep the former
// subtraction/length order and reject overflow before either strategy uses it.
inline std::optional<Vec3> targetPoint(const SteeringInput& input, double anticipation = 0) {
    if (!input.motion)
        return input.target;
    if (!input.epoch)
        return {};
    const auto time = input.epoch->time - input.motion->sampledAt + anticipation;
    if (!std::isfinite(time))
        return {};
    const auto point = input.target + input.motion->velocity * time;
    return point.finite() ? std::optional<Vec3>(point) : std::nullopt;
}
inline std::optional<TargetOffset> targetOffset(const SteeringInput& input) {
    const auto point = targetPoint(input);
    if (!point)
        return {};
    const auto offset = *point - input.observed.position;
    if (!offset.finite())
        return {};
    const auto distance = offset.length();
    if (!std::isfinite(distance))
        return {};
    return TargetOffset{offset, distance};
}
} // namespace rgn::steering_detail

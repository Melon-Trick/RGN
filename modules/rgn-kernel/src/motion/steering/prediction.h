// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "target_geometry.h"
#include <algorithm>

namespace rgn::steering_detail {
// Fixed 3D, O(1) time/temporary storage, no retained state or allocation. Scale
// distance/speed before division so an unrepresentable uncapped ratio saturates
// at the PUBLIC horizon. This is a constant-velocity heuristic, not an intercept
// proof. Host observation age is included once. Callback/physical costs excluded.
inline std::optional<Vec3> predictedTarget(const SteeringInput& input,
                                           const SteeringSettings& settings) {
    const auto current = targetOffset(input);
    if (!current)
        return {};
    const auto horizon = settings.prediction->maximumPredictionTime;
    double anticipation{};
    if (current->distance > 0 && settings.maximumSpeed > 0 && horizon > 0) {
        const auto scale = std::max(current->distance, settings.maximumSpeed);
        const auto distance = current->distance / scale, speed = settings.maximumSpeed / scale;
        anticipation = speed == 0 || distance >= horizon * speed
                           ? horizon
                           : std::min(horizon, distance / speed);
    }
    return targetPoint(input, anticipation);
}
} // namespace rgn::steering_detail

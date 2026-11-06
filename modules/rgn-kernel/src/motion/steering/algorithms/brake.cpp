// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include <algorithm>
#include <cmath>

namespace rgn::steering_detail {
SteeringStatus
validateBrakeTarget(const SteeringInput& input, const SteeringSettings&, WorkContext&) {
    const auto* target = std::get_if<SteeringBrakeTarget>(input.drive);
    return target && std::isfinite(target->deceleration) && target->deceleration >= 0
               ? SteeringStatus::ready
               : SteeringStatus::invalidInput;
}

SteeringVelocity brake(const SteeringInput& input, const SteeringSettings&, WorkContext&) {
    // One norm and scalar reduction, O(1) work/storage, without allocations.
    // A product overflowing toward negative infinity also lands at rest.
    // Composition, profile limits and physical stopping are separate.
    const auto velocity = input.observed.velocity;
    const auto deceleration = std::get<SteeringBrakeTarget>(*input.drive).deceleration;
    if (deceleration == 0)
        return {SteeringStatus::ready, velocity};
    const auto speed = velocity.length();
    const auto remaining = std::fma(-deceleration, input.interval, speed);
    if (remaining <= 0 || speed == 0)
        return {SteeringStatus::ready, Vec3{}};
    if (!std::isfinite(remaining))
        return {SteeringStatus::numericRange, {}};
    return {SteeringStatus::ready, velocity * (std::min(remaining, speed) / speed)};
}
} // namespace rgn::steering_detail

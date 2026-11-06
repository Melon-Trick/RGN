// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/steering.h>
#include <cmath>

namespace rgn::steering_detail {
inline double integratedVelocityComponent(double velocity, double acceleration, double interval) {
    const auto preferred = std::fma(acceleration, interval, velocity);
    if (std::isfinite(preferred) || std::signbit(acceleration) == std::signbit(velocity))
        return preferred;
    // Some software FMA runtimes overflow the product before cancellation.
    // If the unscaled sum fits, the opposing terms bound the product by twice
    // the largest finite magnitude. Scale both terms, then restore the result.
    return std::fma(acceleration / 2, interval, velocity / 2) * 2;
}

// Fixed 3D: at most six fused operations, O(1) work and local storage,
// without history or allocation. Common regulation, avoidance and physical
// execution are separate.
inline SteeringVelocity accelerationPreference(const SteeringInput& input, Vec3 acceleration) {
    const auto velocity = input.observed.velocity;
    const Vec3 preferred{integratedVelocityComponent(velocity.x, acceleration.x, input.interval),
                         integratedVelocityComponent(velocity.y, acceleration.y, input.interval),
                         integratedVelocityComponent(velocity.z, acceleration.z, input.interval)};
    return preferred.finite() ? SteeringVelocity{SteeringStatus::ready, preferred}
                              : SteeringVelocity{SteeringStatus::numericRange, {}};
}
} // namespace rgn::steering_detail

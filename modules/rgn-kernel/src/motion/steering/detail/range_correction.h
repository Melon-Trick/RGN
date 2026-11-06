// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "target_geometry.h"

namespace rgn::steering_detail {
// Fixed 3D: O(1) time/local memory, no allocation, history or retained target.
// Target drift and optional signed outward speed are added to the radial
// feedback before common speed/acceleration bounds. These bounds can invalidate the
// unconstrained linear stability analysis; no physical safety proof is implied.
// Registry/lookup/callback/physics costs are excluded from this local bound.
inline SteeringVelocity correctedDirection(const SteeringInput& input,
                                           Vec3 inward,
                                           double error,
                                           double responseTime,
                                           double expansionSpeed = 0) {
    const auto base = input.motion ? input.motion->velocity : Vec3{};
    if (error == 0 && expansionSpeed == 0)
        return {SteeringStatus::ready, base};
    const auto speed = error / responseTime - expansionSpeed;
    if (!std::isfinite(speed))
        return {SteeringStatus::numericRange, {}};
    const auto value = base + inward * speed;
    return value.finite() ? SteeringVelocity{SteeringStatus::ready, value}
                          : SteeringVelocity{SteeringStatus::numericRange, {}};
}

inline SteeringVelocity correctedRange(const SteeringInput& input,
                                       const TargetOffset& offset,
                                       double desiredDistance,
                                       double responseTime) {
    const auto error = offset.distance - desiredDistance;
    if (error == 0)
        return correctedDirection(input, {}, error, responseTime);
    if (offset.distance == 0)
        return {SteeringStatus::undefinedDirection, {}};
    return correctedDirection(input, offset.offset / offset.distance, error, responseTime);
}
} // namespace rgn::steering_detail

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/target_geometry.h"

namespace rgn::steering_detail {
// A fixed-dimensional cross product: O(1) time/scratch, no allocation or
// retained history. The frame's normal sets the sign of the relative increment.
SteeringVelocity
strafe(const SteeringInput& input, const SteeringSettings& settings, WorkContext&) {
    if (!settings.tangential)
        return {SteeringStatus::invalidSettings, {}};
    if (!input.planeNormal)
        return {SteeringStatus::missingPlane, {}};
    const auto speed = settings.tangential->speed;
    if (speed == 0)
        return {SteeringStatus::ready, Vec3{}};
    const auto target = targetOffset(input);
    if (!target)
        return {SteeringStatus::numericRange, {}};
    const auto direction = target->offset.unit();
    const auto tangent = direction ? cross(*input.planeNormal, *direction).unit() : std::nullopt;
    if (!tangent)
        return {SteeringStatus::undefinedDirection, {}};
    return {SteeringStatus::ready, *tangent * speed};
}
} // namespace rgn::steering_detail

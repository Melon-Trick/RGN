// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/target_geometry.h"

namespace rgn::steering_detail {
SteeringVelocity
arrive(const SteeringInput& input, const SteeringSettings& settings, WorkContext&) {
    const auto target = targetOffset(input);
    if (!target)
        return {SteeringStatus::numericRange, {}};
    if (target->distance == 0 || target->distance <= settings.arrivalRadius)
        return {SteeringStatus::ready, Vec3{}};
    const auto scale = target->distance < settings.slowingRadius
                           ? (target->distance - settings.arrivalRadius)
                                 / (settings.slowingRadius - settings.arrivalRadius)
                           : 1.;
    const auto direction = target->offset.unit();
    return {SteeringStatus::ready, *direction * (settings.maximumSpeed * scale)};
}
} // namespace rgn::steering_detail

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/target_geometry.h"

namespace rgn::steering_detail {
SteeringVelocity seek(const SteeringInput& input, const SteeringSettings& settings, WorkContext&) {
    const auto target = targetOffset(input);
    if (!target)
        return {SteeringStatus::numericRange, {}};
    if (target->distance == 0)
        return {SteeringStatus::ready, Vec3{}};
    const auto direction = target->offset.unit();
    return {SteeringStatus::ready, *direction * settings.maximumSpeed};
}
} // namespace rgn::steering_detail

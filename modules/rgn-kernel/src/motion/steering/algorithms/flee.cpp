// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/target_geometry.h"

namespace rgn::steering_detail {
SteeringStatus validateFlee(const SteeringInput&, const SteeringSettings& settings, WorkContext&) {
    return settings.flee ? SteeringStatus::ready : SteeringStatus::invalidSettings;
}
SteeringVelocity flee(const SteeringInput& input, const SteeringSettings& settings, WorkContext&) {
    const auto target = targetOffset(input);
    if (!target)
        return {SteeringStatus::numericRange, {}};
    if (target->distance == 0 || target->distance >= settings.flee->safeDistance)
        return {SteeringStatus::ready, Vec3{}};
    return {SteeringStatus::ready, *target->offset.unit() * (-settings.maximumSpeed)};
}
} // namespace rgn::steering_detail

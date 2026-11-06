// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/acceleration_preference.h"

namespace rgn::steering_detail {
SteeringStatus validateDirectedAccelerationTarget(const SteeringInput& input,
                                                  const SteeringSettings&,
                                                  WorkContext&) {
    const auto* target =
        input.drive ? std::get_if<SteeringDirectedAccelerationTarget>(input.drive) : nullptr;
    return target && target->direction.finite() && std::isfinite(target->magnitude)
                   && target->magnitude >= 0
               ? SteeringStatus::ready
               : SteeringStatus::invalidInput;
}

SteeringVelocity accelerate(const SteeringInput& input, const SteeringSettings&, WorkContext&) {
    const auto& target = std::get<SteeringDirectedAccelerationTarget>(*input.drive);
    if (target.magnitude == 0)
        return accelerationPreference(input, {});
    const auto axis = target.direction.unit();
    return axis ? accelerationPreference(input, *axis * target.magnitude)
                : SteeringVelocity{SteeringStatus::undefinedDirection, {}};
}
} // namespace rgn::steering_detail

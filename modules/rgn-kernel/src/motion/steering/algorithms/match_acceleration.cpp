// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/acceleration_preference.h"

namespace rgn::steering_detail {
SteeringStatus
validateAccelerationTarget(const SteeringInput& input, const SteeringSettings&, WorkContext&) {
    const auto* target =
        input.drive ? std::get_if<SteeringAccelerationTarget>(input.drive) : nullptr;
    return target && target->acceleration.finite() ? SteeringStatus::ready
                                                   : SteeringStatus::invalidInput;
}

SteeringVelocity
matchAcceleration(const SteeringInput& input, const SteeringSettings&, WorkContext&) {
    return accelerationPreference(input,
                                  std::get<SteeringAccelerationTarget>(*input.drive).acceleration);
}
} // namespace rgn::steering_detail

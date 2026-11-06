// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include <cmath>

namespace rgn::steering_detail {
SteeringStatus
validateDirectionTarget(const SteeringInput& input, const SteeringSettings&, WorkContext&) {
    const auto* target = input.drive ? std::get_if<SteeringDirectionTarget>(input.drive) : nullptr;
    return target && target->direction.finite() && std::isfinite(target->speed)
                   && target->speed >= 0
               ? SteeringStatus::ready
               : SteeringStatus::invalidInput;
}

SteeringVelocity moveDirection(const SteeringInput& input, const SteeringSettings&, WorkContext&) {
    const auto& target = std::get<SteeringDirectionTarget>(*input.drive);
    if (target.speed == 0)
        return {SteeringStatus::ready, Vec3{}};
    const auto axis = target.direction.unit();
    return axis ? SteeringVelocity{SteeringStatus::ready, *axis * target.speed}
                : SteeringVelocity{SteeringStatus::undefinedDirection, {}};
}
} // namespace rgn::steering_detail

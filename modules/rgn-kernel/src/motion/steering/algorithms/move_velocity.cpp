// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"

namespace rgn::steering_detail {
SteeringStatus
validateVelocityTarget(const SteeringInput& input, const SteeringSettings&, WorkContext&) {
    const auto* target = input.drive ? std::get_if<SteeringVelocityTarget>(input.drive) : nullptr;
    return target && target->velocity.finite() ? SteeringStatus::ready
                                               : SteeringStatus::invalidInput;
}

SteeringVelocity moveVelocity(const SteeringInput& input, const SteeringSettings&, WorkContext&) {
    return {SteeringStatus::ready, std::get<SteeringVelocityTarget>(*input.drive).velocity};
}
} // namespace rgn::steering_detail

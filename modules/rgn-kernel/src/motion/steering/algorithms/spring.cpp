// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/damped_response.h"
#include "../detail/target_geometry.h"

namespace rgn::steering_detail {
SteeringStatus
validateSpring(const SteeringInput& input, const SteeringSettings& settings, WorkContext&) {
    if (!settings.spring)
        return SteeringStatus::invalidSettings;
    if (!input.motion)
        return SteeringStatus::missingTargetMotion;
    if (input.lead)
        return SteeringStatus::incompatibleAxis;
    return input.interval <= settings.spring->maximumInterval
               ? SteeringStatus::ready
               : SteeringStatus::incompatibleInterval;
}

SteeringVelocity
spring(const SteeringInput& input, const SteeringSettings& settings, WorkContext&) {
    const auto target = targetPoint(input);
    const auto response = dampedResponse(input.interval, *settings.spring);
    if (!target || !response)
        return {SteeringStatus::numericRange, {}};
    const auto velocity = input.motion->velocity;
    const auto error = *target - input.observed.position;
    const auto relative = input.observed.velocity - velocity;
    const auto preferred =
        velocity + error * response->positionGain + relative * response->velocityGain;
    return preferred.finite() ? SteeringVelocity{SteeringStatus::ready, preferred}
                              : SteeringVelocity{SteeringStatus::numericRange, {}};
}
} // namespace rgn::steering_detail

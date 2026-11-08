// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/damped_response.h"
#include "../detail/target_geometry.h"

namespace rgn::steering_detail {
SteeringVelocity
elasticFollow(const SteeringInput& input, const SteeringSettings& settings, WorkContext&) {
    if (!settings.spring->preferredDistance)
        return {SteeringStatus::invalidSettings, {}};
    const auto target = targetOffset(input);
    const auto response = dampedResponse(input.interval, *settings.spring);
    if (!target || !response)
        return {SteeringStatus::numericRange, {}};
    const auto distance = *settings.spring->preferredDistance;
    const auto velocity = input.motion->velocity;
    if (target->distance == 0)
        return distance == 0 ? SteeringVelocity{SteeringStatus::ready, velocity}
                             : SteeringVelocity{SteeringStatus::undefinedDirection, {}};
    const auto inward = target->offset / target->distance;
    const auto relative = dot(input.observed.velocity - velocity, inward);
    const auto speed = std::fma(
        target->distance - distance, response->positionGain, relative * response->velocityGain);
    const auto preferred = velocity + inward * speed;
    return preferred.finite() ? SteeringVelocity{SteeringStatus::ready, preferred}
                              : SteeringVelocity{SteeringStatus::numericRange, {}};
}
} // namespace rgn::steering_detail

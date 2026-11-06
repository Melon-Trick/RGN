// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/response_interval.h"

namespace rgn::steering_detail {
SteeringStatus
validatePlane(const SteeringInput& input, const SteeringSettings& settings, WorkContext&) {
    if (!input.plane)
        return SteeringStatus::missingPlane;
    if (!settings.plane)
        return SteeringStatus::invalidSettings;
    return compatibleResponse(input.interval, settings.plane->responseTime)
               ? SteeringStatus::ready
               : SteeringStatus::incompatibleInterval;
}

SteeringVelocity
maintainPlane(const SteeringInput& input, const SteeringSettings& settings, WorkContext&) {
    // Fixed 3D: O(1) work and local storage, no allocations or history.
    // With h = interval and T = response time, the unsaturated position error
    // and velocity update for a linear ramp has determinant h/(2T) and trace
    // 1-h/(2T). The interval check bounds both poles in this static model.
    // Common saturation, other steering axes and actual host motion are separate.
    const auto& plane = *input.plane;
    const auto offset = input.observed.position - plane.origin;
    const auto error = plane.signedDistance - dot(offset, plane.normal);
    const auto velocity = plane.normal * (error / settings.plane->responseTime);
    return velocity.finite() ? SteeringVelocity{SteeringStatus::ready, velocity}
                             : SteeringVelocity{SteeringStatus::numericRange, {}};
}
} // namespace rgn::steering_detail

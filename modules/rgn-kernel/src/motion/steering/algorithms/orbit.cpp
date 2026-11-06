// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/range_correction.h"
#include "../detail/response_interval.h"

namespace rgn::steering_detail {
SteeringStatus
validateOrbit(const SteeringInput& input, const SteeringSettings& settings, WorkContext&) {
    if (!input.linearPlaneNormal)
        return SteeringStatus::missingPlane;
    if (!settings.range || settings.range->preferredDistance <= 0 || !settings.tangential
        || !settings.plane)
        return SteeringStatus::invalidSettings;
    return compatibleResponse(input.interval, settings.range->responseTime)
                   && compatibleResponse(input.interval, settings.plane->responseTime)
               ? SteeringStatus::ready
               : SteeringStatus::incompatibleInterval;
}

SteeringVelocity orbit(const SteeringInput& input, const SteeringSettings& settings, WorkContext&) {
    const auto center = targetOffset(input);
    if (!center)
        return {SteeringStatus::numericRange, {}};
    const auto inward = center->offset.unit();
    if (!inward)
        return {SteeringStatus::undefinedDirection, {}};

    // Fixed 3D: O(1) time and local storage, no allocation or retained state.
    // Form the two cross products in unit coordinates before restoring the
    // radius to avoid large-coordinate products. A cross product of parallel
    // unit directions has no tangent. This is local velocity feedback for a
    // fixed normal, with center drift counted once by correctedRange. Lookup,
    // regulation, avoidance and host validation are accounted for separately.
    const auto normal = *input.linearPlaneNormal;
    const auto side = cross(normal, *inward);
    const auto tangent = side.unit();
    if (!tangent)
        return {SteeringStatus::undefinedDirection, {}};
    const auto radial = cross(side, normal) * center->distance;
    const auto radius = radial.length();
    if (!std::isfinite(radius) || radius == 0)
        return {SteeringStatus::numericRange, {}};
    const auto range = correctedRange(
        input, {radial, radius}, settings.range->preferredDistance, settings.range->responseTime);
    if (range.status != SteeringStatus::ready)
        return range;
    const auto height = dot(*inward, normal) * center->distance;
    const auto velocity = *range.velocity + *tangent * settings.tangential->speed
                          + normal * (height / settings.plane->responseTime);
    return velocity.finite() ? SteeringVelocity{SteeringStatus::ready, velocity}
                             : SteeringVelocity{SteeringStatus::numericRange, {}};
}
} // namespace rgn::steering_detail

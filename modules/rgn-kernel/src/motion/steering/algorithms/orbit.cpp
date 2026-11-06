// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/range_correction.h"
#include "../detail/response_interval.h"
#include <algorithm>

namespace rgn::steering_detail {
namespace {
SteeringStatus radiusProgramStatus(const SteeringInput& input,
                                   const SteeringRangeSettings& settings) {
    if (!input.radiusProgram)
        return settings.preferredDistance > 0 ? SteeringStatus::ready
                                              : SteeringStatus::invalidSettings;
    const auto& program = *input.radiusProgram;
    const auto validRadius = [&](double radius) {
        return radius > 0 && radius >= settings.minimumDistance
               && radius <= settings.maximumDistance;
    };
    if (!input.epoch || !program.begin.frame.identity || !program.begin.frame.revision
        || !std::isfinite(program.begin.time) || !std::isfinite(program.endTime)
        || program.endTime <= program.begin.time || !validRadius(program.initialRadius)
        || !validRadius(program.finalRadius))
        return SteeringStatus::invalidInput;
    if (program.begin.frame != input.epoch->frame)
        return SteeringStatus::incompatibleFrame;
    if (input.epoch->time < program.begin.time)
        return SteeringStatus::staleTarget;
    return std::isfinite(program.endTime - program.begin.time) ? SteeringStatus::ready
                                                               : SteeringStatus::numericRange;
}

struct RadiusPreference {
    double radius, expansionSpeed;
};

// O(1) time and local memory, no history or allocation. The active portion
// of a phase is integrated analytically, including one that straddles the
// end time. This is a velocity preference. Host ramps, saturation and
// collisions can change the realized radius and are checked separately.
RadiusPreference radiusPreference(const SteeringInput& input, double fixedRadius) {
    if (!input.radiusProgram)
        return {fixedRadius, 0};
    const auto& program = *input.radiusProgram;
    const auto now = input.epoch->time;
    if (now >= program.endTime)
        return {program.finalRadius, 0};
    const auto duration = program.endTime - program.begin.time;
    const auto progress = (now - program.begin.time) / duration;
    const auto activeTime = std::min(input.interval, program.endTime - now);
    const auto shorter = std::min(duration, input.interval);
    const auto longer = std::max(duration, input.interval);
    const auto fraction = activeTime / shorter;
    const auto change = program.finalRadius - program.initialRadius;
    // Divide by the longer interval first. A brief whole program can have an
    // unrepresentable instantaneous rate but a finite mean over this phase.
    const auto rate = change / longer;
    const auto mean = std::isfinite(rate) ? rate * fraction : (change * fraction) / longer;
    return {std::lerp(program.initialRadius, program.finalRadius, progress), mean};
}
}

SteeringStatus
validateOrbit(const SteeringInput& input, const SteeringSettings& settings, WorkContext&) {
    if (!input.linearPlaneNormal)
        return SteeringStatus::missingPlane;
    if (!settings.range || !settings.tangential || !settings.plane)
        return SteeringStatus::invalidSettings;
    if (const auto status = radiusProgramStatus(input, *settings.range);
        status != SteeringStatus::ready)
        return status;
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
    const auto preference = radiusPreference(input, settings.range->preferredDistance);
    const auto range = correctedRange(input,
                                      {radial, radius},
                                      preference.radius,
                                      settings.range->responseTime,
                                      preference.expansionSpeed);
    if (range.status != SteeringStatus::ready)
        return range;
    const auto height = dot(*inward, normal) * center->distance;
    const auto velocity = *range.velocity + *tangent * settings.tangential->speed
                          + normal * (height / settings.plane->responseTime);
    return velocity.finite() ? SteeringVelocity{SteeringStatus::ready, velocity}
                             : SteeringVelocity{SteeringStatus::numericRange, {}};
}
} // namespace rgn::steering_detail

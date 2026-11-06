// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/orbit_geometry.h"
#include <algorithm>

namespace rgn::steering_detail {
namespace {
SteeringStatus radiusProgramStatus(const SteeringInput& input,
                                   const SteeringRangeSettings& settings) {
    if (!input.radiusProgram)
        return settings.preferredDistance > 0 ? SteeringStatus::ready
                                              : SteeringStatus::invalidSettings;
    const auto& program = *input.radiusProgram;
    if (!input.epoch || !program.begin.frame.identity || !program.begin.frame.revision
        || !std::isfinite(program.begin.time) || !std::isfinite(program.endTime)
        || program.endTime <= program.begin.time
        || !validOrbitRadius(program.initialRadius, settings)
        || !validOrbitRadius(program.finalRadius, settings))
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
    if (const auto status = orbitInputs(input, settings); status != SteeringStatus::ready)
        return status;
    if (input.ellipse)
        return SteeringStatus::incompatibleAxis;
    if (const auto status = radiusProgramStatus(input, *settings.range);
        status != SteeringStatus::ready)
        return status;
    return orbitInterval(input, settings);
}

SteeringVelocity orbit(const SteeringInput& input, const SteeringSettings& settings, WorkContext&) {
    const auto [status, geometry] = resolveOrbitGeometry(input);
    if (status != SteeringStatus::ready)
        return {status, {}};
    const auto preference = radiusPreference(input, settings.range->preferredDistance);
    return orbitVelocity(input,
                         settings,
                         geometry,
                         geometry.inward,
                         geometry.tangent,
                         geometry.radius - preference.radius,
                         preference.expansionSpeed);
}
} // namespace rgn::steering_detail

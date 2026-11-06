// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "facing_geometry.h"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace rgn::steering_detail {
namespace {
Vec3 project(Vec3 direction, Vec3 normal) {
    return cross(normal, cross(direction, normal));
}
SteeringVelocity
angularPreference(Vec3 axis, double angle, const SteeringFacingSettings& settings) {
    const auto speed =
        std::min(std::abs(angle) / settings.responseTime, settings.maximumAngularSpeed);
    return {SteeringStatus::ready, axis * std::copysign(speed, angle)};
}
}

SteeringStatus facingStatus(const SteeringInput& input, const SteeringSettings& settings) noexcept {
    if (!settings.facing)
        return SteeringStatus::invalidSettings;
    if (!input.facing)
        return SteeringStatus::missingFacingObservation;
    if (input.angularVelocityTarget)
        return SteeringStatus::incompatibleAxis;
    const auto response = settings.facing->responseTime;
    if (input.interval > response && input.interval - response >= response)
        return SteeringStatus::incompatibleInterval;
    return SteeringStatus::ready;
}

// Fixed 3D directions: O(1) time and scratch, no retained state. Normalizing
// before projection bounds cross products. atan2 keeps the aligned and
// reversal cases in the same units. The registry bounds angular acceleration.
SteeringVelocity faceDirection(const SteeringInput& input,
                               const SteeringFacingSettings& settings,
                               Vec3 direction,
                               MissingDirection missing) noexcept {
    auto from = input.facing->forward.unit();
    if (!from)
        return {SteeringStatus::undefinedDirection, {}};
    auto to = direction.unit();
    if (to && input.planeNormal)
        to = project(*to, *input.planeNormal).unit();
    if (!to)
        return missing == MissingDirection::brake
                   ? SteeringVelocity{SteeringStatus::ready, Vec3{}}
                   : SteeringVelocity{SteeringStatus::undefinedDirection, {}};

    if (input.planeNormal) {
        const auto normal = *input.planeNormal;
        from = project(*from, normal).unit();
        if (!from)
            return {SteeringStatus::undefinedDirection, {}};
        const auto sine = dot(normal, cross(*from, *to));
        const auto cosine = std::clamp(dot(*from, *to), -1., 1.);
        const auto angle = sine == 0 && cosine < 0 ? std::numbers::pi : std::atan2(sine, cosine);
        return angularPreference(normal, angle, settings);
    }

    const auto rotation = cross(*from, *to);
    const auto cosine = std::clamp(dot(*from, *to), -1., 1.);
    const auto axis = rotation.unit();
    if (axis)
        return angularPreference(*axis, std::atan2(rotation.length(), cosine), settings);
    if (cosine >= 0)
        return {SteeringStatus::ready, Vec3{}};
    const auto reversal =
        input.reversalAxis ? project(*input.reversalAxis, *from).unit() : std::nullopt;
    if (!reversal)
        return {SteeringStatus::undefinedDirection, {}};
    return angularPreference(*reversal, std::numbers::pi, settings);
}
}

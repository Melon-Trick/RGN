// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/target_geometry.h"
#include <algorithm>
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

// Direction-only aiming with fixed 3D vectors: O(1) time/scratch, no
// allocation. atan2 keeps the near-aligned and near-reversal branches in
// the same angular units. The caller applies the acceleration bound.
SteeringVelocity
faceTarget(const SteeringInput& input, const SteeringSettings& settings, WorkContext&) {
    if (!settings.facing)
        return {SteeringStatus::invalidSettings, {}};
    if (!input.facing)
        return {SteeringStatus::missingFacingObservation, {}};
    const auto response = settings.facing->responseTime;
    if (input.interval > response && input.interval - response >= response)
        return {SteeringStatus::incompatibleInterval, {}};
    auto from = input.facing->forward.unit();
    const auto offset = targetOffset(input);
    if (!offset)
        return {SteeringStatus::numericRange, {}};
    auto to = offset->offset.unit();
    if (!from || !to)
        return {SteeringStatus::undefinedDirection, {}};

    if (input.planeNormal) {
        const auto normal = *input.planeNormal;
        from = project(*from, normal).unit();
        to = project(*to, normal).unit();
        if (!from || !to)
            return {SteeringStatus::undefinedDirection, {}};
        const auto sine = dot(normal, cross(*from, *to));
        const auto cosine = std::clamp(dot(*from, *to), -1., 1.);
        const auto angle = sine == 0 && cosine < 0 ? std::numbers::pi : std::atan2(sine, cosine);
        return angularPreference(normal, angle, *settings.facing);
    }

    const auto rotation = cross(*from, *to);
    const auto cosine = std::clamp(dot(*from, *to), -1., 1.);
    const auto axis = rotation.unit();
    if (axis)
        return angularPreference(*axis, std::atan2(rotation.length(), cosine), *settings.facing);
    if (cosine >= 0)
        return {SteeringStatus::ready, Vec3{}};
    const auto reversal =
        input.reversalAxis ? project(*input.reversalAxis, *from).unit() : std::nullopt;
    if (!reversal)
        return {SteeringStatus::undefinedDirection, {}};
    return angularPreference(*reversal, std::numbers::pi, *settings.facing);
}
} // namespace rgn::steering_detail

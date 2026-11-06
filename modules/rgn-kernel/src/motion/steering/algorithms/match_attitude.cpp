// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/facing_geometry.h"
#include "../detail/frame_basis.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace rgn::steering_detail {
namespace {
// Log(to * transpose(from)) expressed in world axes. Recover the quaternion
// up to positive scale using its largest component, so the axis survives near
// pi. Only atan2 of the component ratio is needed, not a unit quaternion.
// O(1) work and scratch for fixed 3D frames, no allocations or history.
Vec3 rotationError(const FrameBasis& from, const FrameBasis& to) noexcept {
    const auto row = [&](Vec3 axis) {
        return from.transform({dot(to.forward, axis), dot(to.left, axis), dot(to.up, axis)});
    };
    const auto x = row({1, 0, 0}), y = row({0, 1, 0}), z = row({0, 0, 1});
    const auto trace = x.x + y.y + z.z;
    const Vec3 skew{z.y - y.z, x.z - z.x, y.x - x.y};
    const std::array squares{
        1 + trace, 1 + x.x - y.y - z.z, 1 + y.y - x.x - z.z, 1 + z.z - x.x - y.y};
    const auto largest = std::max_element(squares.begin(), squares.end());
    const auto sumXy = x.y + y.x, sumXz = x.z + z.x, sumYz = y.z + z.y;
    auto scalar = *largest;
    auto vector = skew;
    switch (largest - squares.begin()) {
        case 1:
            scalar = skew.x;
            vector = {*largest, sumXy, sumXz};
            break;
        case 2:
            scalar = skew.y;
            vector = {sumXy, *largest, sumYz};
            break;
        case 3:
            scalar = skew.z;
            vector = {sumXz, sumYz, *largest};
            break;
        default:
            break;
    }
    // Select the shorter arc. At an exact half turn the largest positive
    // component fixes the branch, with X/Y/Z order for equal components.
    const auto length = vector.length();
    const auto angle = 2 * std::atan2(length, std::abs(scalar));
    return length == 0 ? Vec3{}
                       : vector * (std::copysign(angle, scalar == 0 ? 1. : scalar) / length);
}
}

SteeringVelocity
matchAttitude(const SteeringInput& input, const SteeringSettings& settings, WorkContext&) {
    const auto status = facingStatus(input, settings);
    if (status != SteeringStatus::ready)
        return {status, {}};
    const auto* target = input.attitudeTarget;
    if (!target || !input.facing->upHint || !target->upHint || input.planeNormal
        || input.reversalAxis || !target->angularVelocity.finite()
        || !std::isfinite(target->epoch.time) || !target->epoch.frame.identity
        || !target->epoch.frame.revision)
        return {SteeringStatus::invalidInput, {}};
    if (target->epoch.frame != input.facing->epoch.frame)
        return {SteeringStatus::incompatibleFrame, {}};
    if (target->epoch.time != input.facing->epoch.time)
        return {SteeringStatus::staleTarget, {}};
    const auto from = frameBasis(input.facing->forward, *input.facing->upHint);
    const auto to = frameBasis(target->forward, *target->upHint);
    if (!from || !to)
        return {SteeringStatus::undefinedDirection, {}};
    const auto error = rotationError(*from, *to);
    const auto preferred = target->angularVelocity + error / settings.facing->responseTime;
    if (!preferred.finite())
        return {SteeringStatus::numericRange, {}};
    return {SteeringStatus::ready, preferred};
}
} // namespace rgn::steering_detail

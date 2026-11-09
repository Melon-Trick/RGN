// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/smoothing.h>

namespace rgn::smoothing_detail {
struct CurveJoinCheck {
    MovementStatus status;
    Vec3 acceleration{};
};
// One realized cubic: O(1) arithmetic/stack, no allocation or retained proof.
// The model attests its exact polynomial; this never fits samples. Endpoint
// displacement/velocity use the existing public checks, acceleration uses
// the explicit curve allowance. Model/host preparation costs are separate.
inline CurveJoinCheck checkCurveJoin(const MovementCubicReference& reference,
                                     const MovementRequest& request,
                                     MovementChecks checks,
                                     SmoothingCurveConstraints constraints,
                                     std::optional<Vec3> previous,
                                     bool first,
                                     bool last) noexcept {
    const auto& c = reference.controls;
    const auto velocity = [&](std::size_t i) { return (c[i + 1] - c[i]) * (3 / request.duration); };
    const auto startVelocity = velocity(0), middleVelocity = velocity(1), endVelocity = velocity(2);
    const auto beginAcceleration = (middleVelocity - startVelocity) * (2 / request.duration);
    const auto endAcceleration = (endVelocity - middleVelocity) * (2 / request.duration);
    if (!startVelocity.finite() || !middleVelocity.finite() || !endVelocity.finite()
        || !beginAcceleration.finite() || !endAcceleration.finite())
        return {MovementStatus::numericRange};
    if (c[0].length() > checks.positionTolerance
        || (c[3] - (request.terminal.position - request.initial.position)).length()
               > checks.positionTolerance
        || (startVelocity - request.initial.velocity).length() > checks.velocityTolerance
        || (endVelocity - request.terminal.velocity).length() > checks.velocityTolerance)
        return {MovementStatus::refused};
    const auto maximum = constraints.maximumAccelerationError;
    if ((previous && (beginAcceleration - *previous).length() > maximum)
        || (constraints.zeroBoundaryAcceleration
            && ((first && beginAcceleration.length() > maximum)
                || (last && endAcceleration.length() > maximum))))
        return {MovementStatus::refused};
    return {MovementStatus::ready, endAcceleration};
}
} // namespace rgn::smoothing_detail

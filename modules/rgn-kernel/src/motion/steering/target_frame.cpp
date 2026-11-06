// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/motion/steering.h>
#include <cmath>

namespace rgn {
SteeringOffsetResult resolveSteeringOffset(const SteeringFrameObservation& observed,
                                           Vec3 localOffset,
                                           SteeringEpoch expected,
                                           WorkBudget& work) noexcept {
    if (!work.consume(1))
        return {SteeringStatus::workLimit, {}};
    if (!observed.epoch.frame.identity || !observed.epoch.frame.revision || !expected.frame.identity
        || !expected.frame.revision || !observed.revision.identity || !observed.revision.revision
        || !std::isfinite(observed.epoch.time) || !std::isfinite(expected.time)
        || !observed.origin.finite() || !observed.linearVelocity.finite()
        || !observed.angularVelocity.finite() || !localOffset.finite())
        return {SteeringStatus::invalidInput, {}};
    if (observed.epoch.frame != expected.frame)
        return {SteeringStatus::incompatibleFrame, {}};
    if (observed.epoch.time != expected.time)
        return {SteeringStatus::staleTarget, {}};

    // Fixed 3D basis: O(1) work and scratch, no retained pose or allocation.
    // Scale the directions before the cross products. A direction pair that
    // cannot define a representable transverse axis is refused.
    const auto forward = observed.forward.unit();
    const auto upHint = observed.upHint.unit();
    if (!forward || !upHint)
        return {SteeringStatus::invalidInput, {}};
    const auto left = cross(*upHint, *forward).unit();
    if (!left)
        return {SteeringStatus::invalidInput, {}};
    const auto up = cross(*forward, *left);
    const auto arm = *forward * localOffset.x + *left * localOffset.y + up * localOffset.z;
    const auto position = observed.origin + arm;
    const auto velocity = observed.linearVelocity + cross(observed.angularVelocity, arm);
    if (!arm.finite() || !position.finite() || !velocity.finite())
        return {SteeringStatus::numericRange, {}};

    return {
        SteeringStatus::ready,
        SteeringTargetObservation{position,
                                  SteeringTargetMotion{velocity,
                                                       expected.frame,
                                                       observed.revision,
                                                       expected.time,
                                                       expected.time,
                                                       SteeringTargetTimeModel::instantaneous}}};
}
} // namespace rgn

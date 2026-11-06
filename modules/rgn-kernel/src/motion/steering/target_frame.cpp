// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/motion/steering.h>
#include "detail/frame_basis.h"
#include <cmath>

namespace rgn {
namespace {
using steering_detail::FrameBasis;

SteeringStatus validateFrame(const SteeringFrameObservation& observed,
                             Vec3 localOffset,
                             SteeringEpoch expected,
                             WorkBudget& work) noexcept {
    if (!work.consume(1))
        return SteeringStatus::workLimit;
    if (!observed.epoch.frame.identity || !observed.epoch.frame.revision || !expected.frame.identity
        || !expected.frame.revision || !observed.revision.identity || !observed.revision.revision
        || !std::isfinite(observed.epoch.time) || !std::isfinite(expected.time)
        || !observed.origin.finite() || !observed.linearVelocity.finite()
        || !observed.angularVelocity.finite() || !localOffset.finite())
        return SteeringStatus::invalidInput;
    if (observed.epoch.frame != expected.frame)
        return SteeringStatus::incompatibleFrame;
    if (observed.epoch.time != expected.time)
        return SteeringStatus::staleTarget;
    return SteeringStatus::ready;
}

SteeringOffsetResult resolveOffset(const SteeringFrameObservation& observed,
                                   const FrameBasis& basis,
                                   Vec3 localOffset) noexcept {
    // Fixed 3D basis: O(1) work and scratch, no retained pose or allocation.
    const auto arm = basis.transform(localOffset);
    const auto position = observed.origin + arm;
    const auto velocity = observed.linearVelocity + cross(observed.angularVelocity, arm);
    if (!arm.finite() || !position.finite() || !velocity.finite())
        return {SteeringStatus::numericRange, {}};

    return {
        SteeringStatus::ready,
        SteeringTargetObservation{position,
                                  SteeringTargetMotion{velocity,
                                                       observed.epoch.frame,
                                                       observed.revision,
                                                       observed.epoch.time,
                                                       observed.epoch.time,
                                                       SteeringTargetTimeModel::instantaneous}}};
}
}

SteeringOffsetResult resolveSteeringOffset(const SteeringFrameObservation& observed,
                                           Vec3 localOffset,
                                           SteeringEpoch expected,
                                           WorkBudget& work) noexcept {
    const auto status = validateFrame(observed, localOffset, expected, work);
    if (status != SteeringStatus::ready)
        return {status, {}};
    const auto basis = steering_detail::frameBasis(observed.forward, observed.upHint);
    if (!basis)
        return {SteeringStatus::invalidInput, {}};
    return resolveOffset(observed, *basis, localOffset);
}

SteeringPoseResult resolveSteeringPose(const SteeringFrameObservation& observed,
                                       const SteeringLocalPose& local,
                                       SteeringEpoch expected,
                                       WorkBudget& work) noexcept {
    const auto status = validateFrame(observed, local.offset, expected, work);
    if (status != SteeringStatus::ready)
        return {status, {}};
    const auto reference = steering_detail::frameBasis(observed.forward, observed.upHint);
    const auto attitude = steering_detail::frameBasis(local.forward, local.upHint);
    if (!reference || !attitude)
        return {SteeringStatus::invalidInput, {}};
    const auto translation = resolveOffset(observed, *reference, local.offset);
    if (!translation.target)
        return {translation.status, {}};
    return {SteeringStatus::ready,
            SteeringPoseTarget{*translation.target,
                               {reference->transform(attitude->forward),
                                observed.angularVelocity,
                                observed.epoch,
                                reference->transform(attitude->up)}}};
}
} // namespace rgn

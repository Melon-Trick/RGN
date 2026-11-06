// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/steering.h>
#include <cmath>

namespace rgn::steering_detail {
inline SteeringStatus validateFrameObservation(const SteeringFrameObservation& observed,
                                               SteeringEpoch expected) noexcept {
    if (!observed.epoch.frame.identity || !observed.epoch.frame.revision || !expected.frame.identity
        || !expected.frame.revision || !observed.revision.identity || !observed.revision.revision
        || !std::isfinite(observed.epoch.time) || !std::isfinite(expected.time)
        || !observed.origin.finite() || !observed.linearVelocity.finite()
        || !observed.angularVelocity.finite())
        return SteeringStatus::invalidInput;
    if (observed.epoch.frame != expected.frame)
        return SteeringStatus::incompatibleFrame;
    return observed.epoch.time == expected.time ? SteeringStatus::ready
                                                : SteeringStatus::staleTarget;
}

// Fixed 3D, O(1) time and storage. The arm is relative to the origin in
// world axes. Callers check the resulting velocity for numerical range.
inline Vec3 framePointVelocity(const SteeringFrameObservation& observed, Vec3 arm) noexcept {
    return observed.linearVelocity + cross(observed.angularVelocity, arm);
}

inline SteeringTargetMotion framePointMotion(const SteeringFrameObservation& observed,
                                             Vec3 velocity) noexcept {
    return {velocity,
            observed.epoch.frame,
            observed.revision,
            observed.epoch.time,
            observed.epoch.time,
            SteeringTargetTimeModel::instantaneous};
}
} // namespace rgn::steering_detail

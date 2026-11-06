// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "frame_basis.h"
#include "steering_snapshot.h"
#include <rgn/motion/passing_side.h>

namespace rgn::steering_detail {
inline bool validSide(SteeringSide side) noexcept {
    return side == SteeringSide::left || side == SteeringSide::right;
}
inline SteeringStatus validateSideGuide(const SideGuide& guide, SideGuideEpoch expected) noexcept {
    const auto& frame = guide.frame;
    if (!frame.origin.finite() || !std::isfinite(guide.minimumOffset)
        || !std::isfinite(guide.maximumOffset) || guide.minimumOffset > guide.maximumOffset)
        return SteeringStatus::invalidInput;
    return validateGuideEpoch(frame.epoch, frame.revision, expected.steering, expected.guide);
}
inline SidePreferenceResult sidePlane(const SideGuide& guide, Vec3 left, double offset) noexcept {
    if (offset < guide.minimumOffset || offset > guide.maximumOffset)
        return {SteeringStatus::incompatibleAxis, {}};
    return {SteeringStatus::ready,
            SteeringPlaneRequest{steeringAlgorithms::maintainPlane,
                                 {guide.frame.origin, left, offset, guide.frame.epoch}}};
}
} // namespace rgn::steering_detail

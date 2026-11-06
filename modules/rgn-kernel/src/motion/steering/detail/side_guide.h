// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "frame_basis.h"
#include "steering_snapshot.h"
#include <rgn/motion/passing_side.h>

namespace rgn::steering_detail {
inline SteeringStatus validateSideGuide(const SideGuide& guide,
                                        SideGuideEpoch expected,
                                        SteeringSide side,
                                        WorkBudget& work) noexcept {
    if (!work.consume(1))
        return SteeringStatus::workLimit;
    const auto& frame = guide.frame;
    if (!validSteeringEpoch(expected.steering) || !validSteeringEpoch(frame.epoch)
        || !validSteeringRevision(frame.revision) || !validSteeringRevision(expected.guide)
        || !frame.origin.finite() || !std::isfinite(guide.minimumOffset)
        || !std::isfinite(guide.maximumOffset) || guide.minimumOffset > guide.maximumOffset
        || (side != SteeringSide::left && side != SteeringSide::right))
        return SteeringStatus::invalidInput;
    if (frame.epoch.frame != expected.steering.frame)
        return SteeringStatus::incompatibleFrame;
    if (frame.epoch.time != expected.steering.time || frame.revision != expected.guide)
        return SteeringStatus::staleTarget;
    return SteeringStatus::ready;
}
inline SidePreferenceResult sidePlane(const SideGuide& guide, Vec3 left, double offset) noexcept {
    if (offset < guide.minimumOffset || offset > guide.maximumOffset)
        return {SteeringStatus::incompatibleAxis, {}};
    return {SteeringStatus::ready,
            SteeringPlaneRequest{steeringAlgorithms::maintainPlane,
                                 {guide.frame.origin, left, offset, guide.frame.epoch}}};
}
} // namespace rgn::steering_detail

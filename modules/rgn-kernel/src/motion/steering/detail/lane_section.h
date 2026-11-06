// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "section_target.h"
#include "side_guide.h"
#include <algorithm>

namespace rgn::steering_detail {
struct LaneAim {
    SteeringStatus status;
    Vec3 target{}, left{};
    bool advances{};
};

inline LaneAim laneAim(const SteeringLaneSection& section,
                       SteeringGuideEpoch expected,
                       Vec3 position,
                       double lookAhead,
                       WorkBudget& work) noexcept {
    if (!work.consume(1))
        return {SteeringStatus::workLimit};
    const auto& guide = section.guide;
    const auto status = validateSideGuide(guide, expected);
    if (status != SteeringStatus::ready)
        return {status};
    if (!std::isfinite(lookAhead) || lookAhead <= 0 || !std::isfinite(section.length)
        || section.length <= 0)
        return {SteeringStatus::invalidSettings};
    const auto basis = frameBasis(guide.frame.forward, guide.frame.upHint);
    if (!basis || !position.finite())
        return {SteeringStatus::invalidInput};
    // Fixed 3D basis, O(1) work and scratch. Measure from the section origin
    // first, and add only the remaining local distance to the observation.
    const auto relative = position - guide.frame.origin;
    const auto progress = dot(relative, basis->forward);
    const auto lateral = dot(relative, basis->left);
    if (!std::isfinite(progress) || !std::isfinite(lateral))
        return {SteeringStatus::numericRange};
    if (progress < 0 || progress > section.length || lateral < guide.minimumOffset
        || lateral > guide.maximumOffset)
        return {SteeringStatus::incompatibleAxis};
    const auto advance = std::min(lookAhead, section.length - progress);
    return {SteeringStatus::ready, position + basis->forward * advance, basis->left, advance > 0};
}
} // namespace rgn::steering_detail

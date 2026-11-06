// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../detail/lane_section.h"

namespace rgn {
SteeringSectionResult centerSteeringLane(const SteeringLaneSection& section,
                                         SteeringGuideEpoch expected,
                                         Vec3 position,
                                         double lookAhead,
                                         WorkBudget& work) noexcept {
    const auto aim = steering_detail::laneAim(section, expected, position, lookAhead, work);
    if (aim.status != SteeringStatus::ready)
        return {aim.status, {}};
    const auto plane = steering_detail::sidePlane(section.guide, aim.left, 0);
    if (plane.status != SteeringStatus::ready)
        return {plane.status, {}};
    return steering_detail::sectionArrival(
        position, aim.target, aim.advances, expected, plane.normal);
}
} // namespace rgn

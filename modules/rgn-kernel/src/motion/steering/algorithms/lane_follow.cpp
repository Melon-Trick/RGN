// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../detail/lane_section.h"

namespace rgn {
SteeringSectionResult followSteeringLane(const SteeringLaneSection& section,
                                         SteeringGuideEpoch expected,
                                         Vec3 position,
                                         double lookAhead,
                                         WorkBudget& work) noexcept {
    const auto aim = steering_detail::laneAim(section, expected, position, lookAhead, work);
    if (aim.status != SteeringStatus::ready)
        return {aim.status, {}};
    return steering_detail::sectionArrival(position, aim.target, aim.advances, expected);
}
} // namespace rgn

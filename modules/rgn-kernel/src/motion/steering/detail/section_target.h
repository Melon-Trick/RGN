// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/steering_section.h>
#include <cmath>

namespace rgn::steering_detail {
inline SteeringSectionResult
sectionArrival(Vec3 position,
               Vec3 target,
               bool advances,
               SteeringGuideEpoch epoch,
               std::optional<SteeringPlaneRequest> normal = {}) noexcept {
    if (!target.finite() || (advances && target == position))
        return {SteeringStatus::numericRange, {}};
    return {
        SteeringStatus::ready,
        SteeringSectionPreference{{target,
                                   SteeringTargetMotion{{},
                                                        epoch.steering.frame,
                                                        epoch.guide,
                                                        epoch.steering.time,
                                                        epoch.steering.time,
                                                        SteeringTargetTimeModel::instantaneous}},
                                  normal}};
}
} // namespace rgn::steering_detail

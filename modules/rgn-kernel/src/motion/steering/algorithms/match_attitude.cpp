// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/facing_geometry.h"

namespace rgn::steering_detail {
SteeringVelocity
matchAttitude(const SteeringInput& input, const SteeringSettings& settings, WorkContext&) {
    const auto correction = attitudeCorrection(input, settings);
    if (correction.status != SteeringStatus::ready)
        return correction;
    const auto preferred = input.attitudeTarget->angularVelocity + *correction.velocity;
    if (!preferred.finite())
        return {SteeringStatus::numericRange, {}};
    return {SteeringStatus::ready, preferred};
}
} // namespace rgn::steering_detail

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/facing_geometry.h"

namespace rgn::steering_detail {
SteeringVelocity
alignOrientation(const SteeringInput& input, const SteeringSettings& settings, WorkContext&) {
    if (input.attitudeTarget && input.attitudeTarget->angularVelocity != Vec3{})
        return {SteeringStatus::invalidInput, {}};
    return attitudeCorrection(input, settings);
}
} // namespace rgn::steering_detail

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/facing_geometry.h"

namespace rgn::steering_detail {
SteeringVelocity
faceVelocity(const SteeringInput& input, const SteeringSettings& settings, WorkContext&) {
    if (const auto status = facingStatus(input, settings); status != SteeringStatus::ready)
        return {status, {}};
    return faceDirection(input, *settings.facing, input.observed.velocity, MissingDirection::brake);
}
}

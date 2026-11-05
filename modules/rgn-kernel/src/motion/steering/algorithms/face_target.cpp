// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/facing_geometry.h"
#include "../detail/target_geometry.h"

namespace rgn::steering_detail {
SteeringVelocity
faceTarget(const SteeringInput& input, const SteeringSettings& settings, WorkContext&) {
    if (const auto status = facingStatus(input, settings); status != SteeringStatus::ready)
        return {status, {}};
    const auto offset = targetOffset(input);
    if (!offset)
        return {SteeringStatus::numericRange, {}};
    return faceDirection(input, *settings.facing, offset->offset, MissingDirection::refuse);
}
} // namespace rgn::steering_detail

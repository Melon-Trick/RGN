// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"

namespace rgn::steering_detail {
SteeringVelocity
matchAngularVelocity(const SteeringInput& input, const SteeringSettings&, WorkContext&) {
    if (!input.angularVelocityTarget)
        return {SteeringStatus::missingTargetMotion, {}};
    // A dated vector goes directly to the shared regulator. O(1) work and
    // storage, no allocation, attitude error, or pose-response interval.
    return {SteeringStatus::ready, input.angularVelocityTarget->velocity};
}
} // namespace rgn::steering_detail

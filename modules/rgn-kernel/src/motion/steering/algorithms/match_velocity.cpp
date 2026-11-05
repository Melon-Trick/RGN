// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"

namespace rgn::steering_detail {
SteeringStatus validateMotion(const SteeringInput& input, const SteeringSettings&, WorkContext&) {
    return input.motion ? SteeringStatus::ready : SteeringStatus::missingTargetMotion;
}
SteeringVelocity matchVelocity(const SteeringInput& input, const SteeringSettings&, WorkContext&) {
    // Preference only: the registry applies the common speed/acceleration bounds.
    return {SteeringStatus::ready, input.motion->velocity};
}
} // namespace rgn::steering_detail

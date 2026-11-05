// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"

namespace rgn::steering_detail {
SteeringVelocity stop(const SteeringInput&, const SteeringSettings&, WorkContext&) {
    // Zero preference; the shared service regulates deceleration from the real
    // observation. This is not instantaneous physical stopping.
    return {SteeringStatus::ready, Vec3{}};
}
} // namespace rgn::steering_detail

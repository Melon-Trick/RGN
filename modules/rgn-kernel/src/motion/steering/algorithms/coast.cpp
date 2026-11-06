// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"

namespace rgn::steering_detail {
SteeringVelocity coast(const SteeringInput& input, const SteeringSettings&, WorkContext&) {
    if (!std::get_if<SteeringCoastTarget>(input.drive))
        return {SteeringStatus::invalidInput, {}};
    return {SteeringStatus::ready, {}, true};
}
} // namespace rgn::steering_detail

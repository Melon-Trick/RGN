// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/prediction.h"

namespace rgn::steering_detail {
SteeringStatus validateEvasion(const SteeringInput& input,
                               const SteeringSettings& settings,
                               WorkContext& context) {
    const auto fleeStatus = validateFlee(input, settings, context);
    return fleeStatus == SteeringStatus::ready ? validatePrediction(input, settings, context)
                                               : fleeStatus;
}
SteeringVelocity
evade(const SteeringInput& input, const SteeringSettings& settings, WorkContext& context) {
    const auto point = predictedTarget(input, settings);
    if (!point)
        return {SteeringStatus::numericRange, {}};
    return flee({input.observed, *point, nullptr, input.epoch}, settings, context);
}
} // namespace rgn::steering_detail

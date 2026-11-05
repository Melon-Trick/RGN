// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/prediction.h"

namespace rgn::steering_detail {
SteeringStatus validatePrediction(const SteeringInput& input,
                                  const SteeringSettings& settings,
                                  WorkContext& context) {
    if (!settings.prediction)
        return SteeringStatus::invalidSettings;
    return validateMotion(input, settings, context);
}
SteeringVelocity
pursue(const SteeringInput& input, const SteeringSettings& settings, WorkContext& context) {
    const auto point = predictedTarget(input, settings);
    if (!point)
        return {SteeringStatus::numericRange, {}};
    return seek({input.observed, *point, nullptr, input.epoch}, settings, context);
}
} // namespace rgn::steering_detail

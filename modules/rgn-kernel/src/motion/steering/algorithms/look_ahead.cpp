// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/facing_geometry.h"
#include <cmath>

namespace rgn::steering_detail {
// One forecast and two fixed-size directions. O(1) work and scratch after
// the host forecast, which has its own charged queries and scratch.
SteeringVelocity
lookAhead(const SteeringInput& input, const SteeringSettings& settings, WorkContext&) {
    if (const auto status = facingStatus(input, settings); status != SteeringStatus::ready)
        return {status, {}};
    if (!settings.prediction)
        return {SteeringStatus::invalidSettings, {}};
    if (!input.displacementPrediction)
        return {SteeringStatus::missingDisplacementPrediction, {}};
    const auto& forecast = *input.displacementPrediction;
    if (!input.epoch || !forecast.displacement.finite() || !std::isfinite(forecast.horizon)
        || forecast.horizon <= 0 || !forecast.epoch.frame.identity || !forecast.epoch.frame.revision
        || !std::isfinite(forecast.epoch.time))
        return {SteeringStatus::invalidInput, {}};
    if (forecast.epoch.frame != input.epoch->frame)
        return {SteeringStatus::incompatibleFrame, {}};
    if (forecast.epoch.time != input.epoch->time)
        return {SteeringStatus::staleDisplacementPrediction, {}};
    if (forecast.horizon > settings.prediction->maximumPredictionTime)
        return {SteeringStatus::predictionHorizonExceeded, {}};
    return faceDirection(input, *settings.facing, forecast.displacement, MissingDirection::brake);
}
}

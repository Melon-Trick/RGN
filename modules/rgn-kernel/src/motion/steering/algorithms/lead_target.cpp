// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/target_geometry.h"
#include <cmath>

namespace rgn {
namespace steering_detail {
SteeringLeadResult propagateLead(SteeringTarget target,
                                 SteeringEpoch epoch,
                                 const SteeringLeadPrediction& lead,
                                 const SteeringPredictionSettings& settings) noexcept {
    const auto& motion = *target.motion;
    if (!lead.acceleration.finite() || !std::isfinite(lead.anticipation) || lead.anticipation < 0
        || !std::isfinite(lead.modelUntil) || lead.modelUntil < motion.sampledAt
        || lead.acceleration.length() > *settings.maximumTargetAcceleration)
        return {SteeringStatus::invalidInput, {}};
    if (epoch.time > lead.modelUntil)
        return {SteeringStatus::staleTarget, {}};
    const auto age = epoch.time - motion.sampledAt;
    const auto limit = settings.maximumPredictionTime;
    if (age > limit || lead.anticipation > limit - age
        || lead.anticipation > lead.modelUntil - epoch.time
        || (motion.timeModel == SteeringTargetTimeModel::instantaneous && lead.anticipation > 0))
        return {SteeringStatus::predictionHorizonExceeded, {}};
    const auto duration = age + lead.anticipation;
    if (duration > limit)
        return {SteeringStatus::predictionHorizonExceeded, {}};

    // Fixed 3D propagation: O(1) time and local storage with no retained
    // history or allocation. Fused Horner evaluation avoids forming t^2,
    // which may overflow even when the accelerated displacement is finite.
    // This is a constant-acceleration model, outside host trajectory checks.
    const auto positionAt = [&](double position, double velocity, double acceleration) {
        return std::fma(std::fma(acceleration, duration * .5, velocity), duration, position);
    };
    const auto& position = target.position;
    const auto& velocity = motion.velocity;
    const auto& acceleration = lead.acceleration;
    const SteeringPredictedMotion prediction{{positionAt(position.x, velocity.x, acceleration.x),
                                              positionAt(position.y, velocity.y, acceleration.y),
                                              positionAt(position.z, velocity.z, acceleration.z)},
                                             {std::fma(acceleration.x, duration, velocity.x),
                                              std::fma(acceleration.y, duration, velocity.y),
                                              std::fma(acceleration.z, duration, velocity.z)},
                                             lead.anticipation};
    return prediction.position.finite() && prediction.velocity.finite()
               ? SteeringLeadResult{SteeringStatus::ready, prediction}
               : SteeringLeadResult{SteeringStatus::numericRange, {}};
}
}

SteeringLeadResult predictSteeringLead(SteeringTarget target,
                                       SteeringEpoch epoch,
                                       const SteeringLeadPrediction& lead,
                                       const SteeringPredictionSettings& settings,
                                       WorkBudget& work) noexcept {
    if (!work.consume(1))
        return {SteeringStatus::workLimit, {}};
    if (!target.position.finite() || !epoch.frame.identity || !epoch.frame.revision
        || !std::isfinite(epoch.time))
        return {SteeringStatus::invalidInput, {}};
    if (!settings.maximumTargetAcceleration
        || !steering_detail::validTargetPredictionSettings(settings))
        return {SteeringStatus::invalidSettings, {}};
    if (!target.motion)
        return {SteeringStatus::missingTargetMotion, {}};
    const auto status = steering_detail::targetObservationStatus(target.motion, epoch);
    return status == SteeringStatus::ready
               ? steering_detail::propagateLead(target, epoch, lead, settings)
               : SteeringLeadResult{status, {}};
}

namespace steering_detail {
SteeringStatus
validateLeadTarget(const SteeringInput& input, const SteeringSettings& settings, WorkContext&) {
    if (!settings.prediction || !settings.prediction->maximumTargetAcceleration)
        return SteeringStatus::invalidSettings;
    if (!input.motion)
        return SteeringStatus::missingTargetMotion;
    return input.lead ? SteeringStatus::ready : SteeringStatus::invalidInput;
}

SteeringVelocity
leadTarget(const SteeringInput& input, const SteeringSettings& settings, WorkContext& context) {
    const auto result = propagateLead(
        {input.target, input.motion}, *input.epoch, *input.lead, *settings.prediction);
    if (!result.prediction)
        return {result.status, {}};
    return seek(
        {input.observed, result.prediction->position, nullptr, input.epoch}, settings, context);
}
}
} // namespace rgn

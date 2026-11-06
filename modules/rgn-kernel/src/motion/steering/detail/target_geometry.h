// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/steering.h>
#include <cmath>

namespace rgn::steering_detail {
struct TargetOffset {
    Vec3 offset;
    double distance;
};
// The caller has validated the observation, epoch and acceleration limit.
SteeringLeadResult propagateLead(SteeringTarget,
                                 SteeringEpoch,
                                 const SteeringLeadPrediction&,
                                 const SteeringPredictionSettings&) noexcept;
inline bool validTargetPredictionSettings(const SteeringPredictionSettings& settings) noexcept {
    const auto nonnegative = [](double value) { return std::isfinite(value) && value >= 0; };
    return nonnegative(settings.maximumPredictionTime)
           && (!settings.maximumTargetAcceleration
               || nonnegative(*settings.maximumTargetAcceleration));
}
inline SteeringStatus targetObservationStatus(const SteeringTargetMotion* targetMotion,
                                              const std::optional<SteeringEpoch>& epoch) noexcept {
    if (!targetMotion)
        return SteeringStatus::ready;
    const auto& motion = *targetMotion;
    if (!epoch || !motion.velocity.finite() || !motion.frame.identity || !motion.frame.revision
        || !motion.observation.identity || !motion.observation.revision
        || !std::isfinite(motion.sampledAt) || !std::isfinite(motion.validUntil)
        || motion.validUntil < motion.sampledAt
        || (motion.timeModel != SteeringTargetTimeModel::linear
            && !(motion.timeModel == SteeringTargetTimeModel::instantaneous
                 && motion.validUntil == motion.sampledAt)))
        return SteeringStatus::invalidInput;
    if (motion.frame != epoch->frame)
        return SteeringStatus::incompatibleFrame;
    if (epoch->time < motion.sampledAt || epoch->time > motion.validUntil)
        return SteeringStatus::staleTarget;
    return std::isfinite(epoch->time - motion.sampledAt) ? SteeringStatus::ready
                                                         : SteeringStatus::numericRange;
}
// Fixed-dimensional geometry only: no arrival or speed policy. O(1) time and
// local storage, no temporary/retained allocation or callbacks. Keep the former
// subtraction/length order and reject overflow before either strategy uses it.
inline std::optional<Vec3> targetPoint(const SteeringInput& input, double anticipation = 0) {
    if (!input.motion)
        return input.target;
    if (!input.epoch)
        return {};
    const auto time = input.epoch->time - input.motion->sampledAt + anticipation;
    if (!std::isfinite(time))
        return {};
    const auto point = input.target + input.motion->velocity * time;
    return point.finite() ? std::optional<Vec3>(point) : std::nullopt;
}
inline std::optional<TargetOffset> targetOffset(Vec3 point, Vec3 observer) {
    const auto offset = point - observer;
    if (!offset.finite())
        return {};
    const auto distance = offset.length();
    if (!std::isfinite(distance))
        return {};
    return TargetOffset{offset, distance};
}
inline std::optional<TargetOffset> targetOffset(const SteeringInput& input) {
    const auto point = targetPoint(input);
    return point ? targetOffset(*point, input.observed.position) : std::nullopt;
}
} // namespace rgn::steering_detail

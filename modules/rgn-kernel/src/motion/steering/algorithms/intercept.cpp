// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/target_geometry.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace rgn {
namespace {
Vec3 scaleByPowerOfTwo(Vec3 value, int exponent) noexcept {
    return {std::scalbn(value.x, exponent),
            std::scalbn(value.y, exponent),
            std::scalbn(value.z, exponent)};
}

double speedMargin(Vec3 velocity, double speed) noexcept {
    // Pair the largest component with the speed before subtracting the
    // other squared components. In particular, a transverse component
    // survives when the largest component equals speed exactly.
    std::array components{std::abs(velocity.x), std::abs(velocity.y), std::abs(velocity.z)};
    std::iter_swap(components.begin(), std::max_element(components.begin(), components.end()));
    const auto main = components.front();
    const auto margin = (speed - main) * (speed + main);
    return std::fma(-components[2], components[2], std::fma(-components[1], components[1], margin));
}

double encounterTime(double distance, double closing, int speedExponent) noexcept {
    // The mantissa quotient stays bounded. Apply the net exponent once
    // so neither a world closing speed nor an intermediate time overflows.
    int distanceExponent{}, closingExponent{};
    const auto scaledDistance = std::frexp(distance, &distanceExponent);
    const auto scaledClosing = std::frexp(closing, &closingExponent);
    return std::scalbn(scaledDistance / scaledClosing,
                       distanceExponent - closingExponent - speedExponent);
}

SteeringInterceptionResult
solveInterception(const SteeringInput& input, double maximumSpeed, double horizon) noexcept {
    const auto current = steering_detail::targetPoint(input);
    if (!current)
        return {SteeringStatus::numericRange, {}};
    const auto offset = steering_detail::targetOffset(*current, input.observed.position);
    if (!offset)
        return {SteeringStatus::numericRange, {}};
    if (offset->distance == 0)
        return {SteeringStatus::ready, SteeringInterception{*current, 0}};
    if (input.motion && input.motion->timeModel == SteeringTargetTimeModel::instantaneous)
        return {SteeringStatus::predictionHorizonExceeded, {}};

    // Fixed 3D: O(1) time and local storage, no allocation or iteration.
    // In scaled speed units the velocity ball reaches the target when
    // closing = sqrt(speed^2 - lateral^2) - along is positive. This is
    // the larger inverse-time root, hence the earliest positive time.
    // Rationalize the subtraction for a receding target. Power-of-two
    // scaling avoids squaring world speeds. Host feasibility is separate.
    const auto targetVelocity = input.motion ? input.motion->velocity : Vec3{};
    const auto scale = std::max({maximumSpeed,
                                 std::abs(targetVelocity.x),
                                 std::abs(targetVelocity.y),
                                 std::abs(targetVelocity.z)});
    if (scale == 0)
        return {SteeringStatus::noInterception, {}};
    int exponent{};
    std::frexp(scale, &exponent);
    const auto velocity = scaleByPowerOfTwo(targetVelocity, -exponent);
    const auto speed = std::scalbn(maximumSpeed, -exponent);
    int offsetExponent{};
    const auto scaledDistance = std::frexp(offset->distance, &offsetExponent);
    const auto displacement = scaleByPowerOfTwo(offset->offset, -offsetExponent);
    // Form the cross product before dividing by the norm. Exactly
    // collinear represented components retain a zero lateral speed.
    const auto along = dot(displacement, velocity) / scaledDistance;
    const auto lateral = cross(displacement, velocity).length() / scaledDistance;
    if (lateral > speed)
        return {SteeringStatus::noInterception, {}};
    const auto reach = std::sqrt((speed - lateral) * (speed + lateral));
    const auto closing = along > 0 ? speedMargin(velocity, speed) / (reach + along) : reach - along;
    if (closing <= 0)
        return {SteeringStatus::noInterception, {}};
    const auto time = encounterTime(offset->distance, closing, exponent);
    if (time > horizon)
        return {SteeringStatus::predictionHorizonExceeded, {}};
    if (time == 0)
        return {SteeringStatus::numericRange, {}};
    const Vec3 point{std::fma(targetVelocity.x, time, current->x),
                     std::fma(targetVelocity.y, time, current->y),
                     std::fma(targetVelocity.z, time, current->z)};
    return point.finite() ? SteeringInterceptionResult{SteeringStatus::ready,
                                                       SteeringInterception{point, time}}
                          : SteeringInterceptionResult{SteeringStatus::numericRange, {}};
}
}

SteeringInterceptionResult predictSteeringInterception(Vec3 observer,
                                                       SteeringTarget target,
                                                       std::optional<SteeringEpoch> epoch,
                                                       double maximumSpeed,
                                                       double horizon,
                                                       WorkBudget& work) noexcept {
    if (!work.consume(1))
        return {SteeringStatus::workLimit, {}};
    if (!observer.finite() || !target.position.finite()
        || (epoch
            && (!epoch->frame.identity || !epoch->frame.revision || !std::isfinite(epoch->time))))
        return {SteeringStatus::invalidInput, {}};
    if (!std::isfinite(maximumSpeed) || maximumSpeed < 0 || !std::isfinite(horizon) || horizon < 0)
        return {SteeringStatus::invalidSettings, {}};
    const MovementState observed{observer, {}, {}, 0};
    const SteeringInput input{observed, target.position, target.motion, epoch};
    const auto status = steering_detail::targetObservationStatus(input.motion, input.epoch);
    return status == SteeringStatus::ready ? solveInterception(input, maximumSpeed, horizon)
                                           : SteeringInterceptionResult{status, {}};
}

namespace steering_detail {
SteeringStatus
validateInterception(const SteeringInput&, const SteeringSettings& settings, WorkContext&) {
    return settings.prediction ? SteeringStatus::ready : SteeringStatus::invalidSettings;
}

SteeringVelocity
intercept(const SteeringInput& input, const SteeringSettings& settings, WorkContext& context) {
    const auto result =
        solveInterception(input, settings.maximumSpeed, settings.prediction->maximumPredictionTime);
    if (!result.interception)
        return {result.status, {}};
    return seek(
        {input.observed, result.interception->position, nullptr, input.epoch}, settings, context);
}
}
} // namespace rgn

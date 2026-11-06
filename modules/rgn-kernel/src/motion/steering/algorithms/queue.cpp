// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/motion/queue.h>
#include "../detail/steering_snapshot.h"
#include <rgn/support/interval_arithmetic.h>
#include <algorithm>
#include <cmath>
#include <numbers>

namespace rgn {
namespace {
bool nonnegative(double value) noexcept {
    return std::isfinite(value) && value >= 0;
}
bool valid(const QueueSettings& settings) noexcept {
    return nonnegative(settings.minimumGap) && nonnegative(settings.timeHeadway)
           && nonnegative(settings.responseTime) && settings.responseTime > 0
           && nonnegative(settings.maximumSpeed) && nonnegative(settings.brakingDeceleration)
           && settings.brakingDeceleration > 0;
}
interval_detail::Interval axisGap(double direction,
                                  double selfLow,
                                  double selfHigh,
                                  double predecessorLow,
                                  double predecessorHigh) noexcept {
    using namespace interval_detail;
    if (direction == 0)
        return {0, 0};
    const auto rear = direction > 0 ? predecessorLow : predecessorHigh;
    const auto front = direction > 0 ? selfHigh : selfLow;
    return mul({direction, direction}, add({rear, rear}, {-front, -front}));
}
interval_detail::Interval
projectedGap(const Aabb& self, const Aabb& predecessor, Vec3 forward) noexcept {
    using interval_detail::add;
    const auto selfLow = self.minimum(), selfHigh = self.maximum();
    const auto otherLow = predecessor.minimum(), otherHigh = predecessor.maximum();
    // Fixed 3D support corners. Subtract before projecting to avoid
    // cancellation from two large absolute dot products. Round outward.
    const auto x = axisGap(forward.x, selfLow.x, selfHigh.x, otherLow.x, otherHigh.x);
    const auto y = axisGap(forward.y, selfLow.y, selfHigh.y, otherLow.y, otherHigh.y);
    const auto z = axisGap(forward.z, selfLow.z, selfHigh.z, otherLow.z, otherHigh.z);
    return add(add(x, y), z);
}
} // namespace

QueueResult evaluateQueue(const NeighborSource& source,
                          QueueOrder order,
                          const QueueObservation& observed,
                          const QueueSettings& settings,
                          WorkBudget& work) noexcept {
    if (!work.consume(1))
        return {SteeringStatus::workLimit, {}};
    if (!valid(settings))
        return {SteeringStatus::invalidSettings, {}};
    if (!steering_detail::validSteeringRevision(order.revision)
        || !steering_detail::validSteeringRevision(observed.order) || !observed.self.body.value)
        return {SteeringStatus::invalidInput, {}};
    const auto snapshot = steering_detail::validateSteeringSnapshot(
        source.description(), order.population, observed.epoch);
    if (snapshot != SteeringStatus::ready)
        return {snapshot, {}};
    if (order.revision != observed.order)
        return {SteeringStatus::staleTarget, {}};
    const auto actors = source.observations();
    if (order.frontToBack.size() > actors.size() || observed.rank >= order.frontToBack.size())
        return {SteeringStatus::invalidInput, {}};
    const auto selfIndex = order.frontToBack[observed.rank];
    if (selfIndex >= actors.size())
        return {SteeringStatus::invalidInput, {}};
    const auto& self = actors[selfIndex];
    if (observed.self.time != observed.epoch.time
        || !steering_detail::sameSteeringObservation(self.observation, observed.self))
        return {SteeringStatus::staleTarget, {}};
    if (observed.rank == 0)
        return {SteeringStatus::ready, {}};

    // One local link, O(1) time and memory independent of queue length.
    // The producer owns the immutable order. Geometry and actuation proofs
    // remain with the separate movement preparation/admission.
    if (!work.consume(1))
        return {SteeringStatus::workLimit, {}};
    const auto previous = order.frontToBack[observed.rank - 1];
    if (previous >= actors.size() || previous == selfIndex)
        return {SteeringStatus::invalidInput, {}};
    const auto& predecessor = actors[previous];
    if (predecessor.observation.time != observed.epoch.time)
        return {SteeringStatus::staleTarget, {}};
    if (self.knowledge != NeighborKnowledge::linearVelocity
        || predecessor.knowledge != NeighborKnowledge::linearVelocity)
        return {SteeringStatus::missingTargetMotion, {}};
    const auto axis = observed.forward.unit();
    if (!axis || !predecessor.observation.body.value
        || predecessor.observation.body.value == observed.self.body.value)
        return {SteeringStatus::invalidInput, {}};
    const auto& ownState = self.observation.state;
    const auto& otherState = predecessor.observation.state;
    const auto separation = dot(otherState.position - ownState.position, *axis);
    const auto selfSpeed = dot(ownState.velocity, *axis);
    const auto otherSpeed = dot(otherState.velocity, *axis);
    const auto gap = projectedGap(self.envelope, predecessor.envelope, *axis);
    if (!gap.valid() || !std::isfinite(separation) || !std::isfinite(selfSpeed)
        || !std::isfinite(otherSpeed))
        return {SteeringStatus::numericRange, {}};
    if (separation <= 0)
        return {SteeringStatus::invalidInput, {}};

    const auto preferredGap =
        std::fma(settings.timeHeadway, std::max(0., selfSpeed), settings.minimumGap);
    const auto speed = std::max(0., otherSpeed) + (gap.lo - preferredGap) / settings.responseTime;
    if (!std::isfinite(speed))
        return {SteeringStatus::numericRange, {}};
    const auto available = std::max(0., gap.lo - settings.minimumGap);
    // sqrt(2*a*d), factored to avoid overflow of a*d before the square root.
    // A positive overflow of the final speed simply exceeds the cruise cap.
    const auto brakingSpeed =
        std::sqrt(available) * std::sqrt(settings.brakingDeceleration) * std::numbers::sqrt2;
    const auto cap = std::min(settings.maximumSpeed, brakingSpeed);
    const auto velocity = *axis * std::clamp(speed, 0., cap);
    return {
        SteeringStatus::ready,
        QueuePreference{
            predecessor.observation.body,
            gap.lo,
            {steeringAlgorithms::moveVelocity, SteeringVelocityTarget{velocity}, observed.epoch},
            cap}};
}
} // namespace rgn

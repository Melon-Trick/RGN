// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/motion/queue.h>
#include "../detail/projected_envelope.h"
#include "../detail/steering_snapshot.h"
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
QueueResult resolveQueue(const NeighborSource& source,
                         SourceRevision order,
                         SourceRevision population,
                         std::size_t count,
                         const QueueObservation& observed,
                         const QueueSettings& settings,
                         WorkBudget& work,
                         auto readIndex) noexcept {
    if (!work.consume(1))
        return {SteeringStatus::workLimit, {}};
    if (!valid(settings))
        return {SteeringStatus::invalidSettings, {}};
    if (!steering_detail::validSteeringRevision(order)
        || !steering_detail::validSteeringRevision(observed.order) || !observed.self.body.value)
        return {SteeringStatus::invalidInput, {}};
    const auto snapshot =
        steering_detail::validateSteeringSnapshot(source.description(), population, observed.epoch);
    if (snapshot != SteeringStatus::ready)
        return {snapshot, {}};
    if (order != observed.order)
        return {SteeringStatus::staleTarget, {}};
    const auto actors = source.observations();
    if (count > actors.size() || observed.rank >= count)
        return {SteeringStatus::invalidInput, {}};
    const auto selfIndex = readIndex(observed.rank);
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
    const auto previous = readIndex(observed.rank - 1);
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
    const auto gap = steering_detail::projectedGap(self.envelope, predecessor.envelope, *axis);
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
} // namespace

QueueResult evaluateQueue(const NeighborSource& source,
                          QueueOrder order,
                          const QueueObservation& observed,
                          const QueueSettings& settings,
                          WorkBudget& work) noexcept {
    return resolveQueue(source,
                        order.revision,
                        order.population,
                        order.frontToBack.size(),
                        observed,
                        settings,
                        work,
                        [&](std::size_t rank) { return order.frontToBack[rank]; });
}

QueueResult evaluateQueueLink(const NeighborSource& source,
                              QueueLink link,
                              const QueueObservation& observed,
                              const QueueSettings& settings,
                              WorkBudget& work) noexcept {
    return resolveQueue(source,
                        link.revision,
                        link.population,
                        link.count,
                        observed,
                        settings,
                        work,
                        [&](std::size_t rank) {
                            return rank == observed.rank ? link.selfIndex : link.predecessorIndex;
                        });
}
} // namespace rgn

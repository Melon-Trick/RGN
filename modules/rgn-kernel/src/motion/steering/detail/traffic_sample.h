// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "side_guide.h"
#include <rgn/motion/traffic_steering.h>

namespace rgn::steering_detail {
struct TrafficSample {
    SteeringStatus status;
    std::span<const NeighborObservation> actors{};
    const NeighborObservation* self{};
    FrameBasis basis{};
};

inline bool nonnegativeTrafficSetting(double value) noexcept {
    return std::isfinite(value) && value >= 0;
}

inline TrafficSample trafficSample(const AvoidancePopulation& population,
                                   const SideGuide& guide,
                                   const TrafficObservation& observed,
                                   WorkBudget& work) noexcept {
    if (!work.consume(1))
        return {SteeringStatus::workLimit};
    const auto status = validateSideGuide(guide, observed.guide);
    if (status != SteeringStatus::ready)
        return {status};
    const auto* source = population.source();
    if (!source)
        return {SteeringStatus::invalidInput};
    const auto snapshot = validateSteeringSnapshot(
        source->description(), observed.population, observed.guide.steering);
    if (snapshot != SteeringStatus::ready)
        return {snapshot};
    const auto actors = source->observations();
    const auto basis = frameBasis(guide.frame.forward, guide.frame.upHint);
    if (observed.selfIndex >= actors.size() || !basis)
        return {SteeringStatus::invalidInput};
    const auto& self = actors[observed.selfIndex];
    if (observed.self.time != observed.guide.steering.time
        || !sameSteeringObservation(self.observation, observed.self))
        return {SteeringStatus::staleTarget};
    if (self.knowledge != NeighborKnowledge::linearVelocity)
        return {SteeringStatus::missingTargetMotion};
    return {SteeringStatus::ready, actors, &self, *basis};
}

inline SteeringStatus
trafficPeer(const TrafficSample& sample, std::size_t index, WorkBudget& work) noexcept {
    if (!work.consume(1))
        return SteeringStatus::workLimit;
    if (index >= sample.actors.size() || &sample.actors[index] == sample.self)
        return SteeringStatus::invalidInput;
    const auto& peer = sample.actors[index];
    if (!peer.observation.body.value
        || peer.observation.body.value == sample.self->observation.body.value)
        return SteeringStatus::invalidInput;
    if (peer.observation.time != sample.self->observation.time)
        return SteeringStatus::staleTarget;
    return peer.knowledge == NeighborKnowledge::linearVelocity
               ? SteeringStatus::ready
               : SteeringStatus::missingTargetMotion;
}

inline TrafficResult trafficPreference(const TrafficSample& sample,
                                       SteeringEpoch epoch,
                                       TrafficStage stage,
                                       double speed,
                                       std::optional<SteeringPlaneRequest> normal) noexcept {
    const auto velocity = sample.basis.forward * speed;
    if (!velocity.finite())
        return {SteeringStatus::numericRange, {}};
    return {SteeringStatus::ready,
            TrafficPreference{
                stage,
                {steeringAlgorithms::moveVelocity, SteeringVelocityTarget{velocity}, epoch},
                normal}};
}
} // namespace rgn::steering_detail

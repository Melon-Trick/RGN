// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/neighborhood.h>
#include <rgn/motion/steering.h>
#include <cmath>

namespace rgn::steering_detail {
inline bool validSteeringRevision(SourceRevision value) noexcept {
    return value.identity && value.revision;
}
inline bool validSteeringEpoch(SteeringEpoch expected) noexcept {
    return validSteeringRevision(expected.frame) && std::isfinite(expected.time);
}
inline SteeringStatus validateGuideEpoch(SteeringEpoch observed,
                                         SourceRevision revision,
                                         SteeringEpoch expected,
                                         SourceRevision expectedRevision) noexcept {
    if (!validSteeringEpoch(observed) || !validSteeringEpoch(expected)
        || !validSteeringRevision(revision) || !validSteeringRevision(expectedRevision))
        return SteeringStatus::invalidInput;
    if (observed.frame != expected.frame)
        return SteeringStatus::incompatibleFrame;
    if (observed.time != expected.time || revision != expectedRevision)
        return SteeringStatus::staleTarget;
    return SteeringStatus::ready;
}
inline bool sameSteeringObservation(const MovementObservation& left,
                                    const MovementObservation& right) noexcept {
    return left.body.value == right.body.value && left.source == right.source
           && left.version == right.version && left.time == right.time && left.state == right.state
           && left.owner == right.owner;
}
inline SteeringStatus validateSteeringSnapshot(const NeighborDescription& observed,
                                               SourceRevision population,
                                               SteeringEpoch expected) noexcept {
    if (!validSteeringEpoch(expected) || !validSteeringRevision(population)
        || !validSteeringRevision(observed.revision) || !validSteeringRevision(observed.frame)
        || !std::isfinite(observed.sampledAt))
        return SteeringStatus::invalidInput;
    if (observed.frame != expected.frame)
        return SteeringStatus::incompatibleFrame;
    if (observed.sampledAt != expected.time || population != observed.revision)
        return SteeringStatus::staleTarget;
    return SteeringStatus::ready;
}
} // namespace rgn::steering_detail

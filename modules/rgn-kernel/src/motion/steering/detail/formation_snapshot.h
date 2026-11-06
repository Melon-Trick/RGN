// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/formation.h>
#include <cmath>

namespace rgn::steering_detail {
inline bool validFormationRevision(SourceRevision value) noexcept {
    return value.identity && value.revision;
}
inline bool validFormationEpoch(FormationEpoch expected) noexcept {
    return validFormationRevision(expected.formation)
           && validFormationRevision(expected.steering.frame)
           && std::isfinite(expected.steering.time);
}
inline SteeringStatus validateFormationSnapshot(const NeighborDescription& observed,
                                                SourceRevision formation,
                                                SourceRevision population,
                                                FormationEpoch expected) noexcept {
    if (!validFormationEpoch(expected) || !validFormationRevision(formation)
        || !validFormationRevision(population) || !validFormationRevision(observed.revision)
        || !validFormationRevision(observed.frame) || !std::isfinite(observed.sampledAt))
        return SteeringStatus::invalidInput;
    if (observed.frame != expected.steering.frame)
        return SteeringStatus::incompatibleFrame;
    if (observed.sampledAt != expected.steering.time || population != observed.revision
        || formation != expected.formation)
        return SteeringStatus::staleTarget;
    return SteeringStatus::ready;
}
} // namespace rgn::steering_detail

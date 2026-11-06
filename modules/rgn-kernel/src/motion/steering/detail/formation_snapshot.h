// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/formation.h>
#include "steering_snapshot.h"

namespace rgn::steering_detail {
inline bool validFormationEpoch(FormationEpoch expected) noexcept {
    return validSteeringRevision(expected.formation) && validSteeringEpoch(expected.steering);
}
inline SteeringStatus validateFormationSnapshot(const NeighborDescription& observed,
                                                SourceRevision formation,
                                                SourceRevision population,
                                                FormationEpoch expected) noexcept {
    if (!validSteeringRevision(expected.formation) || !validSteeringRevision(formation))
        return SteeringStatus::invalidInput;
    const auto status = validateSteeringSnapshot(observed, population, expected.steering);
    return status == SteeringStatus::ready && formation != expected.formation
               ? SteeringStatus::staleTarget
               : status;
}
} // namespace rgn::steering_detail

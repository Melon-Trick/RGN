// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/coordination.h>
#include <rgn/navigation/execution.h>

namespace rgn {
// Call-local views of actual pending commands. The caller authenticates each
// command against its authority, report and current world before borrowing it.
// A frame is supplied for a local steering owner; absence means no such contract.
struct CoordinatedStart {
    std::size_t neighborIndex;
    const MovementCommand& command;
    double trackingError;
    std::optional<SourceRevision> steeringFrame;
};
// Physical command preconditions, without owner lookup or host callbacks.
MovementStatus checkCoordinatedStart(const MovementCommand&) noexcept;
// Borrow the commands' real models/candidates and reuse continuous phase
// separation. Does not apply commands, grant authority, or create receipts.
// Commands, models and population remain alive and unchanged through this call.
// The host compares actual observations/world again and applies the exact group
// atomically; static geometry and actuator feasibility remain its obligations.
MovementBodyCheck verifyCoordinatedStarts(const AvoidancePopulation&,
                                          std::span<const CoordinatedStart>,
                                          const CoordinationLimits&,
                                          WorkContext&) noexcept;
}

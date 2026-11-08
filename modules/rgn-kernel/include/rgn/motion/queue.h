// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/neighborhood.h>
#include <rgn/motion/steering.h>

namespace rgn {
struct QueueOrder {
    SourceRevision revision, population;
    // The host publishes unique snapshot indices, head first, under this revision.
    std::span<const std::size_t> frontToBack;
};
struct QueueLink {
    SourceRevision revision, population;
    // The host supplies the size of the full order and its entries at rank
    // and rank - 1. A head never reads predecessorIndex.
    std::size_t count, selfIndex, predecessorIndex;
};
struct QueueObservation {
    const MovementObservation& self;
    std::size_t rank;
    SourceRevision order;
    SteeringEpoch epoch;
    Vec3 forward;
};
struct QueueSettings {
    double minimumGap;          // World length between the projected body envelopes.
    double timeHeadway;         // Host time units, multiplied by the follower's speed.
    double responseTime;        // Positive host time for the gap correction.
    double maximumSpeed;        // World length per host time.
    double brakingDeceleration; // Positive declared braking magnitude in world length/time².
};
struct QueuePreference {
    MovementBody predecessor;
    double gap;
    SteeringDriveRequest drive;
    double terminalSpeedLimit;
};
struct QueueResult {
    SteeringStatus status;
    // The head returns ready without a preference and keeps its own guidance.
    std::optional<QueuePreference> preference;
};

// Read the immediate predecessor under the current order/snapshot. Apply both
// the drive and terminal speed limit with the same observation and population.
// The local axis and longitudinal stop estimate describe a preference, not a
// continuous collision or ordering proof. Use the full population for avoidance.
[[nodiscard]] QueueResult evaluateQueue(const NeighborSource&,
                                        QueueOrder,
                                        const QueueObservation&,
                                        const QueueSettings&,
                                        WorkBudget&) noexcept;
[[nodiscard]] QueueResult evaluateQueueLink(const NeighborSource&,
                                            QueueLink,
                                            const QueueObservation&,
                                            const QueueSettings&,
                                            WorkBudget&) noexcept;
} // namespace rgn

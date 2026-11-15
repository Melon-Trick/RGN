// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/avoidance.h>

namespace rgn {
struct CoordinatedPhase {
    std::size_t neighborIndex;
    const MovementObservation& observation;
    const MovementCandidate& candidate;
    MovementTrajectory& trajectory;
    double trackingError;
};
struct CoordinatedContinuation {
    std::size_t neighborIndex;
    const MovementEngagement& engagement;
    MovementTrajectory& trajectory;
    double trackingError;
};
struct CoordinatedTrace {
    std::size_t neighborIndex;
    MovementObservation observation;
    MovementTrajectory& trajectory;
    double trackingError;
};
struct CoordinationLimits {
    std::size_t maximumMembers, maximumNeighbors, maximumScratchBytes;
    unsigned maximumSubdivision;
};
// Disjoint parts of one proof's work grant. Sweeps include all slab
// comparisons and further bounds calls. Metadata/scratch are separate.
struct CoordinationProofWork {
    std::uint64_t rootBounds{}, neighborhood{}, sweeps{};
};
// Preconditions for a receipt-backed stop description. No trace callback,
// actuation or authority is created. The full continuous proof remains required.
MovementStatus checkCoordinatedStop(const MovementEngagement&,
                                    const MovementState& terminal,
                                    double sampledAt,
                                    double duration) noexcept;
// Ordered by distinct snapshot index. All phases share the snapshot clock
// and one positive phase duration. The host supplies the continuous physical
// paths it will actually apply and verifies static geometry/capabilities.
// Outside this set, the complete snapshot and its displacement envelope still
// apply, including to other bodies following a contingency. Successful
// separation is usable only with the same state, trajectories and clock. The
// host must publish the group without intermediate effects or observation
// and preserve the joint schedule. No authority or receipt is created here.
MovementBodyCheck verifyCoordinatedPhases(const AvoidancePopulation&,
                                          std::span<const CoordinatedPhase>,
                                          const CoordinationLimits&,
                                          WorkContext&) noexcept;
MovementBodyCheck verifyCoordinatedPhases(const AvoidancePopulation&,
                                          std::span<const CoordinatedPhase>,
                                          const CoordinationLimits&,
                                          WorkContext&,
                                          CoordinationProofWork&) noexcept;
// Check a joint replacement at the receipt-backed clock, through a common
// deadline before the nominal phases end. Each physical trace begins at its
// observed state and ends at rest. The host validates forces, contacts and
// any hold and applies exactly these traces atomically under the same revisions.
MovementBodyCheck verifyCoordinatedContinuations(const AvoidancePopulation&,
                                                 std::span<const CoordinatedContinuation>,
                                                 const CoordinationLimits&,
                                                 WorkContext&) noexcept;
// Verify the common remaining interval of host-selected physical traces.
// The host binds each trace to its current receipt and world and verifies its
// actuation, contact and hold obligations. The proof borrows the traces only.
// The sampled departure must be exact and the terminal position/velocity finite.
MovementBodyCheck verifyCoordinatedTraces(const AvoidancePopulation&,
                                          std::span<const CoordinatedTrace>,
                                          const CoordinationLimits&,
                                          WorkContext&) noexcept;
} // namespace rgn

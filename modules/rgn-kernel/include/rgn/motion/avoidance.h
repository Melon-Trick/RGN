// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/neighborhood.h>

namespace rgn {
class MovementEngagement;
struct AvoidancePopulationSettings {
    // Host bounds peer displacement by maximumActorSpeed*t for the whole
    // horizon, including actors outside coverage. Future hulls remain inside
    // the spheres derived from their observed envelopes. No unobserved spawns.
    double horizon, maximumActorSpeed, maximumActorRadius, clearance;
    Vec3 sideAxis;
    double perpendicularTolerance, normalInset, maximumViolation;
};
struct AvoidancePopulationBuild;

// Immutable snapshot and checked bounds. Prepare once, share across agents.
// The source's allocator must outlive the retained source handle.
class AvoidancePopulation {
public:
    static AvoidancePopulationBuild prepare(std::shared_ptr<const NeighborSource>,
                                            const AvoidancePopulationSettings&,
                                            WorkBudget&) noexcept;
    const NeighborSource* source() const noexcept {
        return source_.get();
    }
    const AvoidancePopulationSettings& settings() const noexcept {
        return settings_;
    }

private:
    AvoidancePopulation(std::shared_ptr<const NeighborSource>,
                        const AvoidancePopulationSettings&) noexcept;
    std::shared_ptr<const NeighborSource> source_;
    AvoidancePopulationSettings settings_;
};

struct AvoidancePopulationBuild {
    NeighborStatus status;
    std::optional<AvoidancePopulation> population;
};

// Host promises that this peer stays within trackingError of its engagement
// at the stated clock throughout the dependent phase. It must preserve that
// promise across pauses, interruption requests and unresolved receipts.
struct AvoidanceCommitment {
    std::size_t neighborIndex;
    const MovementEngagement& engagement;
    double trackingError;
};
struct MovementPhasePeer {
    MovementBody body;
    SourceRevision execution;
    std::uint64_t observationVersion, receiptSequence;
    double trackingError;
};
// Host-issued record. The host retains its own registration through physical
// settlement. RGN verifies this borrowed record and carries only revision.
struct MovementPhasePermit {
    SourceRevision revision, population, frame;
    MovementBody body;
    std::uint64_t observationVersion;
    double sampledAt, duration;
    std::span<const MovementPhasePeer> peers;
};

// Synchronous borrow through propose. Index refers to this snapshot's
// NeighborSource::observations(). No population is retained by the execution.
struct AvoidancePhaseInput {
    const AvoidancePopulation& population;
    std::size_t selfIndex;
    // Strictly increasing neighbor indices. Borrowed for this attempt only.
    std::span<const AvoidanceCommitment> commitments{};
    const MovementPhasePermit* permit{};
};
} // namespace rgn

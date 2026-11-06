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

struct AvoidanceTraceLimits {
    SourceRevision frame;
    double trackingError;
    std::size_t maximumNeighbors, maximumScratchBytes;
    unsigned maximumSubdivision;
};
struct AvoidancePhaseSettings {
    SourceRevision frame;
    // Host bound on continuous tracking error at the planned clock.
    double trackingError;
    std::size_t maximumNeighbors;
    unsigned maximumSubdivision;
};

// Separation of an actual host trace, including braking or a bounded hold,
// against a complete snapshot and its conservative displacement bound.
// The self observation and trace start must match exactly. Peers are
// independent even if a reciprocal policy is advertised. No commitment,
// actuation, geometry/contact validation or extension of coverage is implied.
// The caller must validate the host's forces/world and apply only this trace
// under the same observation, clock and population assumptions.
MovementBodyCheck verifyAvoidanceTrace(const AvoidancePopulation&,
                                       std::size_t selfIndex,
                                       const MovementObservation&,
                                       MovementTrajectory&,
                                       const AvoidanceTraceLimits&,
                                       WorkContext&) noexcept;

struct MovementContingencyDescription {
    SourceRevision revision;
    MovementObservation observation;
    std::uint64_t receiptSequence;
    // Offsets from observation.time in the engagement's clock and units.
    double switchOffset, coverage;
};
// Host-supplied alternative after a single clock boundary. Bounds enclose
// the center over a closed interval from switchOffset through coverage,
// including any motion and subsequent hold. The snapshot's speed/body bounds
// and the peer's tracking error apply to both programs. The description and
// behavior are immutable during the borrow. Callbacks use the given work and
// memory, without actuation, reentry or retaining context.
class MovementContingency {
public:
    virtual ~MovementContingency() = default;
    virtual const MovementContingencyDescription& description() const noexcept = 0;
    virtual MovementBoundsResult bounds(double begin, double end, WorkContext&) const = 0;
};
// Immutable finite set of selectable branches, in strictly increasing
// switchOffset order. Every branch uses the same receipt-backed engagement.
// The revision identifies the entire set and differs from branch revisions.
// There is no permission to switch at an unlisted time. All methods are O(1).
class MovementContingencyWindow {
public:
    virtual ~MovementContingencyWindow() = default;
    virtual SourceRevision revision() const noexcept = 0;
    virtual std::size_t size() const noexcept = 0;
    virtual const MovementContingency& branch(std::size_t index) const noexcept = 0;
};
// The host maintains the nominal engagement or its admitted alternative at
// the stated clock, including during interruption or an unresolved receipt.
struct AvoidanceCommitment {
    std::size_t neighborIndex;
    const MovementEngagement& engagement;
    double trackingError;
    const MovementContingency* contingency{};
    const MovementContingencyWindow* window{}; // Mutually exclusive with contingency.
    std::optional<SourceRevision> contingencyRevision() const noexcept {
        if (window)
            return window->revision();
        if (contingency)
            return contingency->description().revision;
        return {};
    }
};
struct MovementPhasePeer {
    MovementBody body;
    SourceRevision execution;
    std::uint64_t observationVersion, receiptSequence;
    double trackingError;
    std::optional<SourceRevision> contingency{};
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

// Terminal velocity capability in the population's frame, at the matched
// self observation. dot(normal, velocity) must equal offset within
// maximumResidual, in the supplied coefficient units. Scaling the normal
// requires scaling both scalar values. Zero residual is literal. The host
// still checks actual locomotion, contacts and the whole body sweep.
struct AvoidanceVelocityPlane {
    Vec3 normal;
    double offset, maximumResidual;
};

// Synchronous borrow during phase preparation. Index refers to this snapshot's
// NeighborSource::observations(). No population is retained by the execution.
struct AvoidancePhaseInput {
    const AvoidancePopulation& population;
    std::size_t selfIndex;
    // Strictly increasing neighbor indices. Borrowed for this attempt only.
    std::span<const AvoidanceCommitment> commitments{};
    const MovementPhasePermit* permit{};
    // The sphere derived from this self observation's envelope contains the
    // body relative to its reference point throughout every proposed phase,
    // including rotated or changing shapes. Required for oriented movement.
    bool selfHullCoversPhase{};
    std::optional<AvoidanceVelocityPlane> velocityPlane{};
};
} // namespace rgn

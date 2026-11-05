// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "orca.h"
#include <rgn/motion/neighborhood.h>

namespace rgn::avoidance_detail {
struct OrcaPopulationSettings {
    SourceRevision reciprocalPolicy;
    double horizon;
    // Host bounds all actors (including outside coverage) over the horizon.
    // Future hulls fit the sphere around the moving observed reference, with
    // radius derived from the initial envelope. No unobserved spawns.
    double maximumActorSpeed, maximumActorRadius, clearance;
    Vec3 sideAxis;
    double perpendicularTolerance, normalInset, maximumViolation;
};
struct OrcaProposalRequest {
    SourceRevision population, frame;
    double sampledAt;
    // Index belongs to this immutable population and identifies a member of
    // its reciprocal policy with a known optimization velocity.
    std::size_t selfIndex;
    Vec3 preferred;
    double maximumSpeed;
};
enum class OrcaPopulationStatus {
    ready,
    invalidInput,
    invalidSettings,
    invalidSource,
    stale,
    incompatibleFrame,
    incompatiblePolicy,
    actorBounds,
    missingCoverage,
    neighborLimit,
    workLimit,
    notSeparated,
    numericRange,
    noCandidate
};
struct OrcaProposalStatistics {
    std::uint64_t work{};
    NeighborQueryStatistics query{};
    std::size_t requiredNeighbors{}, constraints{};
};
struct OrcaProposal {
    OrcaPopulationStatus status;
    std::optional<Vec3> velocity;
    OrcaProposalStatistics statistics;
};
struct OrcaPopulationBuild;

// One immutable view over an existing shared index. Ready proposals are
// instantaneous linear velocities in the snapshot frame. Matching members
// must adopt compatible proposals together; other actors may move arbitrarily
// within the stated speed bound. Host geometry and motion still need admission.
class OrcaPopulation {
public:
    static OrcaPopulationBuild prepare(std::shared_ptr<const NeighborSource>,
                                       const OrcaPopulationSettings&,
                                       WorkBudget&) noexcept;
    // Scratch must not overlap source storage or other active requests. Contents
    // are unspecified after this call. Only the returned proposal is published.
    OrcaProposal propose(const OrcaProposalRequest&,
                         std::span<std::size_t> neighbors,
                         std::span<VelocityPlane> planes,
                         WorkBudget&) const noexcept;

private:
    OrcaPopulation(std::shared_ptr<const NeighborSource>, const OrcaPopulationSettings&) noexcept;
    std::shared_ptr<const NeighborSource> source_;
    OrcaPopulationSettings settings_;
};

struct OrcaPopulationBuild {
    OrcaPopulationStatus status;
    std::optional<OrcaPopulation> population;
};
} // namespace rgn::avoidance_detail

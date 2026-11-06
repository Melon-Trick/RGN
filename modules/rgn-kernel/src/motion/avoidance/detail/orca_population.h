// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "orca.h"
#include <rgn/motion/coordination.h>

namespace rgn::avoidance_detail {
struct OrcaProposalRequest {
    SourceRevision population, frame;
    double sampledAt;
    // Index belongs to this immutable population and identifies a member of
    // its reciprocal policy with a known optimization velocity.
    std::size_t selfIndex;
    Vec3 preferred;
    double maximumSpeed;
    std::optional<SourceRevision> reciprocalPolicy;
};
enum class OrcaPopulationStatus {
    ready,
    invalidInput,
    invalidSource,
    stale,
    incompatibleFrame,
    incompatiblePolicy,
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
struct OrcaConstraints {
    OrcaPopulationStatus status;
    double maximumSpeed, allowance;
    OrcaProposalStatistics statistics;
};
struct OrcaPhaseCheck {
    SourceRevision population, frame;
    std::size_t selfIndex;
    // Host bound on continuous position tracking error at the same time.
    double trackingError;
    unsigned maximumSubdivision;
};
MovementStatus matchAvoidanceObservation(const AvoidancePhaseInput&,
                                         SourceRevision frame,
                                         const MovementObservation&) noexcept;
MovementStatus
validateAvoidanceCommitments(const AvoidancePhaseInput&, double duration, WorkBudget&) noexcept;
OrcaConstraints
constrainOrca(const AvoidancePopulation&,
              const OrcaProposalRequest&,
              std::span<std::size_t> neighbors,
              std::span<VelocityPlane> planes,
              WorkBudget&,
              std::span<const AvoidanceCommitment> verifiedCommitments = {}) noexcept;
OrcaProposal projectOrca(const OrcaConstraints&,
                         std::span<const VelocityPlane>,
                         Vec3 preferred,
                         WorkBudget&,
                         const std::optional<AvoidanceVelocityPlane>& = {},
                         const std::optional<VelocityReach>& = {}) noexcept;
MovementBodyCheck verifyAvoidancePhase(const AvoidancePopulation&,
                                       const OrcaPhaseCheck&,
                                       const MovementObservation&,
                                       const MovementCandidate&,
                                       MovementTrajectory&,
                                       std::span<std::size_t> neighbors,
                                       WorkContext&,
                                       std::span<const AvoidanceCommitment> commitments = {});
} // namespace rgn::avoidance_detail

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement.h>
#include <memory>
#include <span>

namespace rgn {
struct MovementEndpointQuery {
    std::uint64_t value;
};
struct MovementSequenceRequest {
    MovementState initial, terminal;
    MovementBody body;
};
struct MovementEndpointContext {
    const MovementSequenceRequest& sequence;
    MovementState initial;
    std::size_t phase;
    double elapsed, duration;
};
struct MovementEndpointResult {
    MovementStatus status;
    MovementRefusal refusal;
    std::optional<MovementState> state;
};
// Host geometry/contact/capability information, not trajectory generation.
// Query IDs and returned hostState/support identities live under revision.
// Borrowed, owner-thread, non-reentrant. Cooperate with cumulative credits and
// scratch; retain neither context nor references and do not mutate inputs/world.
class MovementEndpointQueries {
public:
    virtual ~MovementEndpointQueries() = default;
    virtual SourceRevision revision() const noexcept = 0;
    virtual MovementEndpointResult
    resolve(MovementEndpointQuery, const MovementEndpointContext&, WorkContext&) = 0;
};
struct MovementPhase {
    // Shared model from a declaratively configured profile; no new model per
    // candidate. Advanced host MovementModel extensions use the same contract.
    std::shared_ptr<const MovementModel> model;
    std::optional<MovementEndpointQuery> target; // explicit nullopt = overall goal
    double duration;
    // Known data endpoint avoids manufacturing a host query for an already
    // described transition. Select at most one of target/endpoint; selecting
    // neither uses the overall goal. Body/model validation remains required.
    std::optional<MovementState> endpoint;
};
struct PreparedMovementPhase {
    std::shared_ptr<const MovementModel> model;
    MovementCandidate candidate;
    double begin, end; // local cumulative time, no implicit clock conversion
};
struct MovementSequenceLimits {
    constexpr MovementSequenceLimits(std::size_t phases,
                                     std::size_t scratch,
                                     std::size_t retained) noexcept
        : maximumPhases(phases), maximumScratchBytes(scratch), maximumRetainedBytes(retained) {}
    std::size_t maximumPhases, maximumScratchBytes, maximumRetainedBytes;
};
struct MovementSequenceStatistics {
    std::uint64_t work{};
    std::size_t preparedPhases{}, peakScratchBytes{}, residentBytes{}, peakRetainedBytes{},
        controlBytes{};
};
// Immutable PREPARED candidates/provenance, not an execution authority or a
// certificate after world/model/query changes. Revalidate for command admission.
// Full junction states are identical, including velocity/support/hostState;
// declared endpoint impulses are still explicit effects, not smoothed away.
// Holds model references and candidates only, never world/query/IO/workspace.
// Upstream and referenced host program data outlive the result and its copies.
class MovementSequence {
public:
    virtual ~MovementSequence() = default;
    virtual std::span<const PreparedMovementPhase> phases() const noexcept = 0;
    virtual const MovementSequenceRequest& request() const noexcept = 0;
    virtual SourceRevision revision() const noexcept = 0;
    virtual SourceRevision sourceRevision() const noexcept = 0;
    virtual std::optional<SourceRevision> queryRevision() const noexcept = 0;
    virtual double duration() const noexcept = 0;
    // Correctly rounded exact sum of the prepared phases' binary64 costs.
    // duration()/phase timing keep their separate chronological contract.
    virtual double cost() const noexcept = 0;
};
struct MovementSequencePreparation {
    MovementStatus status;
    MovementRefusal refusal;
    std::unique_ptr<MovementSequence> sequence;
    MovementSequenceStatistics statistics;
};
// Inputs are borrowed, immutable through prepare; no builder allocation. Checks
// bound EACH preparation inside the total scratch quota. Retained quotas include
// vector growth, not model control blocks already owned by the profile. Fixed
// sequence control is reported separately. No fallback, retries or actuation.
// Empty phases are valid only for exactly equal full initial/terminal states.
class MovementSequenceBuilder {
public:
    MovementSequenceBuilder& phases(std::span<const MovementPhase>) noexcept;
    MovementSequenceBuilder& checks(MovementChecks) noexcept;
    MovementSequenceBuilder& limits(MovementSequenceLimits) noexcept;
    MovementSequencePreparation prepare(MovementSequenceRequest,
                                        MovementWorld&,
                                        MovementEndpointQueries*,
                                        SourceRevision,
                                        WorkBudget&,
                                        std::pmr::memory_resource&) const;

private:
    std::span<const MovementPhase> phases_;
    bool phasesSelected_{};
    std::optional<MovementChecks> checks_;
    std::optional<MovementSequenceLimits> limits_;
    mutable bool busy_{};
    mutable MovementStatus fault_{MovementStatus::ready};
};
} // namespace rgn

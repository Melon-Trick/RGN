// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/execution.h>
#include <rgn/motion/steering.h>
#include <rgn/motion/avoidance.h>

namespace rgn {
struct PathAvoidanceSettings {
    SourceRevision frame;
    // Bound on continuous tracking at the planned clock, supplied by the host.
    double trackingError;
    std::size_t maximumNeighbors;
    unsigned maximumSubdivision;
};
// No defaults. Cost cap is absolute, per prepared phase, not a route/search cost.
// Look-ahead starts at the current guide endpoint; zero does not advance it.
struct PathFollowingSettings {
    std::string strategy;
    double lookAheadDistance, maximumPhaseCost;
    std::size_t maximumLookAheadPhases, maximumModels, maximumFixedJunctions, maximumCandidates,
        maximumKeyBytes, maximumScratchBytes;
    std::optional<PathAvoidanceSettings> avoidance;
};
bool validPathFollowingSettings(const PathFollowingSettings&) noexcept;
MovementStatus validatePathFollowingWeights(std::span<const double>, WorkBudget&) noexcept;
struct PathFollowingPermissions {
    SourceRevision revision, input;
    std::span<const std::shared_ptr<const MovementModel>> models;
    std::span<const std::size_t> fixedJunctions; // strictly increasing, [1,P)
};
enum class PathFacingTarget {
    translation,
    independent
};
struct PathSteeringAxes {
    std::string_view radial, tangential, facing; // empty radial/tangential disables that axis
    std::optional<Vec3> tangentNormal, facingNormal, reversalAxis;
    PathFacingTarget facingTarget{PathFacingTarget::translation};
};
struct PathSteeringTargetObservation {
    Vec3 position;
    std::optional<SteeringTargetMotion> motion{};
};
struct PathSteeringObservation {
    MovementBody body;
    SourceRevision source;
    std::uint64_t version;
    SteeringFacingObservation facing;
    Vec3 target;
    std::optional<SteeringTargetMotion> targetMotion;
    std::optional<SteeringDisplacementPrediction> displacementPrediction{};
    // Required for independent facing. Like the translation target, a static
    // point belongs to the snapshot's frame and time. Motion carries its own
    // observation epoch and bounds the use of earlier sampled positions.
    std::optional<PathSteeringTargetObservation> facingTarget{};
};
struct PathSteeringObservationResult {
    MovementStatus status;
    std::optional<PathSteeringObservation> observation;
};
// Synchronous coherent target/cap observation and optional body forecast for
// the observed body and version. Return data by value. Charge forecast/model
// queries to the same work/scratch supplied for preparation.
class SteeringFollowingWorld : public SteeringMovementWorld {
public:
    virtual PathSteeringObservationResult observeSteering(const MovementObservation&,
                                                          WorkContext&) = 0;
};
struct PathFollowingStatistics {
    std::uint64_t work{};
    std::size_t scannedPhases{}, attempts{}, peakBytes{};
    std::optional<double> selectedWeight;
};
struct PathFollowingEvaluation {
    MovementPhaseTarget target;
    std::optional<Vec3> targetPoint, preference;
    PathFollowingStatistics statistics;
};
// Immutable/shareable configuration, no agent history. Evaluation is planning,
// never actuation; the existing owner re-prepares before command admission.
// Diagnostic values describe this call only, not effects or future validity.
class PathFollowingPolicy : public MovementPhasePolicy {
public:
    virtual SourceRevision permissionsRevision() const noexcept = 0;
    virtual PathFollowingEvaluation evaluate(const MovementPhaseContext&, WorkContext&) const = 0;
    MovementPhaseTarget target(const MovementPhaseContext& c, WorkContext& w) const final {
        return evaluate(c, w).target;
    }
};
struct PathFollowingBuildStatistics {
    std::uint64_t work{};
    std::size_t residentBytes{}, peakBytes{}, quotaControlBytes{};
};
struct PathFollowingBuild {
    MovementStatus status;
    std::shared_ptr<const PathFollowingPolicy> policy;
    PathFollowingBuildStatistics statistics;
};
// Setup inputs are borrowed only through build. Output copies key/weights/fences,
// shares authorized models and the steering registry, and borrows world/PMR.
// World/PMR and referenced host programs outlive all policy strong/weak handles.
// maximumBytes includes new payload/control allocations and construction scratch;
// quota owner control is reported separately. External registry/models excluded.
// Candidate weights are explicit, nonempty, strictly decreasing in [0,1]:
// 1 = steering preference, 0 = guide velocity. No implicit extra candidate.
// First physically feasible current+next pair wins; finite search is incomplete.
// Serialized owner-thread, cooperative/non-reentrant calls, no IO or retries.
class PathFollowingBuilder {
public:
    PathFollowingBuilder& steering(std::shared_ptr<const SteeringRegistry>,
                                   SteeringSettings) noexcept;
    PathFollowingBuilder& settings(const PathFollowingSettings&) noexcept;
    PathFollowingBuilder& permissions(PathFollowingPermissions) noexcept;
    PathFollowingBuilder& weights(std::span<const double>) noexcept;
    PathFollowingBuilder& checks(MovementChecks) noexcept;
    // A single guided composition, with the same model/fence permissions.
    // Linear strategy, look-ahead, weights and avoidance are unset in this
    // mode. Axes are copied at build and the typed world is borrowed.
    PathFollowingBuilder& oriented(SteeringFollowingWorld&, PathSteeringAxes) noexcept;
    PathFollowingBuild build(const MovementSequence&,
                             MovementWorld&,
                             SourceRevision policy,
                             std::size_t maximumBytes,
                             WorkBudget&,
                             std::pmr::memory_resource&) const;

private:
    std::shared_ptr<const SteeringRegistry> steering_;
    const PathFollowingSettings* settings_{};
    std::optional<PathFollowingPermissions> permissions_;
    std::span<const double> weights_;
    std::optional<MovementChecks> checks_;
    std::optional<SteeringSettings> steeringSettings_;
    SteeringFollowingWorld* orientedWorld_{};
    PathSteeringAxes axes_{};
    mutable bool busy_{}, fault_{};
};
}

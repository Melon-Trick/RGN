// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/execution.h>
#include <rgn/motion/steering.h>
#include <rgn/motion/steering_program.h>
#include <rgn/motion/avoidance.h>

namespace rgn {
using PathAvoidanceSettings = AvoidancePhaseSettings;
// World length, time and length/time². The fixed look-ahead distance becomes
// the cap, and the original steering limits still bound physical preparation.
struct AdaptiveFollowingSettings {
    double minimumLookAheadDistance, lookAheadTime, maximumLateralAcceleration;
};
// No defaults. Cost cap is absolute, per prepared phase, not a route/search cost.
// Look-ahead starts at the current guide endpoint; zero does not advance it.
struct PathFollowingSettings {
    std::string strategy;
    double lookAheadDistance, maximumPhaseCost;
    std::size_t maximumLookAheadPhases, maximumModels, maximumFixedJunctions, maximumCandidates,
        maximumKeyBytes, maximumScratchBytes;
    std::optional<PathAvoidanceSettings> avoidance;
    // Zero disables guide recovery. Shares maximumPhaseCost with following.
    std::size_t maximumRecoveryPhases{};
    std::optional<AdaptiveFollowingSettings> adaptive{};
};
bool validPathFollowingSettings(const PathFollowingSettings&) noexcept;
bool validPathFollowingSettings(const PathFollowingSettings&, bool usesProgram) noexcept;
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
    // An explicit frame pins the world identity and revision for these axes.
    std::optional<SourceRevision> frame{};
};
using PathSteeringTargetObservation = SteeringTargetObservation;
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
struct PathSteeringRecipeQuery {
    const MovementObservation& observed;
    SteeringEpoch epoch;
    Vec3 guidePoint;
    double duration;
    std::size_t phase, branch;
};
struct PathSteeringRecipeObservation {
    SteeringRecipeBinding binding;
    MovementBody body;
    SourceRevision source;
    std::uint64_t version;
    SteeringEpoch epoch;
};
// Serialized synchronous reads in the guide's world coordinates. The returned
// binding must own the selected recipe and all borrowed input records. Use the
// supplied work and scratch. No physical effect or retained query.
class PathSteeringProgramSource {
public:
    virtual ~PathSteeringProgramSource() = default;
    virtual SourceRevision frame() const noexcept = 0;
    virtual PathSteeringRecipeObservation
    acquire(const PathSteeringRecipeQuery&, const SteeringRecipe&, WorkContext&) = 0;
};
struct PathFollowingStatistics {
    std::uint64_t work{};
    std::size_t scannedPhases{}, attempts{}, peakBytes{};
    std::optional<double> selectedWeight;
    std::optional<std::size_t> selectedBranch;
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
    // Replaces the fixed linear strategy. Shares the immutable program;
    // guide look-ahead supplies the selected linear recipe's target.
    PathFollowingBuilder& program(const SteeringProgram&) noexcept;
    // Optional source for selected translation recipes requiring host inputs.
    // Retained with the policy. Its frame is pinned at admission.
    PathFollowingBuilder& programSource(std::shared_ptr<PathSteeringProgramSource>) noexcept;
    PathFollowingBuilder& permissions(PathFollowingPermissions) noexcept;
    PathFollowingBuilder& weights(std::span<const double>) noexcept;
    PathFollowingBuilder& checks(MovementChecks) noexcept;
    // Standalone oriented composition or independent facing alongside
    // adaptive translation. Axes are copied and the typed world is borrowed.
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
    std::optional<SteeringProgram> program_;
    std::shared_ptr<PathSteeringProgramSource> programSource_;
    std::optional<PathFollowingPermissions> permissions_;
    std::span<const double> weights_;
    std::optional<MovementChecks> checks_;
    std::optional<SteeringSettings> steeringSettings_;
    SteeringFollowingWorld* orientedWorld_{};
    PathSteeringAxes axes_{};
    mutable bool busy_{}, fault_{};
};
}

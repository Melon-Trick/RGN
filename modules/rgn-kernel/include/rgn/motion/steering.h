// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement.h>
#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <variant>

namespace rgn {
namespace steeringAlgorithms {
inline constexpr std::string_view stop = "rgn.stop", seek = "rgn.seek", arrive = "rgn.arrive";
inline constexpr std::string_view flee = "rgn.flee", matchVelocity = "rgn.match-velocity",
                                  pursue = "rgn.pursue", evade = "rgn.evade";
inline constexpr std::string_view intercept = "rgn.intercept";
inline constexpr std::string_view leadTarget = "rgn.lead-target";
inline constexpr std::string_view rendezvous = "rgn.rendezvous";
inline constexpr std::string_view spring = "rgn.spring", elasticFollow = "rgn.elastic-follow";
inline constexpr std::string_view maintainRange = "rgn.maintain-range",
                                  maintainBand = "rgn.maintain-band";
inline constexpr std::string_view strafe = "rgn.strafe", faceTarget = "rgn.face-target";
inline constexpr std::string_view orbit = "rgn.orbit";
inline constexpr std::string_view ellipticOrbit = "rgn.elliptic-orbit";
inline constexpr std::string_view faceVelocity = "rgn.face-velocity";
inline constexpr std::string_view lookAhead = "rgn.look-ahead";
inline constexpr std::string_view matchAttitude = "rgn.match-attitude";
inline constexpr std::string_view alignOrientation = "rgn.align-orientation";
inline constexpr std::string_view matchAngularVelocity = "rgn.match-angular-velocity";
inline constexpr std::string_view maintainPlane = "rgn.maintain-plane";
inline constexpr std::string_view moveDirection = "rgn.move-direction",
                                  moveVelocity = "rgn.move-velocity";
inline constexpr std::string_view accelerate = "rgn.accelerate",
                                  matchAcceleration = "rgn.match-acceleration";
inline constexpr std::string_view brake = "rgn.brake";
inline constexpr std::string_view coast = "rgn.coast";
}
struct FleeSettings {
    double safeDistance;
};
struct SteeringPredictionSettings {
    // Bounds both target extrapolation and an explicit body forecast.
    double maximumPredictionTime;
    // Required by accelerated lead, in world length per host time squared.
    std::optional<double> maximumTargetAcceleration{};
};
// Host length/time units; ordered nonnegative distances, strictly positive time.
// Range uses preferredDistance; band corrects only outside [minimum, maximum].
// A soft preference, not a hard separation or collision constraint.
// responseTime must exceed half the evaluation interval. The underlying linear
// model assumes a constant-velocity target and unsaturated, fixed-axis velocity
// ramps. This condition does not certify stability of arbitrary host motion.
struct SteeringRangeSettings {
    double minimumDistance, preferredDistance, maximumDistance, responseTime;
};
struct SteeringTangentialSettings {
    double speed; // Signed relative speed in host length/time.
};
struct SteeringFacingSettings {
    double responseTime, maximumAngularSpeed, maximumAngularAcceleration;
};
struct SteeringPlaneSettings {
    // Positive host time. For a static plane and unsaturated linear velocity
    // ramps, responseTime must exceed half the evaluation interval.
    double responseTime;
};
struct SteeringSpringSettings {
    // Gains per host time squared and per host time, respectively.
    double stiffness, damping, maximumInterval;
    // Host length. Required by elasticFollow; spring tracks the target point.
    std::optional<double> preferredDistance{};
};
// Motion service: isotropic translation, in the observed world's length/time units.
// No defaults: zero speed/acceleration/quotas retain their literal meaning.
// maximumSpeed bounds the blended cruise preference. Acceleration regulation
// from an overspeed observation can leave the result above that cruise speed.
struct SteeringSettings {
    double maximumSpeed, maximumAcceleration, arrivalRadius, slowingRadius;
    std::size_t maximumTerms, maximumScratchBytes;
    std::optional<FleeSettings> flee;
    std::optional<SteeringPredictionSettings> prediction;
    std::optional<SteeringRangeSettings> range;
    std::optional<SteeringTangentialSettings> tangential{};
    std::optional<SteeringFacingSettings> facing{};
    std::optional<SteeringPlaneSettings> plane{};
    // Positive host time, greater than half the evaluation interval and
    // strictly greater than the optional rendezvous anticipation.
    std::optional<double> rendezvousResponseTime{};
    std::optional<SteeringSpringSettings> spring{};
};
bool validSteeringSettings(const SteeringSettings&) noexcept;
struct SteeringEpoch {
    SourceRevision frame;
    double time;
    friend bool operator==(const SteeringEpoch&, const SteeringEpoch&) = default;
};
// Linear radius schedule in the world's length/time units. Both radii must be
// positive and inside the profile range. From endTime onward the final radius
// is held. The interval is expressed in begin.frame; samples before begin fail.
struct SteeringRadiusProgram {
    SteeringEpoch begin;
    double endTime;
    double initialRadius, finalRadius;
};
// The first axis direction is projected onto the orbital plane in world axes.
// Both semiaxes use world length and must be positive and inside the profile range.
struct SteeringEllipse {
    Vec3 firstAxis;
    double firstRadius, secondRadius;
};
enum class SteeringTargetTimeModel {
    linear,
    instantaneous
};
// Target position in the term is sampledAt, in this versioned coordinate frame.
// validUntil bounds HOST permission to use this observation at the current time,
// not a proof of constant velocity or prediction accuracy. Units match observed.
// Instantaneous samples require equal timestamps and cannot be extrapolated by
// the built-in prediction strategies.
struct SteeringTargetMotion {
    Vec3 velocity;
    SourceRevision frame, observation;
    double sampledAt, validUntil;
    SteeringTargetTimeModel timeModel{SteeringTargetTimeModel::linear};
};
struct SteeringTarget {
    Vec3 position;
    const SteeringTargetMotion* motion{};
};
struct SteeringTargetObservation {
    Vec3 position;
    std::optional<SteeringTargetMotion> motion{};

    [[nodiscard]] SteeringTarget view() const& noexcept {
        return {position, motion ? &*motion : nullptr};
    }
    SteeringTarget view() const&& = delete;
};
// Constant acceleration from target.motion->sampledAt through modelUntil.
// Acceleration uses world axes. Anticipation is relative to the current epoch.
struct SteeringLeadPrediction {
    Vec3 acceleration;
    double anticipation, modelUntil;
};
// Vectors are expressed in the epoch's world frame. Angular velocity uses
// radians per host time unit. The local basis is forward, left, up.
struct SteeringFrameObservation {
    Vec3 origin, forward, upHint, linearVelocity, angularVelocity;
    SteeringEpoch epoch;
    SourceRevision revision;
};
struct SteeringFacingObservation {
    Vec3 forward, angularVelocity; // Direction and world-space radians/time.
    SteeringEpoch epoch;
    // Required for full attitude matching. Together with forward, this
    // defines the same direct basis as SteeringFrameObservation.
    std::optional<Vec3> upHint{};
};
// Forecast of the observed body's displacement over a positive relative
// horizon, in world length/time units. Epoch identifies the forecast's
// starting observation, not the endpoint. This is a preference input,
// independent of the whole-body check of the movement actually prepared.
struct SteeringDisplacementPrediction {
    Vec3 displacement;
    double horizon;
    SteeringEpoch epoch;
};
struct SteeringAngularVelocityTarget {
    Vec3 velocity; // World axes, radians per host time unit.
    SteeringEpoch epoch;
};
struct SteeringFacingRequest {
    std::string_view strategy;
    const SteeringFacingObservation* observed{};
    // With a plane, align projected headings. Otherwise aim in space.
    // The optional reversal axis disambiguates a spatial half-turn.
    std::optional<Vec3> planeNormal{}, reversalAxis{};
    std::optional<SteeringTarget> target{};
    const SteeringDisplacementPrediction* prediction{};
    const SteeringFacingObservation* attitudeTarget{};
    // Independent rate only. Mutually exclusive with the other angular targets.
    const SteeringAngularVelocityTarget* angularVelocityTarget{};
};
// Static plane over one evaluation. World origin/normal use the body's exact
// epoch. The signed distance is in world length units after normalizing normal.
struct SteeringPlaneTarget {
    Vec3 origin, normal;
    double signedDistance;
    SteeringEpoch epoch;
};
struct SteeringPlaneRequest {
    std::string_view strategy;
    SteeringPlaneTarget target;
};
// World-space normal at the body's exact epoch. The signed speed along its
// unit direction uses world length/time, including literal zero.
struct SteeringNormalVelocityTarget {
    Vec3 normal;
    double signedSpeed;
    SteeringEpoch epoch;
};
struct SteeringDirectionTarget {
    Vec3 direction;
    double speed;
};
struct SteeringVelocityTarget {
    Vec3 velocity;
};
struct SteeringDirectedAccelerationTarget {
    Vec3 direction;
    double magnitude; // Nonnegative world length/time squared.
};
struct SteeringAccelerationTarget {
    Vec3 acceleration; // World length/time squared.
};
struct SteeringBrakeTarget {
    double deceleration; // Nonnegative world length/time squared.
};
struct SteeringCoastTarget {};
using SteeringDriveTarget = std::variant<SteeringDirectionTarget,
                                         SteeringVelocityTarget,
                                         SteeringDirectedAccelerationTarget,
                                         SteeringAccelerationTarget,
                                         SteeringBrakeTarget,
                                         SteeringCoastTarget>;
// The host expresses the vector in the body's world frame and supplies a fresh
// epoch for each evaluation. Scalar magnitudes are nonnegative.
struct SteeringDriveRequest {
    std::string_view strategy;
    SteeringDriveTarget target;
    SteeringEpoch epoch;
};
struct SteeringComposition {
    SteeringTarget target;
    std::optional<std::string_view> radial{}, tangential{};
    std::optional<Vec3> tangentNormal{};
    std::optional<SteeringFacingRequest> facing{};
    // A linear strategy supplies the base world velocity instead of radial.
    std::optional<std::string_view> linear{};
    // Replaces the normal component of the translation preference. Alone it
    // retains the observed tangent before common speed/acceleration regulation.
    std::optional<SteeringPlaneRequest> normal{};
    // A direct setpoint supplies the base velocity in place of linear/radial.
    std::optional<SteeringDriveRequest> drive{};
    // Optional terminal translation speed bound in world units. Must accompany
    // a translation axis. Zero is literal; the profile may tighten the bound.
    std::optional<double> terminalSpeedLimit{};
    // Direct normal component in place of the plane correction.
    std::optional<SteeringNormalVelocityTarget> normalVelocity{};
    // A world-space plane normal for a linear strategy. Orbit uses the plane
    // through target, range.preferredDistance (>0), the signed tangential speed
    // (positive along normal cross inward), and the two profile response times.
    std::optional<Vec3> linearPlaneNormal{};
    // Orbit overrides range.preferredDistance with this optional schedule.
    std::optional<SteeringRadiusProgram> radiusProgram{};
    std::optional<SteeringEllipse> ellipse{};
    // An alternative center for either orbital strategy. When supplied,
    // target is left empty and the plane normal and ellipse direction are
    // local (forward, left, up). Borrowed for this evaluation only.
    const SteeringFrameObservation* orbitFrame{};
    // Rendezvous without a lead matches the moving point at the current epoch.
    std::optional<SteeringLeadPrediction> lead{};
};
enum class SteeringSupportCondition {
    any,
    present,
    absent
};
struct SteeringCondition {
    SteeringSupportCondition support{};
    // Inclusive speed threshold, independent of the selected strategy's limits.
    std::optional<double> maximumSpeed{};
    // Inclusive world-space distance to the caller's decision reference.
    std::optional<double> maximumTargetDistance{};
};
struct SteeringGuardTarget {
    Vec3 position;
    SteeringEpoch epoch;
};
// The reference must be current in the same frame and at the same instant
// as the body. No prediction or coordinate conversion is performed here.
struct SteeringGuardObservation {
    std::optional<SteeringGuardTarget> target{};
    std::optional<SteeringEpoch> expected{};
};
enum class SteeringGuardKind {
    predicate,
    all,
    any,
    negate
};
struct SteeringGuardNode {
    SteeringGuardKind kind;
    // Absolute indices in the borrowed forest, in preorder. A root is its
    // own parent. end is exclusive. Children occupy consecutive subtrees.
    std::size_t parent, end;
    SteeringCondition predicate{}; // Only supplied by a predicate leaf.
};
struct SteeringGuardProgram {
    std::span<const SteeringGuardNode> nodes;
    std::size_t maximumNodes, maximumDepth; // A root has depth one.
};
struct SteeringSelection {
    std::span<const SteeringCondition> conditions;
    // One composition per condition, followed by the explicit fallback.
    std::span<const SteeringComposition> choices;
    std::size_t maximumConditions;
    std::optional<SteeringGuardProgram> guards{};
    std::optional<SteeringGuardTarget> guardTarget{};

    [[nodiscard]] bool hasFallback() const noexcept {
        return !choices.empty()
               && (guards ? conditions.empty() : conditions.size() == choices.size() - 1);
    }
};
struct SteeringTerm {
    std::string_view strategy;
    Vec3 target;
    double weight;
    // Immutable borrow for this evaluate/steer call only; never retained. When
    // present, target is position AT sampledAt, not position at evaluation time.
    const SteeringTargetMotion* motion{};
};
struct SteeringInput {
    const MovementState& observed;
    Vec3 target;
    const SteeringTargetMotion* motion{};
    std::optional<SteeringEpoch> epoch;
    // Evaluation/ramp duration from evaluate, NOT observation age/validity.
    double interval{};
    // Normalized by the registry for a composition callback.
    std::optional<Vec3> planeNormal{}, reversalAxis{};
    const SteeringFacingObservation* facing{};
    const SteeringDisplacementPrediction* displacementPrediction{};
    const SteeringFacingObservation* attitudeTarget{};
    const SteeringPlaneTarget* plane{}; // Normalized, borrowed during the callback.
    const SteeringDriveTarget* drive{}; // Borrowed during the callback.
    const SteeringAngularVelocityTarget* angularVelocityTarget{};
    // Normalized by the registry and scoped to the linear composition axis.
    std::optional<Vec3> linearPlaneNormal{};
    const SteeringRadiusProgram* radiusProgram{}; // Borrowed during the callback.
    const SteeringEllipse* ellipse{};             // Borrowed during the callback.
    const SteeringFrameObservation* orbitFrame{}; // Validated by the registry.
    const SteeringLeadPrediction* lead{};         // Borrowed during the callback.
};
enum class SteeringStatus {
    ready,
    invalidInput,
    invalidSettings,
    unknownStrategy,
    termLimit,
    workLimit,
    memoryLimit,
    allocationFailure,
    callbackFailure,
    numericRange,
    missingTargetMotion,
    staleTarget,
    incompatibleFrame,
    incompatibleInterval, // The strategy's response time is too short for this interval.
    undefinedDirection,
    missingPlane,
    missingFacingObservation,
    staleFacing,
    incompatibleAxis,
    missingDisplacementPrediction,
    staleDisplacementPrediction,
    predictionHorizonExceeded,
    missingRegionCandidate,
    missingFormationTarget,
    missingFieldSample,
    noInterception,
    trailSampleLimit,
    discontinuousTrail,
    insufficientTrail
};
struct SteeringInterception {
    Vec3 position;
    double duration; // From the evaluation epoch, in host time units.
};
struct SteeringPredictedMotion {
    Vec3 position, velocity;
    double anticipation;
};
struct SteeringLeadResult {
    SteeringStatus status;
    std::optional<SteeringPredictedMotion> prediction;
};
// Propagate the target from its observation to epoch + anticipation.
// The profile horizon bounds the whole propagation from the sample.
[[nodiscard]] SteeringLeadResult predictSteeringLead(SteeringTarget,
                                                     SteeringEpoch,
                                                     const SteeringLeadPrediction&,
                                                     const SteeringPredictionSettings&,
                                                     WorkBudget&) noexcept;
struct SteeringInterceptionResult {
    SteeringStatus status;
    std::optional<SteeringInterception> interception;
};
// Earliest meeting in the isotropic speed envelope with a stationary or
// constant-velocity target. Physical preparation remains a separate step.
[[nodiscard]] SteeringInterceptionResult predictSteeringInterception(Vec3 observer,
                                                                     SteeringTarget,
                                                                     std::optional<SteeringEpoch>,
                                                                     double maximumSpeed,
                                                                     double horizon,
                                                                     WorkBudget&) noexcept;
struct SteeringOffsetResult {
    SteeringStatus status;
    std::optional<SteeringTargetObservation> target;
};
// Resolve a point attached to the observed frame, at the exact expected
// epoch. This gives instantaneous kinematics and does not predict the frame.
[[nodiscard]] SteeringOffsetResult resolveSteeringOffset(const SteeringFrameObservation&,
                                                         Vec3 localOffset,
                                                         SteeringEpoch expected,
                                                         WorkBudget&) noexcept;
struct SteeringTrailSample {
    Vec3 position;
    double time;
};
struct SteeringTrailObservation {
    // One immutable window in frame, strictly ordered from oldest to newest.
    // Begin a new window after a discontinuity such as a teleport.
    std::span<const SteeringTrailSample> samples;
    SourceRevision frame, revision;
    double advanceSpeed; // Observed arclength rate at the newest sample, length/time.
};
struct SteeringTrailSettings {
    double distanceBehind, maximumAge, maximumSegmentLength; // Length, time, length.
    std::size_t maximumSamples;
};
struct SteeringTrailResult {
    SteeringStatus status;
    std::optional<SteeringTargetObservation> target;
};
// Resolve a point behind the newest sample along the observed polyline. The
// newest time must match expected. At a vertex use the tangent toward newer
// samples; zero advance speed makes the result stationary. The instantaneous
// result owns its kinematics and retains no reference to the window.
[[nodiscard]] SteeringTrailResult resolveSteeringTrail(const SteeringTrailObservation&,
                                                       SteeringEpoch expected,
                                                       const SteeringTrailSettings&,
                                                       WorkBudget&) noexcept;
// The host evaluated relation at position in this exact epoch. Outside,
// candidates are the host's acceptable goal points in the same frame, not
// certificates of traversability. Inside, the candidate span is unused.
struct SteeringRegionObservation {
    Vec3 position;
    PointRelation relation;
    std::span<const Vec3> candidates;
    SteeringEpoch epoch;
    SourceRevision revision;
};
struct SteeringRegionResult {
    SteeringStatus status;
    std::optional<SteeringTargetObservation> target;
};
// Select the observed position if inside, otherwise the nearest listed point
// by computed distance, then lexicographic world coordinates. The result
// owns an instantaneous target and borrows nothing from the region.
[[nodiscard]] SteeringRegionResult resolveSteeringRegion(const SteeringRegionObservation&,
                                                         Vec3 observedPosition,
                                                         SteeringEpoch expected,
                                                         WorkBudget&) noexcept;
// The host chooses the seed and owns progress. Keep a proposal's nextOffset
// only when its movement has been settled as intended. Failure returns the
// input offset without refunding work. Identical seed/offset replay the draws.
struct SteeringExplorationSample {
    std::uint64_t seed, offset;
};
struct SteeringWanderSettings {
    double speed, maximumTurn; // World length/time and radians per proposal.
};
struct SteeringWanderResult {
    SteeringStatus status;
    std::optional<SteeringDirectionTarget> target;
    std::uint64_t nextOffset;
};
// With a plane normal, project the previous heading onto that plane. A
// heading without a direction in the requested space cannot start a turn.
[[nodiscard]] SteeringWanderResult proposeSteeringWander(Vec3 previousHeading,
                                                         std::optional<Vec3> planeNormal,
                                                         SteeringWanderSettings,
                                                         SteeringExplorationSample,
                                                         WorkBudget&) noexcept;
struct SteeringDestinationSet {
    std::span<const Vec3> points;
    SteeringEpoch epoch;
    SourceRevision revision;
};
struct SteeringRandomPoint {
    std::size_t index;
    SteeringTargetObservation observation;
};
struct SteeringRandomPointResult {
    SteeringStatus status;
    std::optional<SteeringRandomPoint> target;
    std::uint64_t nextOffset;
};
// Sample an index uniformly from the current host list, with one work credit
// per draw. The result is a destination proposal, independent of reachability.
[[nodiscard]] SteeringRandomPointResult selectSteeringRandomPoint(const SteeringDestinationSet&,
                                                                  SteeringEpoch expected,
                                                                  SteeringExplorationSample,
                                                                  WorkBudget&) noexcept;
struct SteeringLocalPose {
    Vec3 offset, forward, upHint; // All three vectors in the reference's local basis.
};
struct SteeringPoseTarget {
    SteeringTargetObservation translation;
    SteeringFacingObservation attitude;
};
struct SteeringPoseResult {
    SteeringStatus status;
    std::optional<SteeringPoseTarget> target;
};
// Resolve translation and attitude together, without extrapolation. Compose
// with a zero-distance radial term and the matchAttitude angular strategy.
[[nodiscard]] SteeringPoseResult resolveSteeringPose(const SteeringFrameObservation&,
                                                     const SteeringLocalPose&,
                                                     SteeringEpoch expected,
                                                     WorkBudget&) noexcept;
// Radial returns a world-space velocity (including target drift), tangential
// a relative increment, normal a velocity projected onto its plane normal,
// and angular a world-space preference in radians/time.
// Drive returns a base world-space velocity from a typed setpoint. Linear and
// radial strategies also work in the weighted translation path.
enum class SteeringAxis {
    linear,
    radial,
    tangential,
    angular,
    normal,
    drive
};
struct SteeringVelocity {
    SteeringStatus status;
    std::optional<Vec3> velocity;
    // A successful drive callback may select passive translation instead.
    bool passiveTranslation{};
};
// Synchronous preference, NOT actuation or a trajectory. No retained input,
// world effects or reentrancy. Extensions use the supplied cumulative credits
// and scratch, and own/bound their captured configuration separately.
// Captured configuration is immutable; successful output is reproducible for
// the same inputs/settings. Agent history cannot live in a shared closure.
using SteeringFunction =
    std::function<SteeringVelocity(const SteeringInput&, const SteeringSettings&, WorkContext&)>;
// Optional per-strategy preconditions, including for zero-weight terms. Same
// immutable inputs, quota/credit/reentrancy rules as the calculation callback.
using SteeringValidation =
    std::function<SteeringStatus(const SteeringInput&, const SteeringSettings&, WorkContext&)>;
struct SteeringEvaluation {
    SteeringStatus status;
    std::optional<Vec3> velocity;
    MovementStatistics statistics{};
    // Populated by NavigationBuilder; absent for direct registry evaluations.
    // A configuration revision is NOT a world/body validity certificate.
    std::optional<SourceRevision> configuration;
    // Evaluation context, not a certificate of environment/target validity later.
    std::optional<SteeringEpoch> epoch;
    std::optional<Vec3> angularVelocity{};
    bool passiveTranslation{};
    // Effective requested bound. The regulated preference can still exceed it
    // when the observation starts in overspeed. Admission checks the endpoint.
    std::optional<double> terminalSpeedLimit{};
    // Set by a configured conditional program, including a selected refusal.
    std::optional<std::size_t> branch{};
};
struct SteeringBranchSelection {
    SteeringStatus status;
    std::optional<std::size_t> branch;
};
// Select the first matching condition, or conditions.size() for the fallback.
// All conditions are validated and charged even after the first match.
[[nodiscard]] SteeringBranchSelection
selectSteeringBranch(std::span<const SteeringCondition>,
                     std::size_t maximumConditions,
                     const MovementState&,
                     WorkBudget&,
                     const SteeringGuardObservation& = {}) noexcept;
// The forest contains one root per conditional branch, in the same order.
// All nodes are validated before evaluating the first branch.
[[nodiscard]] SteeringBranchSelection
selectSteeringBranch(SteeringGuardProgram,
                     std::size_t conditionCount,
                     std::size_t maximumConditions,
                     const MovementState&,
                     WorkBudget&,
                     const SteeringGuardObservation& = {}) noexcept;
[[nodiscard]] SteeringBranchSelection
selectSteeringBranch(const SteeringSelection&,
                     const MovementState&,
                     WorkBudget&,
                     std::optional<SteeringEpoch> = {}) noexcept;
struct SteeringSelectionEvaluation {
    SteeringEvaluation evaluation;
    // Remains available if the selected composition refuses.
    std::optional<std::size_t> branch;
};
// Host-owned setup registry/closures, outside per-evaluation quotas. No global
// state or agent history. Serialized owner-thread calls, no replacement of keys.
// Inputs immutable through evaluate. Returned values retain no registry/PMR/
// observation references; callback-local scratch cannot escape.
// Static points are already in the observed frame, at evaluation time. Any
// supplied motion requires an epoch and matching nonzero frame/observation IDs;
// sampledAt <= epoch.time <= validUntil. No transform, refresh or clock tracking
// occurs here. Host owns coherent inputs and their lifetime throughout the call.
class SteeringRegistry {
public:
    SteeringRegistry();
    SteeringRegistry(const SteeringRegistry&) = delete;
    SteeringRegistry& operator=(const SteeringRegistry&) = delete;
    bool add(std::string,
             SteeringFunction,
             SteeringValidation = {},
             SteeringAxis = SteeringAxis::linear);
    bool contains(std::string_view key) const noexcept {
        return functions_.find(key) != functions_.end();
    }
    bool contains(std::string_view key, SteeringAxis) const noexcept;
    SteeringEvaluation evaluate(std::span<const SteeringTerm>,
                                const MovementState&,
                                double interval,
                                const SteeringSettings&,
                                WorkBudget&,
                                std::pmr::memory_resource&,
                                std::optional<SteeringEpoch> = {}) const noexcept;
    SteeringEvaluation compose(const SteeringComposition&,
                               const MovementState&,
                               double interval,
                               const SteeringSettings&,
                               WorkBudget&,
                               std::pmr::memory_resource&,
                               std::optional<SteeringEpoch> = {}) const noexcept;
    SteeringSelectionEvaluation compose(const SteeringSelection&,
                                        const MovementState&,
                                        double interval,
                                        const SteeringSettings&,
                                        WorkBudget&,
                                        std::pmr::memory_resource&,
                                        std::optional<SteeringEpoch> = {}) const noexcept;

private:
    friend class SteeringRecipeBuilder;
    struct Strategy {
        SteeringFunction calculate;
        SteeringValidation validate;
        SteeringAxis axis;
        bool alwaysPassive{};

        SteeringStatus roleStatus(SteeringAxis requested, bool correctsTranslation) const noexcept;
    };
    SteeringStatus roleStatus(std::string_view key,
                              SteeringAxis requested,
                              bool correctsTranslation) const noexcept;
    SteeringEvaluation evaluateImpl(std::span<const SteeringTerm>,
                                    const SteeringComposition*,
                                    const MovementState&,
                                    double,
                                    const SteeringSettings&,
                                    WorkBudget&,
                                    std::pmr::memory_resource&,
                                    std::optional<SteeringEpoch>) const noexcept;
    std::map<std::string, Strategy, std::less<>> functions_;
    mutable bool busy_{}, fault_{};
};
} // namespace rgn

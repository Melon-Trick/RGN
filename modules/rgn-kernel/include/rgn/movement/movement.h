// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/world/geometry.h>
#include <rgn/support/source_revision.h>
#include <rgn/support/work_context.h>
#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>

namespace rgn {
struct MovementSupport {
    std::uint64_t value{};
    friend bool operator==(MovementSupport, MovementSupport) = default;
};
struct MovementBody {
    std::uint64_t value{};
};
// Positions/velocities use the source's declared navigation frame and units.
// hostState identifies extra host state (orientation/posture/resources, etc.)
// under the source revision. Its owner guarantees semantic identity/lifetime;
// this is not a property bag or an object allocated by the kernel per node.
struct MovementState {
    Vec3 position, velocity;
    std::optional<MovementSupport> support;
    std::uint64_t hostState{};
    friend bool operator==(const MovementState&, const MovementState&) = default;
};
// Source covers environment/body definition; version covers observed body state.
// Clock units/frame match the candidate. Owner is the exclusive control writer,
// not ownership of the host physics engine or proof of reciprocal cooperation.
// Versions are never reused while live.
struct MovementObservation {
    MovementBody body;
    SourceRevision source;
    std::uint64_t version;
    double time;
    MovementState state;
    std::optional<SourceRevision> owner;
};
struct MovementRequest {
    MovementState initial, terminal;
    MovementBody body;
    double duration;
};
enum class MovementStatus {
    ready,
    refused,
    unsupported,
    invalidInput,
    invalidSettings,
    stale,
    workLimit,
    memoryLimit,
    allocationFailure,
    callbackFailure,
    numericRange,
    missingData,
    phaseLimit
};
enum class MovementRefusal {
    none,
    duration,
    range,
    velocity,
    acceleration,
    launch,
    landing,
    support,
    collision,
    capability,
    coverage,
    endpoint
};
enum class MovementContact {
    continuousSupport,
    endpointSupport,
    takeoffAndLanding
};
// Plain program data, no per-action virtual object/heap allocation. extension
// is model-owned program data/seed identity under model/source revisions. Any
// referenced extension storage remains explicitly owned/bounded by the host.
struct MovementProgram {
    Vec3 initialVelocityChange, terminalVelocityChange;
    double cost{};
    int priority{};
    MovementContact contact;
    std::uint64_t extension{};
};
struct MovementPrediction {
    MovementStatus status;
    MovementRefusal refusal;
    MovementProgram program;
};
// Optional exact translation reference, not a fit to sampled points.
// Controls are offsets from request.initial.position in phase-local time.
// The model attests that sample/sampleInWorld/bounds interpret this same cubic;
// pose/contact programs may remain separate. No retained or borrowed storage.
struct MovementCubicReference {
    std::array<Vec3, 4> controls;
};
class MovementModel;
// Finite model/duration generation choices, independent of Ground/Volume or
// search. Horizon does not replace physical model/body validation. Builders
// copy choices/durations; configured models stay immutable while used.
struct MovementChoice {
    std::shared_ptr<const MovementModel> model;
    double maximumDistance;
    std::span<const double> durations;
};
class MovementWorld;
struct MovementChecks;
struct MovementPreparation;
class MovementCandidate {
public:
    MovementCandidate(const MovementCandidate&) = default;
    MovementCandidate& operator=(const MovementCandidate&) = default;
    const MovementRequest& request() const noexcept {
        return request_;
    }
    const MovementProgram& program() const noexcept {
        return program_;
    }
    SourceRevision sourceRevision() const noexcept {
        return source_;
    }
    SourceRevision modelRevision() const noexcept {
        return model_;
    }

private:
    friend MovementPreparation prepareMovement(const MovementModel&,
                                               const MovementRequest&,
                                               MovementWorld&,
                                               MovementChecks,
                                               WorkBudget&,
                                               std::pmr::memory_resource&);
    MovementCandidate(MovementRequest request,
                      SourceRevision source,
                      SourceRevision model,
                      MovementProgram program)
        : request_(request), source_(source), model_(model), program_(program) {}
    MovementRequest request_;
    SourceRevision source_, model_;
    MovementProgram program_;
};
struct MovementSampleContact {
    std::optional<MovementSupport> support;
};
struct MovementSample {
    Vec3 position, velocity, acceleration;
    std::uint64_t hostState{};
    // Disengaged means the model makes no contact prediction at this instant.
    std::optional<MovementSampleContact> contact{};
};
struct MovementSampleResult {
    MovementStatus status;
    MovementSample sample;
};
struct MovementPoseSample {
    MovementStatus status;
    std::uint64_t hostState;
};
struct MovementBoundsResult {
    MovementStatus status;
    std::optional<Aabb> bounds;
};
// Configured model is immutable during preparation/use. Metadata is O(1).
// Callbacks are synchronous, cooperate with context credits/scratch, and never
// apply movement or mutate published state. sample/bounds interpret only this
// model's program. Bounds enclose the reference position over the WHOLE supplied
// interval, not just endpoints; the host adds its body's full extent/pose.
// Successful prediction cost/priority and sampled motion are reproducible for
// the same request, program and coherent revisions. Quotas may refuse an attempt,
// not silently select a different successful motion/cost for the same identity.
// Direct callback calls require a finite, positive-duration request and a
// candidate produced by this model under the still-valid revisions. Preparation
// checks these boundaries; later execution must revalidate its own authority.
class MovementModel {
public:
    virtual ~MovementModel() = default;
    virtual SourceRevision revision() const noexcept = 0;
    // O(1) pure capability query for this model's coherent candidate. Unknown
    // models cannot be certified as cubic by a finite set of samples.
    virtual std::optional<MovementCubicReference>
    cubicReference(const MovementCandidate&) const noexcept {
        return std::nullopt;
    }
    // Every program from this model uses no active translation or velocity
    // impulses. A command target must implement those semantics or decline.
    virtual bool passiveTranslation() const noexcept {
        return false;
    }
    // Constant-time constraint on the command interval in phase-local time.
    // Models with a discrete actuator can refuse unsupported steps before
    // publication. Begin, transition and interrupt never advance phase time.
    virtual bool supportsAdvance(double, double) const noexcept {
        return true;
    }
    // Pure O(1) opt-in for replacing the unexecuted suffix under the SAME
    // authority. Both candidates belong to this coherent model. The target
    // still validates the transaction and can decline before effects. Unknown
    // hidden events, pose programs or discrete actuators must return false.
    virtual bool
    permitsRetarget(const MovementCandidate&, double, const MovementCandidate&) const noexcept {
        return false;
    }
    virtual MovementPrediction
    predict(const MovementRequest&, Vec3 gravity, WorkContext&) const = 0;
    virtual MovementSampleResult
    sample(const MovementCandidate&, double elapsed, WorkContext&) const = 0;
    // World-dependent programs may use the same coherent physical view that
    // certifies the trajectory. Existing self-contained programs use sample().
    virtual MovementSampleResult sampleInWorld(const MovementCandidate& candidate,
                                               double elapsed,
                                               MovementWorld&,
                                               WorkContext& context) const {
        return sample(candidate, elapsed, context);
    }
    virtual MovementBoundsResult
    bounds(const MovementCandidate&, double begin, double end, WorkContext&) const = 0;
};
class MovementTrajectory {
public:
    virtual ~MovementTrajectory() = default;
    virtual double duration() const noexcept = 0;
    virtual MovementSampleResult sample(double elapsed) = 0;
    virtual MovementBoundsResult bounds(double begin, double end) = 0;
};
enum class MovementCoverage {
    endpoints,
    wholeMovement
};
struct MovementBodyCheck {
    MovementStatus status;
    MovementRefusal refusal;
    MovementCoverage coverage;
    SourceRevision source;
};
// Borrowed coherent physical view. Metadata/gravity are constant-time and use
// the same navigation frame. validate checks body/pose, contacts, capability to
// realize velocity changes and the entire trajectory. It may call trajectory
// sample/bounds synchronously; it must not retain the trajectory/context or
// recurse into preparation. The host keeps actual command application/physics.
class MovementWorld {
public:
    virtual ~MovementWorld() = default;
    virtual SourceRevision revision() const noexcept = 0;
    virtual Vec3 gravity() const noexcept = 0;
    // Constant-time capability of the captured world, callable before sampling.
    virtual bool samplesPose() const noexcept {
        return false;
    }
    // Pure replay of an opaque pose program under this world's revision.
    // The host must reproduce both endpoint identities and the same interior
    // pose for the same model, body, request and time. Charge work to context.
    virtual MovementPoseSample
    samplePose(SourceRevision, const MovementRequest&, double, WorkContext&) {
        return {MovementStatus::unsupported, {}};
    }
    virtual MovementBodyCheck
    validate(const MovementCandidate&, MovementTrajectory&, WorkContext&) = 0;
};
struct MovementChecks {
    MovementChecks(std::size_t scratchBytes, double positionError, double velocityError) noexcept
        : maximumBytes(scratchBytes), positionTolerance(positionError),
          velocityTolerance(velocityError) {}
    std::size_t maximumBytes;
    double positionTolerance, velocityTolerance;
};
struct MovementStatistics {
    std::uint64_t work{};
    std::size_t peakBytes{};
};
struct MovementSampling {
    MovementStatus status;
    MovementSample sample;
    MovementStatistics statistics;
};
// Bounded sampling of an already prepared program, NOT a new body validation.
// Refuses stale model/source, ignored budget/allocation failures, exceptions and
// non-finite samples. Scratch is attempt-local and cannot escape. Same source/
// model/data lifetime contract as prepareMovement, with no IO or actuation.
MovementSampling sampleMovement(const MovementModel&,
                                const MovementCandidate&,
                                double elapsed,
                                MovementWorld&,
                                std::size_t scratchBytes,
                                WorkBudget&,
                                std::pmr::memory_resource&);
struct MovementPreparation {
    MovementStatus status;
    MovementRefusal refusal;
    std::optional<MovementCandidate> candidate;
    MovementStatistics statistics;
};
// Prepares/validates only; a candidate is never evidence of actual execution.
// Budget/resource live through this call. Model/world and any referenced host
// program data must survive subsequent candidate use. Scratch must not escape.
// Upstream deallocation is nonthrowing; no IO, implicit retry or budget renewal.
MovementPreparation prepareMovement(const MovementModel&,
                                    const MovementRequest&,
                                    MovementWorld&,
                                    MovementChecks,
                                    WorkBudget&,
                                    std::pmr::memory_resource&);
} // namespace rgn

#pragma once

#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>

#include <cmath>
#include <concepts>
#include <cstddef>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <variant>

#include "step_preparation.h"

namespace rgn::test_lab::physics_detail {

// Attempt-owned ledger, deliberately independent of storage lifetime. Each API
// attempt (capture/restart/step), including a refused or throwing one, consumes
// one operation before backend work. No reset/refund; serialize shared borrowers.
// This quota counts operations, not solver iterations, modelSteps or CPU time.
class PhysicsBranchWork final {
public:
    explicit PhysicsBranchWork(std::size_t maximum) : maximum_(maximum) {}
    ~PhysicsBranchWork() = default;
    PhysicsBranchWork(const PhysicsBranchWork&) = delete;
    PhysicsBranchWork& operator=(const PhysicsBranchWork&) = delete;
    PhysicsBranchWork(PhysicsBranchWork&&) = delete;
    PhysicsBranchWork& operator=(PhysicsBranchWork&&) = delete;
    [[nodiscard]] bool admit() noexcept {
        if (used_ >= maximum_)
            return false;
        ++used_;
        return true;
    }
    [[nodiscard]] std::size_t used() const noexcept {
        return used_;
    }

private:
    const std::size_t maximum_;
    std::size_t used_{};
};

enum class PhysicsBranchFailure {
    none,
    workLimit,
    storageLimit,
    invalidSource,
    unsupportedSource,
    staleObservation,
    insufficientOutput,
    sourceIsWorker,
    invalidClock,
    alreadyCaptured,
    unavailableSnapshot,
    bodyCreation,
    restoreFailed,
    requiresRestart,
    poisoned
};
enum class PhysicsBranchPhase {
    empty,
    captured,
    ready,
    requiresRestart,
    poisoned
};

struct PhysicsBranchStep {
    // failure describes branch admission; an invoked physics result retains its
    // own typed failure/consumed interval, even when branch admission succeeded.
    PhysicsBranchFailure failure;
    std::optional<PhysicsStepResult> physics;
    float simulationTime;
};

// Private synchronous context contract for World lifecycle and step orchestration.
// The context alone owns backend bodies, retained inputs, jobs and observations.
// Its serialized owner permits no reentry/mutation during a call. prepare builds
// an unpublished context; applyStep consumes a command from this same operation
// exactly once and reports the real observation, including completed failures.
// No backend body/reference escapes; error storage belongs to the context.
// Resource allocation/locking/destruction remain explicit backend/factory costs.
template <class Context>
concept PhysicsContext = requires(Context& context,
                                  const Context& observed,
                                  const Terrain& terrain,
                                  const Scenario& scenario,
                                  const PhysicsActuationObservation& actuator,
                                  const PreparedPhysicsStep& command,
                                  Vec3 value,
                                  float time) {
    { context.initialized } -> std::same_as<bool&>;
    { context.state } -> std::same_as<PhysicsState&>;
    { context.error } -> std::same_as<std::string&>;
    { context.prepare(terrain, scenario, value) } -> std::same_as<bool>;
    { observed.actuationObservation() } -> std::same_as<std::optional<PhysicsActuationObservation>>;
    { observed.prepareStep(actuator, value, time, time) } -> std::same_as<PhysicsStepPreparation>;
    { context.applyStep(command) } -> std::same_as<PhysicsStepResult>;
};

// Composition supplies one new independent context after public validation.
// A refused/throwing prepare cannot replace the live owner; diagnostic transfer
// occurs only on a typed false return. The old context is destroyed after swap.
// No creation on invalid input, no retry, body transfer or physical time consumed.
// O(1) orchestration time/stack apart from validation, factory, backend preparation
// and old-context destruction; these costs/allocations are not hidden in this bound.
template <PhysicsContext Context, class Factory>
    requires requires(const Factory& factory) {
        { factory() } -> std::same_as<std::unique_ptr<Context>>;
    }
[[nodiscard]] bool initializePhysicsContext(std::unique_ptr<Context>& current,
                                            const Terrain& terrain,
                                            const Scenario& scenario,
                                            Vec3 start,
                                            const Factory& create) {
    if (!terrain.valid() || !scenario.valid() || !start.finite()) {
        current->error = "invalid physics-world inputs";
        return false;
    }
    // Factory returns an owned nonnull context or throws; it never aliases current.
    auto candidate = create();
    if (!candidate->prepare(terrain, scenario, start)) {
        current->error = std::move(candidate->error);
        return false;
    }
    current.swap(candidate);
    return true;
}

// One validated source observation, preparation and immediate application under
// the same serialized call. Rejection retains the prior observation and consumes
// zero time. Completed backend failure still consumes its interval; never retry,
// restore or infer a contact certificate from a successful numerical admission.
// O(1) local orchestration/storage excluding the three backend operations and
// diagnostics string allocation; no context allocation, retained command or I/O.
template <PhysicsContext Context>
[[nodiscard]] PhysicsStepResult
stepPhysicsContext(Context& context, Vec3 desiredVelocity, float simulationTime, float deltaTime) {
    const auto reject = [&](PhysicsStepFailure failure, const char* message) {
        context.error = message;
        return PhysicsStepResult{PhysicsStepPhase::rejected, failure, context.state, 0, 0};
    };
    if (!context.initialized || !desiredVelocity.finite() || !std::isfinite(simulationTime)
        || !std::isfinite(deltaTime) || deltaTime <= 0.0F)
        return reject(PhysicsStepFailure::invalidRequest, "invalid physics step");
    const auto observed = context.actuationObservation();
    if (!observed)
        return reject(PhysicsStepFailure::unavailableBody,
                      "cannot observe the agent velocity servo");
    const auto preparation =
        context.prepareStep(*observed, desiredVelocity, simulationTime, deltaTime);
    if (const auto* refusal = std::get_if<PhysicsStepRefusal>(&preparation))
        return reject(refusal->cause, refusal->message);
    return context.applyStep(std::get<PreparedPhysicsStep>(preparation));
}
// Consumer-sized replay contract: independent state/capture formats stay in the
// backend. A successful admission returns an actual physics receipt; failures
// and exceptions never trigger a retry. All borrows are synchronous.
template <class Branch>
concept PhysicsBranchReplay = requires(Branch& branch, Vec3 desired, float interval) {
    { branch.restart() } -> std::same_as<PhysicsBranchFailure>;
    { branch.step(desired, interval) } -> std::same_as<PhysicsBranchStep>;
};
struct PhysicsBranchReplayResult {
    std::size_t written;
    PhysicsBranchFailure failure;
    bool succeeded;
};
// Common orchestration, not a physics algorithm. For N controls, O(N) time plus
// backend restart/steps, O(1) auxiliary storage and N caller-owned output slots.
// No own allocation/publication. Stop at the first failure and retain every
// returned receipt, including a completed failed update; no work/time refund.
template <PhysicsBranchReplay Branch>
[[nodiscard]] PhysicsBranchReplayResult replayPhysicsBranch(Branch& branch,
                                                            std::span<const Vec3> controls,
                                                            float interval,
                                                            std::span<PhysicsStepResult> output) {
    if (output.size() < controls.size())
        return {0, PhysicsBranchFailure::insufficientOutput, false};
    const auto restart = branch.restart();
    if (restart != PhysicsBranchFailure::none)
        return {0, restart, false};
    std::size_t written{};
    for (const auto control : controls) {
        const auto value = branch.step(control, interval);
        if (value.failure != PhysicsBranchFailure::none)
            return {written, value.failure, false};
        // Nonempty on successful branch admission is part of the producer contract.
        const auto& physics = value.physics.value();
        output[written++] = physics;
        if (!physics.succeeded())
            return {written, PhysicsBranchFailure::none, false};
    }
    return {written, PhysicsBranchFailure::none, true};
}
} // namespace rgn::test_lab::physics_detail

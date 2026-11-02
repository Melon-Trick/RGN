#pragma once

#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>

#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>

#include "step_preparation.h"

namespace rgn::test_lab::physics_detail {
struct PhysicsSourceIdentity;
// Owned identity/version facts, not a backend borrow or application grant.
// Retaining the token prevents address-reuse aliasing after source destruction.
struct PhysicsSourceStamp {
    std::shared_ptr<const PhysicsSourceIdentity> identity;
    std::uint64_t revision{};
};

// Attempt-owned ledger, deliberately independent of storage lifetime. Each API
// attempt (owner setup/application,worker preparation/capture/source validation/restart/step),
// including refusal/throw, consumes one operation before backend work. No reset/refund; serialize
// shared borrowers. This quota counts operations, not solver iterations, modelSteps or CPU time.
class PhysicsBranchWork final {
public:
    explicit PhysicsBranchWork(std::size_t maximum) : maximum_(maximum), ceiling_(maximum) {}
    ~PhysicsBranchWork() = default;
    PhysicsBranchWork(const PhysicsBranchWork&) = delete;
    PhysicsBranchWork& operator=(const PhysicsBranchWork&) = delete;
    PhysicsBranchWork(PhysicsBranchWork&&) = delete;
    PhysicsBranchWork& operator=(PhysicsBranchWork&&) = delete;
    [[nodiscard]] bool admit() noexcept {
        if (used_ >= maximum_ || used_ >= ceiling_)
            return false;
        ++used_;
        return true;
    }
    [[nodiscard]] std::size_t used() const noexcept {
        return used_;
    }
    [[nodiscard]] std::size_t remaining() const noexcept {
        return ceiling_ - used_;
    }
    // Synchronous, serialized LIFO allowance, not new credits or an execution
    // permission. Keep up to reserved unspent operations unavailable to this
    // callback and every borrower of THIS ledger. Nested scopes can only reduce
    // the current allowance. Restore the outer ceiling on return/throw; used
    // work is never restored/refunded. Callers explicitly choose what may spend
    // the withheld allowance afterwards; no navigation retry is implied.
    // O(1) own time/stack per scope/admission; no allocation, callback retention
    // or source borrow. Callback/backend/reclamation costs remain separate.
    template <class Operation>
    decltype(auto) withReserved(std::size_t reserved, Operation&& operation) {
        const Allowance allowance{*this, reserved};
        return std::invoke(std::forward<Operation>(operation));
    }

private:
    class Allowance final {
    public:
        Allowance(PhysicsBranchWork& owner, std::size_t reserved)
            : owner_(owner), previous_(owner.ceiling_) {
            const auto available = owner.remaining();
            owner.ceiling_ = owner.used_ + (available > reserved ? available - reserved : 0);
        }
        ~Allowance() {
            owner_.ceiling_ = previous_;
        }
        Allowance(const Allowance&) = delete;
        Allowance& operator=(const Allowance&) = delete;
        Allowance(Allowance&&) = delete;
        Allowance& operator=(Allowance&&) = delete;

    private:
        PhysicsBranchWork& owner_;
        const std::size_t previous_;
    };
    const std::size_t maximum_;
    std::size_t used_{};
    std::size_t ceiling_;
};

enum class PhysicsBranchFailure {
    none,
    workLimit,
    storageLimit,
    invalidSource,
    unsupportedSource,
    staleObservation,
    staleSource,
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

// Preserve the original branch cause and any actual physics failure receipt.
// Construction/rollout refusal never grants retry, publication or work refund.
class PhysicsRolloutError final : public std::runtime_error {
public:
    PhysicsRolloutError(PhysicsBranchFailure failure, std::optional<PhysicsStepResult> actual)
        : std::runtime_error("physical driver rollout refused"), cause(failure), receipt(actual) {}
    PhysicsBranchFailure cause;
    std::optional<PhysicsStepResult> receipt;
};

// Optional linear-servo capability of a closed source: identity body orientation,
// translation-only DOFs and no angular/engine state. Gravity is the captured
// backend value, not a reread of configuration. No live-source freshness grant.
struct PhysicsLinearBranchSource {
    PhysicsState observation;
    Vec3 gravity;
    float simulationTime;
    // Optional owned actuation facts from this exact capture. Legacy/scripted
    // sources can omit them explicitly; absence grants no inverse capability.
    std::optional<PhysicsActuationObservation> actuator{std::nullopt};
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

// Serialized scene-application contract, independent of body count/actuator.
// The host admits a prepared command bound to this unchanged scene first. All
// commands stage before ONE backend advance; completion observes that same
// advance and returns owned facts, including backend errors. No owner/borrow
// escapes. Exceptions propagate unchanged: no retry, rollback, clock or quota
// renewal is invented, and an invoked backend can already have physical effects.
// Staging never advances the solver; completion never stages or advances again.
template <class Backend, class Command>
concept PhysicsSceneStepBackend = requires(Backend& backend, const Command& command) {
    { command.interval } -> std::same_as<const float&>;
    { backend.invalidate() } -> std::same_as<void>;
    { backend.stage(command) } -> std::same_as<void>;
    { backend.update(command.interval) } -> std::copy_constructible;
    backend.complete(backend.update(command.interval), command.interval);
    requires(!std::is_reference_v<decltype(backend.complete(backend.update(command.interval),
                                                            command.interval))>);
    requires(!std::is_void_v<decltype(backend.complete(backend.update(command.interval),
                                                       command.interval))>);
};
// O(1) own sequencing time and fixed stack storage, no allocation, body copy
// or retained state. Command staging over B bodies, solver work/contact jobs,
// observation, diagnostics, locks, callbacks and reclamation are backend costs.
// This extracts ownership/order, not an asymptotic or measured CPU improvement.
template <class Backend, class Command>
    requires PhysicsSceneStepBackend<Backend, Command>
auto applyPhysicsSceneStep(Backend& backend, const Command& command) {
    backend.invalidate();
    backend.stage(command);
    const auto updated = backend.update(command.interval);
    return backend.complete(updated, command.interval);
}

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
// Common orchestration, not a physics algorithm. For N controls, O(N) local
// time/O(1) auxiliary storage, excluding backend, input/output callbacks and
// their allocation/diagnostic/reclamation costs. The span overload needs N
// caller-owned slots; a held-control receiver may retain only its last receipt.
// No own allocation/publication. Stop at the first failure and retain every
// returned receipt, including a completed failed update; no work/time refund.
// Synchronous indexed input/output adapters permit both stored sequences and
// held controls without an extra O(N) array. controlAt precedes each step;
// receive follows its actual receipt, including failed physics. Exceptions
// propagate after their actual effects; neither adapter may reenter the branch.
template <PhysicsBranchReplay Branch, class ControlAt, class Receive>
[[nodiscard]] PhysicsBranchReplayResult replayPhysicsBranch(Branch& branch,
                                                            std::size_t count,
                                                            float interval,
                                                            const ControlAt& controlAt,
                                                            const Receive& receive) {
    const auto restart = branch.restart();
    if (restart != PhysicsBranchFailure::none)
        return {0, restart, false};
    std::size_t written{};
    for (std::size_t i = 0; i < count; ++i) {
        const auto control = controlAt(i);
        const auto value = branch.step(control, interval);
        if (value.failure != PhysicsBranchFailure::none)
            return {written, value.failure, false};
        // Nonempty on successful branch admission is part of the producer contract.
        const auto& physics = value.physics.value();
        receive(written, physics);
        ++written;
        if (!physics.succeeded())
            return {written, PhysicsBranchFailure::none, false};
    }
    return {written, PhysicsBranchFailure::none, true};
}
template <PhysicsBranchReplay Branch>
[[nodiscard]] PhysicsBranchReplayResult replayPhysicsBranch(Branch& branch,
                                                            std::span<const Vec3> controls,
                                                            float interval,
                                                            std::span<PhysicsStepResult> output) {
    if (output.size() < controls.size())
        return {0, PhysicsBranchFailure::insufficientOutput, false};
    return replayPhysicsBranch(
        branch,
        controls.size(),
        interval,
        [&](std::size_t i) { return controls[i]; },
        [&](std::size_t i, const PhysicsStepResult& receipt) { output[i] = receipt; });
}
} // namespace rgn::test_lab::physics_detail

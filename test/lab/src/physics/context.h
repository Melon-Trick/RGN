#pragma once

#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>

#include <cmath>
#include <concepts>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>

#include "step_preparation.h"

namespace rgn::test_lab::physics_detail {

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
} // namespace rgn::test_lab::physics_detail

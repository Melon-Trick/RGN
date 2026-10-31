#pragma once

#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>

#include <array>
#include <cstddef>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>

#include "../../src/physics/context.h"
#include "world_inputs_contract.h"

namespace rgn::test_lab::test::context_contract {
using namespace physics_detail;
enum class Outcome {
    ready,
    refuseInitialization,
    throwInitialization,
    unavailable,
    refusePreparation,
    throwPreparation,
    completedFailure,
    throwExecution
};
struct Audit {
    std::size_t factories{}, created{}, destroyed{}, observations{}, preparations{}, executions{};
    float time{}, interval{};
};
class FixtureFailure final : public std::runtime_error {
public:
    FixtureFailure() : std::runtime_error("context fixture failure") {}
};
// Scripted lifecycle adapter only, never a physical response model. It records
// boundary calls and explicit failures; real Jolt journeys remain separate tests.
struct LocalContext {
    Audit& audit;
    Outcome outcome;
    bool initialized{};
    PhysicsState state;
    std::string error;
    LocalContext(Audit& diagnostics, Outcome result) : audit(diagnostics), outcome(result) {
        ++audit.created;
    }
    ~LocalContext() {
        ++audit.destroyed;
    }
    LocalContext(const LocalContext&) = delete;
    LocalContext& operator=(const LocalContext&) = delete;
    LocalContext(LocalContext&&) = delete;
    LocalContext& operator=(LocalContext&&) = delete;
    bool prepare(const Terrain&, const Scenario&, Vec3 start) {
        if (outcome == Outcome::throwInitialization)
            throw FixtureFailure{};
        if (outcome == Outcome::refuseInitialization) {
            error = "fixture initialization refused";
            return false;
        }
        state.position = start;
        initialized = true;
        return true;
    }
    std::optional<PhysicsActuationObservation> actuationObservation() const {
        ++audit.observations;
        if (outcome == Outcome::unavailable)
            return std::nullopt;
        return PhysicsActuationObservation{};
    }
    PhysicsStepPreparation
    prepareStep(const PhysicsActuationObservation&, Vec3 desired, float time, float dt) const {
        ++audit.preparations;
        audit.time = time;
        audit.interval = dt;
        if (outcome == Outcome::throwPreparation)
            throw FixtureFailure{};
        if (outcome == Outcome::refusePreparation)
            return PhysicsStepRefusal{PhysicsStepFailure::unrepresentableResponse,
                                      "fixture preparation refused"};
        return PreparedPhysicsStep{desired, {}, desired != Vec3{}, dt};
    }
    PhysicsStepResult applyStep(const PreparedPhysicsStep& command) {
        ++audit.executions;
        state.position.x += 1;
        if (outcome == Outcome::throwExecution)
            throw FixtureFailure{};
        return {PhysicsStepPhase::completed,
                outcome == Outcome::completedFailure ? PhysicsStepFailure::backendUpdate
                                                     : PhysicsStepFailure::none,
                state,
                static_cast<double>(command.interval),
                outcome == Outcome::completedFailure ? 7U : 0U};
    }
};
// Second static adapter forwards to its own local backend. Reference views bind
// only to that owned member; nonmovability prevents an old-owner borrow escaping.
struct WrappedContext {
    LocalContext backend;
    bool& initialized{backend.initialized};
    PhysicsState& state{backend.state};
    std::string& error{backend.error};
    WrappedContext(Audit& audit, Outcome outcome) : backend(audit, outcome) {}
    ~WrappedContext() = default;
    WrappedContext(const WrappedContext&) = delete;
    WrappedContext& operator=(const WrappedContext&) = delete;
    WrappedContext(WrappedContext&&) = delete;
    WrappedContext& operator=(WrappedContext&&) = delete;
    bool prepare(const Terrain& terrain, const Scenario& scenario, Vec3 start) {
        return backend.prepare(terrain, scenario, start);
    }
    std::optional<PhysicsActuationObservation> actuationObservation() const {
        return backend.actuationObservation();
    }
    PhysicsStepPreparation prepareStep(const PhysicsActuationObservation& observed,
                                       Vec3 desired,
                                       float time,
                                       float dt) const {
        return backend.prepareStep(observed, desired, time, dt);
    }
    PhysicsStepResult applyStep(const PreparedPhysicsStep& command) {
        return backend.applyStep(command);
    }
};
static_assert(PhysicsContext<LocalContext> && PhysicsContext<WrappedContext>
              && !PhysicsContext<Audit>);

template <PhysicsContext Context>
auto factory(Audit& audit, Outcome outcome, bool throws = false) {
    return [&audit, outcome, throws] {
        ++audit.factories;
        if (throws)
            throw FixtureFailure{};
        return std::make_unique<Context>(audit, outcome);
    };
}
template <PhysicsContext Context>
void invalidSources(float scale, std::size_t& count) {
    Audit audit;
    auto current = std::make_unique<Context>(audit, Outcome::ready);
    current->state.position = {scale, 0, 0};
    const auto* original = current.get();
    const auto scenario = inputFixture(scale);
    const Terrain terrain{scenario};
    auto bad = scenario;
    bad.agent.mass = 0;
    auto badTerrain = scenario;
    badTerrain.terrain.resolution = 0;
    const Terrain unavailable{badTerrain};
    const auto create = factory<Context>(audit, Outcome::ready);
    requireInputs(
        !initializePhysicsContext(current, terrain, bad, {}, create)
            && !initializePhysicsContext(
                current, terrain, scenario, {std::numeric_limits<float>::quiet_NaN(), 0, 0}, create)
            && !initializePhysicsContext(current, unavailable, scenario, {}, create)
            && current.get() == original && current->state.position == Vec3{scale, 0, 0}
            && audit.factories == 0 && audit.created == 1 && audit.destroyed == 0,
        "invalid source refuses before constructing or replacing a context");
    count += 3;
}
template <PhysicsContext Context>
void replacementCase(float scale, Outcome outcome, bool factoryThrows, std::size_t& count) {
    Audit audit;
    auto current = std::make_unique<Context>(audit, Outcome::ready);
    current->state.position = {scale, 0, 0};
    const auto* original = current.get();
    const auto scenario = inputFixture(scale);
    const Terrain terrain{scenario};
    bool succeeded{}, propagated{};
    try {
        succeeded = initializePhysicsContext(current,
                                             terrain,
                                             scenario,
                                             {0, scale, 0},
                                             factory<Context>(audit, outcome, factoryThrows));
    } catch (const FixtureFailure&) {
        propagated = true;
    }
    if (outcome == Outcome::ready && !factoryThrows)
        requireInputs(succeeded && current.get() != original
                          && current->state.position == Vec3{0, scale, 0} && audit.created == 2
                          && audit.destroyed == 1,
                      "publication precedes destruction of the replaced independent context");
    else
        requireInputs(
            !succeeded && current.get() == original && current->state.position == Vec3{scale, 0, 0}
                && propagated == (factoryThrows || outcome == Outcome::throwInitialization)
                && audit.created == (factoryThrows ? 1U : 2U)
                && audit.destroyed == (factoryThrows ? 0U : 1U),
            "factory/prepare failure retains live context and destroys only the candidate");
    requireInputs(audit.factories == 1 && audit.executions == 0,
                  "one factory attempt, no physical update during replacement");
    ++count;
}
template <PhysicsContext Context>
void invalidRequests(float scale, std::size_t& count) {
    Audit audit;
    Context context{audit, Outcome::ready};
    context.initialized = true;
    context.state.position = {scale, 0, 0};
    const auto before = context.state;
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const std::array requests{PhysicsStepRequest{{nan, 0, 0}, 0, 1.F / 64},
                              PhysicsStepRequest{{}, nan, 1.F / 64},
                              PhysicsStepRequest{{}, 0, nan},
                              PhysicsStepRequest{{}, 0, 0},
                              PhysicsStepRequest{{}, 0, -1}};
    for (const auto& request : requests) {
        const auto result = stepPhysicsContext(
            context, request.desiredVelocity, request.simulationTime, request.interval);
        requireInputs(!result.completed() && result.failure == PhysicsStepFailure::invalidRequest
                          && result.elapsedSeconds == 0
                          && sameInputState(before, result.observation),
                      "invalid request consumes no interval or observation");
        ++count;
    }
    context.initialized = false;
    requireInputs(!stepPhysicsContext(context, {}, 0, 1.F / 64).completed()
                      && audit.observations == 0 && audit.preparations == 0
                      && audit.executions == 0,
                  "uninitialized context and invalid requests never enter the backend");
    ++count;
}
template <PhysicsContext Context>
void stepCase(float scale, Outcome outcome, std::size_t& count) {
    Audit audit;
    Context context{audit, outcome};
    context.initialized = true;
    context.state.position = {scale, 0, 0};
    const auto before = context.state;
    const bool executes = outcome == Outcome::ready || outcome == Outcome::completedFailure
                          || outcome == Outcome::throwExecution;
    bool propagated{};
    PhysicsStepResult result;
    try {
        result = stepPhysicsContext(context, {scale, 0, 0}, .25F, 1.F / 64);
    } catch (const FixtureFailure&) {
        propagated = true;
    }
    requireInputs(
        audit.observations == 1 && audit.preparations == (outcome == Outcome::unavailable ? 0U : 1U)
            && audit.executions == (executes ? 1U : 0U)
            && propagated
                   == (outcome == Outcome::throwPreparation || outcome == Outcome::throwExecution),
        "ordered observation/preparation/application once, with exception propagation");
    if (executes) {
        requireInputs(
            context.state.position.x == before.position.x + 1
                && (propagated
                    || (result.completed() && sameInputState(context.state, result.observation)
                        && result.elapsedSeconds == 1.0 / 64
                        && result.succeeded() == (outcome == Outcome::ready))),
            "real application facts retained even on completed failure or exception, no rollback");
    } else {
        requireInputs(sameInputState(before, context.state) && !result.completed()
                          && result.elapsedSeconds == 0,
                      "preparation refusal/exception has no apply and retains source");
    }
    if (audit.preparations != 0)
        requireInputs(audit.time == .25F && audit.interval == 1.F / 64,
                      "absolute clock and interval forwarded unchanged");
    ++count;
}
template <PhysicsContext Context>
void runAdapter(std::array<std::size_t, 5>& counts) {
    for (float scale : {.5F, 1.F, 2.F}) {
        invalidSources<Context>(scale, counts[0]);
        for (auto outcome :
             {Outcome::ready, Outcome::refuseInitialization, Outcome::throwInitialization})
            replacementCase<Context>(scale, outcome, false, counts[1]);
        replacementCase<Context>(scale, Outcome::ready, true, counts[1]);
        invalidRequests<Context>(scale, counts[2]);
        for (auto outcome :
             {Outcome::unavailable, Outcome::refusePreparation, Outcome::throwPreparation})
            stepCase<Context>(scale, outcome, counts[3]);
        for (auto outcome : {Outcome::ready, Outcome::completedFailure, Outcome::throwExecution})
            stepCase<Context>(scale, outcome, counts[4]);
    }
}
inline void run() {
    std::array<std::size_t, 5> counts{};
    runAdapter<LocalContext>(counts);
    runAdapter<WrappedContext>(counts);
    requireInputs(counts == std::array<std::size_t, 5>{18, 24, 36, 18, 18},
                  "five context categories executed");
    std::cout << "context_contract source_refusals=" << counts[0]
              << " replacement_paths=" << counts[1] << " request_refusals=" << counts[2]
              << " preparation_paths=" << counts[3] << " execution_paths=" << counts[4] << '\n';
}
} // namespace rgn::test_lab::test::context_contract

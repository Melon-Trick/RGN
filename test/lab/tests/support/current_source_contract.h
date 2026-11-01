#pragma once

#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/models/motion_driver_rollout.h>
#include <rgn/motion/models/navigation_motion_driver.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics/worker_resources.h>

#include <array>
#include <cstddef>
#include <optional>
#include <type_traits>

#include "../../src/physics/context.h"
#include "../../src/physics/jolt_branch.h"
#include "../../src/physics/jolt_context.h"
#include "../../src/physics/motion_driver_rollout.h"
#include "../../src/physics/velocity_control_map.h"
#include "world_inputs_contract.h"

namespace rgn::test_lab::test::current_source {
using namespace physics_detail;
struct CallbackFailure {};
static_assert(PhysicsBranchReplay<JoltPhysicsBranch::CurrentSource>);
static_assert(!std::is_copy_constructible_v<JoltPhysicsBranch::CurrentSource>
              && !std::is_move_constructible_v<JoltPhysicsBranch::CurrentSource>);

template <class Callback>
void refusal(Callback&& operation, PhysicsBranchFailure expected) {
    bool refused{};
    try {
        operation();
    } catch (const PhysicsRolloutError& error) {
        refused = error.cause == expected && !error.receipt;
    }
    requireInputs(refused, "scoped source preserves its typed refusal without a physics receipt");
}

inline void unavailableOrUnsupported(JoltPhysicsBranch& branch, PhysicsBranchFailure expected) {
    refusal([&] { branch.withCurrentSource([](auto&) {}); }, expected);
}
inline void storage(JoltPhysicsBranch& branch) {
    requireInputs(branch.restart() == PhysicsBranchFailure::none, "exact root payload restored");
    unavailableOrUnsupported(branch, PhysicsBranchFailure::storageLimit);
    requireInputs(branch.restart() == PhysicsBranchFailure::none,
                  "failed tail capture never poisons or overwrites the root");
}
template <class PrepareWorker>
void quota(const JoltPhysicsContext& source,
           PhysicsWorkerBudget& workers,
           const RetainedMemoryBudget& memory,
           std::size_t capacity,
           PrepareWorker prepare) {
    PhysicsBranchWork work{5};
    JoltPhysicsBranch branch{prepare(source, workers, work), capacity, memory, work};
    unavailableOrUnsupported(branch, PhysicsBranchFailure::unavailableSnapshot);
    requireInputs(branch.capture(source, 0) == PhysicsBranchFailure::none, "quota source captured");
    unavailableOrUnsupported(branch, PhysicsBranchFailure::requiresRestart);
    requireInputs(branch.restart() == PhysicsBranchFailure::none && work.used() == 5,
                  "empty/captured refusals charge operations before validation");
    unavailableOrUnsupported(branch, PhysicsBranchFailure::workLimit);
    requireInputs(work.used() == 5, "failed capture cannot renew or refund parent work");
}

inline void driver(JoltPhysicsBranch::CurrentSource& source,
                   float speed,
                   float interval,
                   const PhysicsStepResult& expected,
                   const PhysicsStepResult& following) {
    const VelocityControlMap map{{{Vec3{speed, 0, 0}, {}, {}, {}, {}, {}, {}}}};
    const PhysicsMotionDriverRollout rollout{source, map, Vec3{}};
    NavigationMotionDriverSettings settings;
    // Two held fixture controls provide an independent horizon oracle, including
    // the 128-Hz immediate interval whose one-step horizon would be invalid.
    settings.horizon = 2 * interval;
    settings.predictionSteps = 2;
    NavigationMotionEnvironment environment;
    environment.gravity = source.linearSource()->gravity;
    const motion_detail::MotionDriverRolloutInput input{
        settings, environment, rollout.sourceState(), interval};
    NavigationMotionControl control;
    control.throttle = 1;
    std::size_t steps{};
    const auto immediate = rollout.immediate(input, control, steps);
    const auto forecast = rollout.evaluate(input, control, steps);
    requireInputs(steps == 4, "intermediate-source driver counts its four actual integrations");
    auto expectedState = rollout.sourceState();
    const std::array states{immediate.state, forecast.immediate.state, forecast.horizon};
    const std::array responses{expected.observation, expected.observation, following.observation};
    for (std::size_t i = 0; i < states.size(); ++i) {
        const auto& state = states[i];
        expectedState.transform.translation = responses[i].position;
        expectedState.linearVelocity = responses[i].velocity;
        requireInputs(
            state.transform == expectedState.transform
                && state.linearVelocity == expectedState.linearVelocity
                && state.angularVelocity == expectedState.angularVelocity
                && state.engineSpeedRadians == expectedState.engineSpeedRadians
                && state.gear == expectedState.gear,
            "the actual driver restarts horizon and immediate from the intermediate source");
    }
}

// Every physical category supplies six original complete receipts, after its
// producer has died. Reuse that independent sequence as the continuation oracle.
template <std::size_t N, class SameReceipt>
void replay(JoltPhysicsBranch& branch,
            const std::array<Vec3, N>& controls,
            float interval,
            const std::array<PhysicsStepResult, N>& expected,
            PhysicsBranchWork& work,
            SameReceipt sameReceipt) {
    static_assert(N >= 3);
    const auto original = branch.linearSource().value();
    const auto originalBytes = branch.snapshotBytes();
    const auto used = work.used();
    requireInputs(branch.restart() == PhysicsBranchFailure::none, "root restored explicitly");
    const auto first = branch.step(controls[0], interval);
    requireInputs(first.physics && sameReceipt(*first.physics, expected[0]),
                  "first successful worker step precedes the scoped source");
    const auto retained = branch.withCurrentSource([&](auto& source) {
        const auto facts = source.linearSource().value();
        requireInputs(sameInputState(facts.observation, expected[0].observation)
                          && facts.simulationTime == original.simulationTime + interval
                          && facts.actuator
                          && facts.actuator->velocity == facts.observation.velocity,
                      "scoped source owns the current observation, clock and actuator");
        driver(source, controls[1].x, interval, expected[1], expected[2]);
        std::array<PhysicsStepResult, 2> values{};
        const std::array next{controls[1], controls[2]};
        const auto result = replayPhysicsBranch(source, next, interval, values);
        requireInputs(result.succeeded && sameReceipt(values[0], expected[1])
                          && sameReceipt(values[1], expected[2]),
                      "current-source replay matches the independently retained future");
        requireInputs(branch.restart() == PhysicsBranchFailure::requiresRestart
                          && branch.step({}, interval).failure
                                 == PhysicsBranchFailure::requiresRestart,
                      "root mutation cannot alias a scoped replay");
        refusal([&] { branch.withCurrentSource([](auto&) {}); },
                PhysicsBranchFailure::requiresRestart);
        requireInputs(source.restart() == PhysicsBranchFailure::none,
                      "reentrancy refusal never invalidates current snapshot");
        const auto again = source.step(controls[1], interval);
        requireInputs(
            again.physics && sameReceipt(*again.physics, expected[1]),
            "repeated fit starts at the current source, not the root or previous endpoint");
        requireInputs(source.snapshotBytes() + originalBytes <= 16384,
                      "root and current fit the already admitted payload");
        return facts;
    });
    std::optional<PhysicsStepResult> retainedResponse;
    bool propagated{};
    try {
        branch.withCurrentSource([&](auto& source) {
            requireInputs(source.linearSource()->simulationTime
                              == retained.simulationTime + interval,
                          "next scope captures the worker continuation without another world");
            requireInputs(source.restart() == PhysicsBranchFailure::none, "next source restored");
            retainedResponse = source.step(controls[2], interval).physics;
            throw CallbackFailure{};
        });
    } catch (const CallbackFailure&) {
        propagated = true;
    }
    requireInputs(propagated && retainedResponse && sameReceipt(*retainedResponse, expected[2])
                      && sameInputState(retained.observation, expected[0].observation),
                  "callback failure preserves type, actual response and returned owned facts");
    std::array<PhysicsStepResult, N> restored{};
    const auto replayed = replayPhysicsBranch(branch, controls, interval, restored);
    requireInputs(replayed.succeeded && branch.snapshotBytes() == originalBytes,
                  "scope release keeps the original capture replayable without implicit restore");
    for (std::size_t i = 0; i < N; ++i)
        requireInputs(sameReceipt(restored[i], expected[i]),
                      "root bytes and contacts remain exact");
    // Driver: four integrations + three independent restarts = seven credits;
    // the remaining capture/reentry/replay operations cost 15+N credits.
    requireInputs(work.used() == used + 22 + N,
                  "capture, failed reentry, restart and every step charge the parent ledger");
}
} // namespace rgn::test_lab::test::current_source

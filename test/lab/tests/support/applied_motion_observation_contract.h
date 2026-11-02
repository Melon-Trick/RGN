#pragma once

#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics/worker_resources.h>
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>

#include <array>
#include <iostream>
#include <limits>
#include <memory>
#include <variant>

#include "../../src/physics/applied_motion_observation.h"
#include "../../src/physics/context.h"
#include "../../src/physics/world_attempt.h"
#include "ground_world_fixture.h"
#include "world_inputs_contract.h"

namespace rgn::test_lab::test::applied_motion_observation {
using namespace physics_detail;
using ground::require;

inline void check(const PhysicsAppliedMotionObservationResult& result,
                  PhysicsBranchFailure expected,
                  const PhysicsWorldAttempt& attempt,
                  const PhysicsState& before,
                  const PhysicsState& after,
                  Vec3 offset,
                  float interval,
                  const NavigationMotionControl& control) {
    if (expected != PhysicsBranchFailure::none) {
        const auto* failure = std::get_if<PhysicsBranchFailure>(&result);
        require(failure && *failure == expected,
                "typed source/clock/quota refusal carries no motion observation");
        return;
    }
    const auto* facts = std::get_if<PhysicsAppliedMotionObservation>(&result);
    const auto stamp = attempt.acknowledgedSource();
    require(facts && stamp && facts->source.identity == stamp->identity
                && facts->source.revision == stamp->revision,
            "owned motion facts retain the original actual application's provenance");
    const auto& actual = facts->observed;
    require(actual.motion.state.transform.translation == after.position - offset
                && actual.motion.state.linearVelocity == after.velocity
                && actual.observedAcceleration == (after.velocity - before.velocity) / interval
                && actual.control.throttle == control.throttle
                && actual.control.steering == control.steering,
            "motion values come from the actual post-application body and original frame");
}

inline void runPair(PhysicsWorld& first,
                    PhysicsWorld& second,
                    PhysicsWorkerBudget& workers,
                    RetainedMemoryBudget& memory,
                    PhysicsBranchWork& work,
                    Vec3 offset,
                    float interval,
                    float scale,
                    bool turn,
                    unsigned category) {
    const auto time = float(category) * interval;
    const auto beforeA = first.state(), beforeB = second.state();
    PhysicsWorldAttempt a{first, workers, memory, work, 16384, 0, time};
    PhysicsWorldAttempt b{second, workers, memory, work, 16384, 0, time};
    const auto velocity = (turn ? Vec3{0, .25F, 0} : Vec3{.25F, 0, 0}) * scale;
    const auto applyA =
        a.apply(first, velocity, time, interval, PhysicsApplicationPermission::permitted);
    const auto applyB =
        b.apply(second, velocity, time, interval, PhysicsApplicationPermission::permitted);
    const auto* receiptA = std::get_if<PhysicsStepResult>(&applyA);
    const auto* receiptB = std::get_if<PhysicsStepResult>(&applyB);
    require(receiptA && receiptB && receiptA->succeeded() && receiptB->succeeded(),
            "both independent Worlds execute one actual Jolt update before observation");
    const auto afterA = first.state(), afterB = second.state();
    require(sameInputState(afterA, afterB),
            "numerically equal physical Worlds cannot establish source identity");
    NavigationMotionControl control;
    control.throttle = .25F;
    control.steering = -.25F;
    PhysicsAppliedMotionInput inputA{a, category == 1 ? second : first, offset, control, interval};
    PhysicsAppliedMotionInput inputB{b, category == 1 ? first : second, offset, control, interval};
    auto expectedA = PhysicsBranchFailure::none, expectedB = PhysicsBranchFailure::none;
    if (category == 1)
        expectedA = expectedB = PhysicsBranchFailure::staleSource;
    else if (category == 2) {
        require(second.allowSleeping(true), "only the second source generation is changed");
        expectedB = PhysicsBranchFailure::staleSource;
    } else if (category == 3) {
        inputA.interval = turn ? 0.F : std::numeric_limits<float>::quiet_NaN();
        inputB.anchorOffset.x = std::numeric_limits<float>::infinity();
        expectedA = PhysicsBranchFailure::invalidClock;
        expectedB = PhysicsBranchFailure::invalidSource;
    } else if (category == 4)
        expectedA = expectedB = PhysicsBranchFailure::workLimit;
    const auto used = work.used();
    const auto read = [&] {
        return std::array{observeAppliedMotion(inputA), observeAppliedMotion(inputB)};
    };
    const auto result = category == 4 ? work.withReserved(work.remaining(), read) : read();
    check(result[0], expectedA, a, beforeA, afterA, offset, interval, control);
    check(result[1], expectedB, b, beforeB, afterB, offset, interval, control);
    require(work.used() - used == (category == 4 ? 0U : 2U) && sameInputState(afterA, first.state())
                && sameInputState(afterB, second.state()),
            "two source reads never update bodies, refresh sources or refund cumulative work");
    const auto accepted = unsigned(expectedA == PhysicsBranchFailure::none)
                          + unsigned(expectedB == PhysicsBranchFailure::none);
    std::cout << "applied_motion_case scale=" << scale << " turn=" << turn
              << " category=" << category << " observations=" << accepted
              << " refusals=" << 2 - accepted << " actual_steps=2 work=" << work.used() << '\n';
}

inline void run() {
    std::cout << "applied_motion_contract_begin\n";
    for (float scale : {.5F, 1.F, 2.F})
        for (bool turn : {false, true})
            ground::withConfiguredSourceFixture(
                scale,
                turn,
                false,
                false,
                SmoothingMode::linear,
                [](Scenario& scenario) { scenario.agent.gravityFactor = 0; },
                [&](const ground::GroundFixtureSource& source,
                    const Scenario& scenario,
                    const auto&,
                    auto&,
                    auto,
                    PhysicsWorld& first,
                    Vec3 offset) {
                    PhysicsWorld second;
                    // Independent physical sources, NOT two bodies in a shared
                    // contact world. The fixture's immutable terrain owns both.
                    require(second.initialize(source.terrain, scenario, first.state().position),
                            "second real World uses the same owned physical inputs");
                    const auto requirements = PhysicsWorldAttempt::requirements(first, 16384, 0);
                    auto memory =
                        std::make_shared<RetainedMemoryBudget>(2 * requirements.totalBytes);
                    PhysicsWorkerBudget workers{memory, 2, 0};
                    PhysicsBranchWork work{20000};
                    for (unsigned category = 0; category < 5; ++category) {
                        runPair(first,
                                second,
                                workers,
                                *memory,
                                work,
                                offset,
                                scenario.timeStep,
                                scale,
                                turn,
                                category);
                        require(memory->used() == 0 && workers.usage().instances == 0,
                                "workers/storage release between pairs; work ledger persists");
                    }
                });
    std::cout << "applied_motion_contract cases=30 categories=5 observations=18 refusals=42 "
                 "actual_steps=60\n";
}
} // namespace rgn::test_lab::test::applied_motion_observation

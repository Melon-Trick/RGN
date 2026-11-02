#pragma once

#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics/worker_resources.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>

#include <cstddef>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>

#include "../../src/physics/context.h"
#include "../../src/physics/jolt_branch.h"
#include "../../src/physics/jolt_context.h"
#include "jolt_context_access.h"
#include "world_inputs_contract.h"

namespace rgn::test_lab::test::source_readset {
using namespace physics_detail;
template <class T>
concept ExposesBackend = requires(T& context) { context.physics; };
template <class T>
concept ExposesInputs = requires(T& context) { context.inputs; };
static_assert(!ExposesBackend<JoltPhysicsContext> && !ExposesInputs<JoltPhysicsContext>);

template <class Test>
void withBranch(float scale, float halfHeight, float dt, std::size_t operations, Test&& test) {
    auto scenario = inputFixture(scale);
    scenario.agent.halfHeight = halfHeight;
    scenario.agent.gravityFactor = 0;
    const Terrain terrain{scenario};
    JoltPhysicsContext source;
    requireInputs(source.prepare(terrain, scenario, {0, 0, 3 * scale}),
                  "read-set source initialized");
    const auto demand = joltWorkerRequirements(source, 0);
    auto memory =
        std::make_shared<RetainedMemoryBudget>(demand.bytes + sizeof(JoltPhysicsBranch) + 16384);
    PhysicsWorkerBudget budget{memory, 1, 0};
    PhysicsBranchWork work{operations};
    {
        JoltPhysicsBranch branch{prepareJoltWorker(source, budget, work, 0), 16384, *memory, work};
        std::forward<Test>(test)(source, branch, work, dt);
    }
    requireInputs(memory->used() == 0 && budget.usage().instances == 0,
                  "read-set teardown releases real resources only");
}
inline void unchanged(JoltPhysicsContext& source,
                      JoltPhysicsBranch& branch,
                      PhysicsBranchWork& work,
                      float dt) {
    const auto before = source.state;
    requireInputs(branch.capture(source, 0) == PhysicsBranchFailure::none
                      && branch.validateSource(source, 0) == PhysicsBranchFailure::none,
                  "current source validates after capture");
    requireInputs(branch.restart() == PhysicsBranchFailure::none
                      && branch.step({1, 0, 0}, dt).physics->succeeded()
                      && branch.validateSource(source, 0) == PhysicsBranchFailure::none,
                  "private forecast never invalidates live source");
    const auto refused = stepPhysicsContext(source, {}, 0, 0);
    requireInputs(!refused.completed()
                      && branch.validateSource(source, 0) == PhysicsBranchFailure::none
                      && sameInputState(before, source.state) && work.used() == 7,
                  "pre-backend refusal changes no source version,observation or elapsed time");
}
enum class Mutation {
    step,
    sleep,
    settings,
    inputs,
    throwing,
    clear
};
template <class Snapshot>
void mutate(JoltPhysicsContext& source,
            JoltPhysicsBranch& branch,
            float dt,
            Mutation mutation,
            const Snapshot& snapshot) {
    requireInputs(branch.capture(source, 0) == PhysicsBranchFailure::none,
                  "mutation source captured");
    const auto before = snapshot(source);
    switch (mutation) {
        case Mutation::step:
            requireInputs(stepPhysicsContext(source, {1, 0, 0}, 0, dt).succeeded(),
                          "actual host advances");
            break;
        case Mutation::sleep:
            requireInputs(source.allowSleeping(true),
                          "sleep policy changed without a physical step");
            break;
        case Mutation::settings:
            JoltPhysicsContextTestAccess::editBackend(source, [](JPH::PhysicsSystem& physics) {
                auto settings = physics.GetPhysicsSettings();
                ++settings.mNumPositionSteps;
                physics.SetPhysicsSettings(settings);
            });
            requireInputs(snapshot(source) == before,
                          "original solver-only read set misses changed settings");
            break;
        case Mutation::inputs:
            JoltPhysicsContextTestAccess::editInputs(
                source, [](JoltPhysicsContextTestAccess::MutableInputs& inputs) {
                    inputs.obstacle.periodSeconds *= 2;
                });
            requireInputs(snapshot(source) == before,
                          "original solver-only read set misses changed actuation inputs");
            break;
        case Mutation::throwing: {
            bool caught{};
            try {
                JoltPhysicsContextTestAccess::editBackend(source, [](JPH::PhysicsSystem&) {
                    throw std::runtime_error("original host mutation failure");
                });
            } catch (const std::runtime_error&) {
                caught = true;
            }
            requireInputs(caught, "mutation callback preserves original exception");
            break;
        }
        case Mutation::clear:
            source.clearBodies();
            break;
    }
    requireInputs(branch.validateSource(source, 0) == PhysicsBranchFailure::staleSource,
                  "all owned write paths invalidate before any later failure or publication");
    requireInputs(branch.restart() == PhysicsBranchFailure::none,
                  "read-set refusal does not restore or poison source/forecast");
}
inline void
observations(JoltPhysicsContext& source, JoltPhysicsBranch& branch, PhysicsBranchWork&, float dt) {
    requireInputs(branch.capture(source, 0) == PhysicsBranchFailure::none,
                  "observation source captured");
    const auto before = source.state;
    source.state.position.x += 1;
    requireInputs(branch.validateSource(source, 0) == PhysicsBranchFailure::staleObservation,
                  "stale cached observation refuses");
    source.state = before;
    requireInputs(branch.validateSource(source, 0) == PhysicsBranchFailure::none,
                  "restored observation cache matches same untouched backend");
    JoltPhysicsContextTestAccess::exhaustVersion(source);
    requireInputs(branch.validateSource(source, 0) == PhysicsBranchFailure::staleSource
                      && stepPhysicsContext(source, {}, 0, dt).succeeded()
                      && branch.validateSource(source, 0) == PhysicsBranchFailure::staleSource,
                  "saturated version never wraps or silently halts physical execution");
}
inline void admission(JoltPhysicsContext& source,
                      JoltPhysicsBranch& branch,
                      PhysicsBranchWork& work,
                      float dt) {
    requireInputs(branch.validateSource(source, 0) == PhysicsBranchFailure::unavailableSnapshot
                      && branch.capture(source, 0) == PhysicsBranchFailure::none
                      && branch.validateSource(source, 0) == PhysicsBranchFailure::none,
                  "empty/current source checks are charged once");
    requireInputs(branch.validateSource(source, std::numeric_limits<float>::quiet_NaN())
                          == PhysicsBranchFailure::invalidClock
                      && branch.validateSource(source, dt) == PhysicsBranchFailure::staleSource
                      && branch.validateSource(source, 0) == PhysicsBranchFailure::none,
                  "clock cannot be renewed by revalidation");
    requireInputs(work.used() == 7
                      && branch.validateSource(source, 0) == PhysicsBranchFailure::workLimit
                      && work.used() == 7,
                  "read-set checks share cumulative quota without refund or implicit retry");
}
inline void identity(float scale, float halfHeight) {
    auto scenario = inputFixture(scale);
    scenario.agent.halfHeight = halfHeight;
    const Terrain terrain{scenario};
    std::optional<JoltPhysicsContext> source;
    source.emplace();
    requireInputs(source->prepare(terrain, scenario, {0, 0, 3 * scale}),
                  "identity source initialized");
    const auto demand = joltWorkerRequirements(*source, 0);
    auto memory =
        std::make_shared<RetainedMemoryBudget>(demand.bytes + sizeof(JoltPhysicsBranch) + 16384);
    PhysicsWorkerBudget budget{memory, 1, 0};
    PhysicsBranchWork work{16};
    auto branch = std::make_unique<JoltPhysicsBranch>(
        prepareJoltWorker(*source, budget, work, 0), 16384, *memory, work);
    requireInputs(branch->capture(*source, 0) == PhysicsBranchFailure::none,
                  "old identity captured");
    const auto address = static_cast<const void*>(std::addressof(*source));
    const auto before = source->state;
    source.reset();
    source.emplace();
    requireInputs(source->prepare(terrain, scenario, {0, 0, 3 * scale})
                      && address == static_cast<const void*>(std::addressof(*source))
                      && sameInputState(before, source->state),
                  "new source really reuses same address and observation");
    requireInputs(branch->validateSource(*source, 0) == PhysicsBranchFailure::staleSource
                      && branch->restart() == PhysicsBranchFailure::none,
                  "identity pin prevents ABA without retaining/restoring a whole World");
    branch.reset();
    JoltPhysicsContextTestAccess::exhaustVersion(*source);
    JoltPhysicsBranch exhausted{prepareJoltWorker(*source, budget, work, 0), 16384, *memory, work};
    requireInputs(exhausted.capture(*source, 0) == PhysicsBranchFailure::invalidSource,
                  "exhausted version cannot be recaptured as a fresh generation");
}
template <class Snapshot>
void run(const Snapshot& snapshot) {
    std::size_t cases{}, mutations{};
    for (float scale : {.5F, 1.F, 2.F})
        for (float halfHeight : {0.F, .5F})
            for (float dt : {1.F / 128, 1.F / 64}) {
                withBranch(scale, halfHeight, dt, 64, unchanged);
                withBranch(scale, halfHeight, dt, 64, observations);
                withBranch(scale, halfHeight, dt, 7, admission);
                identity(scale, halfHeight);
                for (auto mutation : {Mutation::step,
                                      Mutation::sleep,
                                      Mutation::settings,
                                      Mutation::inputs,
                                      Mutation::throwing,
                                      Mutation::clear}) {
                    withBranch(scale,
                               halfHeight,
                               dt,
                               64,
                               [&](auto& source, auto& branch, auto&, float interval) {
                                   mutate(source, branch, interval, mutation, snapshot);
                               });
                    ++mutations;
                }
                ++cases;
            }
    requireInputs(cases == 12 && mutations == 72, "all five read-set categories completed");
    std::cout << "source_readset_current cases=" << cases << '\n'
              << "source_readset_mutation cases=" << mutations
              << " solver_only_counterexamples=" << 2 * cases << '\n'
              << "source_readset_identity cases=" << cases
              << " exhausted_capture_refusals=" << cases << '\n'
              << "source_readset_observation cases=" << cases << '\n'
              << "source_readset_admission cases=" << cases << '\n';
}
} // namespace rgn::test_lab::test::source_readset

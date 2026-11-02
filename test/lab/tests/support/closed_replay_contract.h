#pragma once

#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics/worker_resources.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>

#include <cstddef>
#include <iostream>
#include <memory>
#include <utility>

#include "../../src/physics/context.h"
#include "../../src/physics/jolt_branch.h"
#include "../../src/physics/jolt_context.h"
#include "world_inputs_contract.h"

namespace rgn::test_lab::test {
// Same behavioral suite for the individual branch and joint-scene adapters.
// Their values/command shapes may differ; neither may retain an evaluation
// history, mutate the live source or refund work when restoring the same root.
// Each evaluation must debit one restore and one actual integration attempt.
template <class Input, class Evaluate, class Same>
auto verifyClosedReplay(Input a,
                        Input b,
                        const Evaluate& evaluate,
                        const Same& same,
                        physics_detail::PhysicsBranchWork& work,
                        int implementation,
                        int category,
                        std::size_t variant) {
    const auto before = work.used();
    const auto first = evaluate(a);
    const auto different = evaluate(b);
    const auto restored = evaluate(a);
    requireInputs(
        same(first, restored) && !same(first, different) && work.used() == before + 6,
        "both closed-replay implementations restore A/B/A exactly under the same credits");
    std::cout << "closed_replay_contract implementation=" << implementation
              << " category=" << category << " variant=" << variant
              << " operations=" << work.used() - before << '\n';
    return first;
}

inline void singleClosedReplayContract(const Terrain& terrain,
                                       const Scenario& scenario,
                                       Vec3 start,
                                       Vec3 request,
                                       std::size_t variant) {
    using namespace physics_detail;
    JoltPhysicsContext source;
    requireInputs(source.prepare(terrain, scenario, start),
                  "independent individual source fixture");
    const auto observation = source.state;
    const auto stamp = source.sourceStamp();
    PhysicsBranchWork work{32};
    const auto demand = joltWorkerRequirements(source, 0);
    constexpr std::size_t snapshotBytes = 16384;
    auto memory = std::make_shared<RetainedMemoryBudget>(demand.bytes + sizeof(JoltPhysicsBranch)
                                                         + snapshotBytes);
    PhysicsWorkerBudget workers{memory, 1, 0};
    {
        auto worker = prepareJoltWorker(source, workers, work, 0);
        JoltPhysicsBranch branch{std::move(worker), snapshotBytes, *memory, work};
        requireInputs(branch.capture(source, 0) == PhysicsBranchFailure::none,
                      "individual consumer retains its owned source before the shared suite");
        const auto evaluate = [&](Vec3 desired) {
            requireInputs(branch.restart() == PhysicsBranchFailure::none,
                          "individual consumer restores the same frozen root");
            const auto result = branch.step(desired, scenario.timeStep);
            requireInputs(result.failure == PhysicsBranchFailure::none && result.physics
                              && result.physics->succeeded(),
                          "individual consumer integrates one real closed response");
            return result.physics->observation;
        };
        static_cast<void>(
            verifyClosedReplay(request, Vec3{}, evaluate, sameInputState, work, 0, 0, variant));
        requireInputs(source.currentSource(stamp) && sameInputState(source.state, observation),
                      "individual replay never changes its live source or cached observations");
    }
    requireInputs(memory->used() == 0 && work.used() > 6,
                  "individual branch releases capture/worker storage without refunding work");
}
} // namespace rgn::test_lab::test

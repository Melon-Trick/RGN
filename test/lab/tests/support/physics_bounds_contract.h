#pragma once

#include "world_inputs_contract.h"

#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/obstacle_motion.h>
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>

#include <cstddef>
#include <iostream>
#include <limits>
#include <vector>

namespace rgn::test_lab::test {

struct BoundsProposal {
    Scenario scenario{inputFixture(1)};
    Vec3 start{0, 0, 3};
};

inline std::vector<BoundsProposal> invalidBoundsProposals() {
    const auto largest = std::numeric_limits<float>::max();
    std::vector<BoundsProposal> result;
    BoundsProposal capsule;
    capsule.scenario.agent.radius = largest;
    capsule.scenario.agent.halfHeight = largest;
    result.push_back(capsule);
    capsule.scenario.agent.halfHeight = 0;
    result.push_back(capsule);
    for (const auto axis : {Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}}) {
        BoundsProposal box;
        box.scenario.obstacle.halfExtents += axis * largest;
        result.push_back(box);
        for (const float sign : {-1.F, 1.F}) {
            BoundsProposal translated;
            translated.start = axis * (sign * largest);
            result.push_back(translated); // Finite endpoints, overflowing backend center sum.
            translated.scenario.agent.radius = largest / 2;
            translated.scenario.agent.halfHeight = 0;
            result.push_back(translated); // Local size finite, translated endpoint overflows.
        }
    }
    for (const auto axis : {Vec3{1, 0, 0}, Vec3{0, 1, 0}})
        for (const float sign : {-1.F, 1.F}) {
            BoundsProposal translated;
            translated.scenario.obstacle.center = axis * (sign * largest);
            result.push_back(translated);
            translated.scenario.obstacle.halfExtents += axis * (largest / 2);
            result.push_back(translated);
        }
    return result;
}

inline void initialBoundsRefusals() {
    const Terrain terrain{inputFixture(1)};
    const auto proposals = invalidBoundsProposals();
    for (const auto& proposal : proposals) {
        PhysicsWorld world;
        requireInputs(proposal.scenario.valid(), "scalar settings remain valid for invalid derived bounds");
        requireInputs(!world.initialize(terrain, proposal.scenario, proposal.start) && !world.error().empty(),
                      "invalid local/translated Jolt bounds refuse before physical publication");
        const auto step = world.stepWithReceipt({}, 0, proposal.scenario.timeStep);
        requireInputs(!step.completed() && step.elapsedSeconds == 0 && step.observation.finite(),
                      "refused initial bounds cannot consume an interval");
    }
    std::cout << "physics_bounds_initial_refusals=" << proposals.size() << '\n';
}

inline void replacementBoundsRefusals() {
    const auto proposals = invalidBoundsProposals();
    std::size_t cases{};
    for (float scale : {.5F, 1.F, 2.F})
        for (float halfHeight : {0.F, .5F}) {
            auto scenario = inputFixture(scale);
            scenario.agent.halfHeight = halfHeight * scale;
            const Terrain terrain{scenario};
            const auto start = Vec3{0, 0, 3} * scale;
            PhysicsWorld control;
            PhysicsWorld subject;
            requireInputs(control.initialize(terrain, scenario, start) && subject.initialize(terrain, scenario, start),
                          "bounded control and subject bodies initialize");
            const auto before = subject.state();
            for (const auto& proposal : proposals) {
                requireInputs(!subject.initialize(terrain, proposal.scenario, proposal.start)
                                  && sameInputState(before, subject.state()),
                              "invalid bounds replacement preserves the admitted bodies and observation");
                ++cases;
            }
            compareInputJourney(control, subject, scale, {1, 0, 0});
        }
    std::cout << "physics_bounds_replacement_refusals=" << cases << " preserved_steps=96\n";
}

inline void obstacleBoundsRefusals() {
    std::size_t cases{};
    for (const auto axis : {Vec3{1, 0, 0}, Vec3{0, 1, 0}})
        for (float sign : {-1.F, 1.F}) {
            auto scenario = inputFixture(1);
            scenario.obstacle.travelAxis = axis * sign;
            scenario.obstacle.travelDistance = std::numeric_limits<float>::max();
            scenario.obstacle.periodSeconds = scenario.timeStep * 4;
            const Terrain terrain{scenario};
            requireInputs(sampleObstaclePosition(terrain, scenario.obstacle, scenario.timeStep).finite(),
                          "finite obstacle target alone does not certify translated bounds");
            PhysicsWorld world;
            requireInputs(world.initialize(terrain, scenario, {0, 0, 3}), "initial obstacle bounds remain representable");
            const auto before = world.state();
            const auto refused = world.stepWithReceipt({}, 0, scenario.timeStep);
            requireInputs(!refused.completed() && refused.failure == PhysicsStepFailure::unrepresentableObstacle
                              && refused.elapsedSeconds == 0 && sameInputState(before, refused.observation)
                              && sameInputState(before, world.state()),
                          "invalid proposed obstacle bounds refuse before force, MoveKinematic and Update");
            // The caller explicitly selects a representable phase next. World
            // neither retries the rejected request nor owns the caller's clock.
            const auto resumed = world.stepWithReceipt({}, -scenario.timeStep, scenario.timeStep);
            requireInputs(resumed.succeeded() && resumed.observation.finite()
                              && resumed.observation.obstaclePosition == before.obstaclePosition,
                          "representable next target remains usable after refusal");
            ++cases;
        }
    std::cout << "physics_bounds_obstacle_refusals=" << cases << " resumed_steps=" << cases << '\n';
}

inline void physicsBoundsContracts() {
    initialBoundsRefusals();
    replacementBoundsRefusals();
    obstacleBoundsRefusals();
}

} // namespace rgn::test_lab::test

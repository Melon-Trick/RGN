#pragma once

#include "world_inputs_contract.h"

#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <limits>

namespace rgn::test_lab::test {

inline std::array<float, 3> unrepresentableInverseMasses() {
    return {std::numeric_limits<float>::denorm_min(),
            std::numeric_limits<float>::min() / 8,
            std::numeric_limits<float>::min() / 4};
}

inline void initialMassRefusals() {
    std::size_t cases{};
    for (float halfHeight : {0.F, .5F})
        for (float mass : unrepresentableInverseMasses()) {
            auto scenario = inputFixture(1);
            scenario.agent.halfHeight = halfHeight;
            scenario.agent.mass = mass;
            const Terrain terrain{scenario};
            PhysicsWorld world;
            requireInputs(scenario.valid() && terrain.valid() && !std::isfinite(1.F / mass),
                          "positive finite settings do not certify a representable backend inverse mass");
            requireInputs(!world.initialize(terrain, scenario, {0, 0, 3}) && !world.error().empty(),
                          "unrepresentable inverse mass refuses initial publication with a diagnostic");
            const auto step = world.stepWithReceipt({}, 0, scenario.timeStep);
            requireInputs(!step.completed() && step.elapsedSeconds == 0 && step.observation.finite(),
                          "refused initial body cannot consume a physical interval");
            ++cases;
        }
    std::cout << "physics_mass_initial_refusals=" << cases << '\n';
}

inline void replacementMassRefusals() {
    std::size_t cases{};
    std::size_t journeys{};
    for (float scale : {.5F, 1.F, 2.F})
        for (float halfHeight : {0.F, .5F}) {
            auto scenario = inputFixture(scale);
            scenario.agent.halfHeight = halfHeight * scale;
            const Terrain terrain{scenario};
            const Vec3 start = Vec3{0, 0, 3} * scale;
            PhysicsWorld subject;
            PhysicsWorld control;
            requireInputs(subject.initialize(terrain, scenario, start)
                              && control.initialize(terrain, scenario, start),
                          "control and subject admit the same physical inputs");
            const auto before = subject.state();
            for (float mass : unrepresentableInverseMasses()) {
                auto replacement = scenario;
                replacement.agent.mass = mass;
                requireInputs(replacement.valid() && !subject.initialize(terrain, replacement, start),
                              "backend-specific inverse mass failure refuses a replacement");
                requireInputs(sameInputState(before, subject.state()),
                              "failed replacement preserves bodies and published observation");
                ++cases;
            }
            compareInputJourney(control, subject, scale, {0, -1, 0});
            ++journeys;
        }
    std::cout << "physics_mass_replacement_refusals=" << cases
              << " preserved_steps=" << journeys * 16 << '\n';
}

inline void representableMassContracts() {
    const auto smallestAdmitted = std::nextafter(1.F / std::numeric_limits<float>::max(), 1.F);
    requireInputs(std::isfinite(1.F / smallestAdmitted), "test boundary has a finite inverse mass");
    std::size_t cases{};
    std::size_t driven{};
    std::size_t forceRefusals{};
    for (float scale : {.5F, 1.F, 2.F})
        for (float halfHeight : {0.F, .5F})
            for (float mass : {smallestAdmitted, 1.e-30F, 2.F, 80.F, 1.e30F,
                               std::numeric_limits<float>::max()}) {
                auto scenario = inputFixture(scale);
                scenario.agent.halfHeight = halfHeight * scale;
                scenario.agent.mass = mass;
                scenario.obstacle.travelDistance = 0;
                const Terrain terrain{scenario};
                PhysicsWorld world;
                requireInputs(scenario.valid() && world.initialize(terrain, scenario, Vec3{0, 0, 3} * scale),
                              "representable inverse mass retains public sphere/capsule admission");
                const bool drive = mass != smallestAdmitted && mass != std::numeric_limits<float>::max();
                const auto step = world.stepWithReceipt(drive ? Vec3{scale, 0, 0} : Vec3{}, 0, scenario.timeStep);
                if (mass == std::numeric_limits<float>::max()) {
                    // Initialization certifies the stored inverse, not every
                    // later servo command. Here mass / dt overflows before
                    // multiplication by the zero target. Preserve the existing
                    // typed preflight refusal, never turn it into an update.
                    requireInputs(!step.completed() && step.failure == PhysicsStepFailure::unrepresentableForce
                                      && step.elapsedSeconds == 0 && step.observation.finite(),
                                  "largest admitted mass retains explicit unrepresentable-force refusal");
                    ++forceRefusals;
                    ++cases;
                    continue;
                }
                requireInputs(step.succeeded() && step.observation.finite(),
                              "admitted mass preserves a finite physical observation");
                if (drive) {
                    requireInputs(step.observation.velocity.x > 0, "representable driven masses respond to force");
                    ++driven;
                }
                ++cases;
            }
    std::cout << "physics_mass_admissions=" << cases << " driven_steps=" << driven
              << " force_refusals=" << forceRefusals << '\n';
}

inline void physicsMassContracts() {
    initialMassRefusals();
    replacementMassRefusals();
    representableMassContracts();
}

} // namespace rgn::test_lab::test

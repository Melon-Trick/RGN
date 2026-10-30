#pragma once

#include "world_inputs_contract.h"

#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics/velocity_servo.h>
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <limits>
#include <utility>

namespace rgn::test_lab::test {

struct ActuationSettingsAudit {
    std::size_t defaults{};
    std::size_t selected{};
    std::size_t steps{};
    std::size_t refusals{};
    std::size_t responseRefusals{};
    std::size_t ownership{};
    std::size_t mismatches{};
};

inline bool selectedActuation(const PhysicsWorld& world, const Scenario& scenario) {
    const auto value = world.actuationObservation();
    return value && value->worldGravity == scenario.gravity
           && value->linearDamping == scenario.agent.linearDamping
           && value->maximumLinearVelocity == scenario.agent.maximumLinearVelocity;
}

inline void defaultActuationSettings(ActuationSettingsAudit& audit) {
    for (float scale : {.5F, 1.F, 2.F}) {
        const auto source = inputFixture(scale);
        requireInputs(source.gravity == Vec3{0, 0, -9.81F}
                          && source.agent.linearDamping == .2F
                          && source.agent.maximumLinearVelocity == 500.F,
                      "omitted shared defaults preserve the historical physical host values");
        PhysicsWorld world;
        requireInputs(world.initialize(Terrain{source}, source, Vec3{0, 0, 3} * scale),
                      "default actuation world initialized");
        audit.mismatches += !selectedActuation(world, source);
        ++audit.defaults;
    }
}

inline void selectedActuationSettings(ActuationSettingsAudit& audit) {
    constexpr std::array axes{Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}};
    constexpr std::array damping{0.F, .375F, 2.F};
    constexpr std::array caps{0.F, .125F, 4.F};
    for (float scale : {.5F, 1.F, 2.F})
        for (std::size_t axis = 0; axis < axes.size(); ++axis)
            for (float sign : {-1.F, 1.F}) {
                auto source = inputFixture(scale);
                source.agent.linearDamping = damping[axis];
                source.agent.maximumLinearVelocity = caps[axis] * scale;
                source.gravity = axes[axis] * (sign * 2 * scale);
                source.agent.gravityFactor = .5F;
                source.obstacle.travelDistance = 0;
                PhysicsWorld world;
                requireInputs(world.initialize(Terrain{source}, source, Vec3{0, 0, 3} * scale),
                              "selected actuation world initialized");
                audit.mismatches += !selectedActuation(world, source);
                constexpr float dt = 1.F / 64;
                for (std::size_t tick = 0; tick < 4; ++tick) {
                    const auto input = *world.actuationObservation();
                    const auto desired = axes[axis] * (8 * scale);
                    const auto servo = prepareVelocityServo(input.velocity, desired, source.agent.linearDamping,
                                                           source.agent.maximumAcceleration, source.agent.mass, dt);
                    requireInputs(servo.prepared(), "selected pure force proposal is finite");
                    auto expected = (input.velocity + (source.gravity * source.agent.gravityFactor
                                                       + servo.force * input.inverseMass) * dt)
                                    * (1 - source.agent.linearDamping * dt);
                    const float speed = expected.length();
                    if (speed > source.agent.maximumLinearVelocity)
                        expected *= source.agent.maximumLinearVelocity / speed;
                    const auto receipt = world.stepWithReceipt(desired, static_cast<float>(tick) * dt, dt);
                    requireInputs(receipt.succeeded() && receipt.observation.terrainContacts == 0
                                      && receipt.observation.obstacleContacts == 0,
                                  "selected response is a real free-body update, not a contact forecast");
                    const float accuracy = 64 * std::numeric_limits<float>::epsilon() * std::max(1.F, scale);
                    audit.mismatches += distance(receipt.observation.velocity, expected) > accuracy;
                    ++audit.steps;
                }
                ++audit.selected;
            }
}

inline void refusedActuationSettings(ActuationSettingsAudit& audit) {
    auto source = inputFixture(1);
    const Terrain terrain{source};
    PhysicsWorld world;
    requireInputs(world.initialize(terrain, source, {0, 0, 3}), "refusal witness initialized");
    const auto before = world.state();
    const auto refuses = [&](const Scenario& invalid) {
        audit.mismatches += world.initialize(terrain, invalid, {0, 0, 3});
        audit.mismatches += !sameInputState(before, world.state());
        audit.mismatches += !selectedActuation(world, source);
        ++audit.refusals;
    };
    for (float Vec3::* field : {&Vec3::x, &Vec3::y, &Vec3::z})
        for (float bad : {std::numeric_limits<float>::infinity(),
                          -std::numeric_limits<float>::infinity(),
                          std::numeric_limits<float>::quiet_NaN()}) {
            auto invalid = source;
            invalid.gravity.*field = bad;
            audit.mismatches += invalid.valid();
            refuses(invalid);
        }
    for (float AgentSettings::* field : {&AgentSettings::linearDamping, &AgentSettings::maximumLinearVelocity}) {
        auto invalid = source;
        invalid.agent.*field = -1;
        audit.mismatches += invalid.valid();
        refuses(invalid);
    }
    for (float bad : {1.e20F, std::numeric_limits<float>::max(),
                      std::nextafter(std::sqrt(std::numeric_limits<float>::max()),
                                     std::numeric_limits<float>::infinity())}) {
        auto invalid = source;
        invalid.agent.maximumLinearVelocity = bad;
        requireInputs(invalid.valid(), "scalar validity is distinct from a representable backend square");
        refuses(invalid);
    }
    source.agent.linearDamping = 64;
    requireInputs(world.initialize(terrain, source, {0, 0, 3}), "high selected drag remains valid at initialization");
    const auto selected = world.state();
    const auto rejected = world.stepWithReceipt({1, 0, 0}, 0, 1.F / 64);
    audit.mismatches += rejected.completed() || rejected.failure != PhysicsStepFailure::invalidDampingResponse
                        || rejected.elapsedSeconds != 0 || !sameInputState(selected, world.state());
    ++audit.refusals;
}

inline void unrepresentableActuationSteps(ActuationSettingsAudit& audit) {
    struct StepCase {
        Vec3 gravity;
        float factor;
        float acceleration;
        float cap;
        Vec3 desired;
        float interval;
    };
    const std::array<StepCase, 5> cases{{
        {{std::numeric_limits<float>::max(), 0, 0}, 4, 32, 500, {}, .1F},
        {{}, 0, 1.e20F, 500, {1.e20F, 0, 0}, 1},
        {{1, 0, 0}, 1, 32, 500, {}, std::numeric_limits<float>::max()},
        {{}, 0, 1.e20F, 1.e19F, {1.e18F, 0, 0}, std::numeric_limits<float>::max()},
        {{}, 0, 1.e20F, 1.e19F, {1.e18F, 0, 0}, 2.e20F}}};
    const Terrain terrain{inputFixture(1)};
    for (const auto& selected : cases) {
        auto invalid = inputFixture(1);
        invalid.agent.linearDamping = 0;
        invalid.agent.maximumAcceleration = selected.acceleration;
        invalid.agent.maximumLinearVelocity = selected.cap;
        invalid.agent.gravityFactor = selected.factor;
        invalid.gravity = selected.gravity;
        PhysicsWorld world;
        requireInputs(world.initialize(terrain, invalid, {0, 0, 3}),
                      "finite response inputs are admitted independently of the requested interval");
        const auto unchanged = world.state();
        const auto response = world.stepWithReceipt(selected.desired, 0, selected.interval);
        audit.mismatches += response.completed() || response.failure != PhysicsStepFailure::unrepresentableResponse
                            || response.elapsedSeconds != 0 || !sameInputState(unchanged, world.state());
        ++audit.responseRefusals;
    }
}

inline void ownedActuationSettings(ActuationSettingsAudit& audit) {
    using Edit = void (*)(Scenario&);
    constexpr std::array<Edit, 5> edits{
        [](Scenario& value) { value.gravity.x += 4; },
        [](Scenario& value) { value.gravity.y -= 4; },
        [](Scenario& value) { value.gravity.z *= 2; },
        [](Scenario& value) { value.agent.linearDamping *= 2; },
        [](Scenario& value) { value.agent.maximumLinearVelocity *= .5F; }};
    for (float scale : {.5F, 1.F, 2.F})
        for (const auto edit : edits) {
            auto source = inputFixture(scale);
            source.gravity = Vec3{.5F, -1, -3} * scale;
            source.agent.gravityFactor = .5F;
            source.agent.linearDamping = 1;
            source.agent.maximumLinearVelocity = 2 * scale;
            const auto selected = source;
            const Terrain terrain{source};
            PhysicsWorld subject, control;
            requireInputs(subject.initialize(terrain, source, Vec3{0, 0, 3} * scale)
                              && control.initialize(terrain, selected, Vec3{0, 0, 3} * scale),
                          "owned actuation worlds initialized");
            edit(source);
            audit.mismatches += !selectedActuation(subject, selected);
            PhysicsWorld moved{std::move(subject)};
            compareInputJourney(control, moved, scale, {1, 0, 0});
            requireInputs(moved.initialize(terrain, source, Vec3{0, 0, 3} * scale),
                          "explicit replacement adopts the newly selected actuation");
            audit.mismatches += !selectedActuation(moved, source);
            ++audit.ownership;
        }
}

inline void actuationSettingsContracts() {
    ActuationSettingsAudit audit;
    defaultActuationSettings(audit);
    selectedActuationSettings(audit);
    refusedActuationSettings(audit);
    unrepresentableActuationSteps(audit);
    ownedActuationSettings(audit);
    std::cout << "actuation_settings_defaults=" << audit.defaults << " selected_worlds=" << audit.selected
              << " free_steps=" << audit.steps << " refusals=" << audit.refusals
              << " response_refusals=" << audit.responseRefusals
              << " owned_inputs=" << audit.ownership << " mismatches=" << audit.mismatches << '\n';
    requireInputs(audit.defaults == 3 && audit.selected == 18 && audit.steps == 72
                      && audit.refusals == 15 && audit.responseRefusals == 5
                      && audit.ownership == 15 && audit.mismatches == 0,
                  "user-selected actuation must reach the retained body with explicit refusal and ownership");
}
} // namespace rgn::test_lab::test

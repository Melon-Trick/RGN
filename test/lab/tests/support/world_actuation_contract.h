#pragma once

#include "world_inputs_contract.h"

#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/velocity_servo.h>
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <limits>
#include <utility>

namespace rgn::test_lab::test {

inline bool sameActuation(const PhysicsActuationObservation& a, const PhysicsActuationObservation& b) {
    return a.velocity == b.velocity && a.worldGravity == b.worldGravity && a.gravityFactor == b.gravityFactor
           && a.linearDamping == b.linearDamping && a.inverseMass == b.inverseMass
           && a.maximumLinearVelocity == b.maximumLinearVelocity && a.actuatorMass == b.actuatorMass
           && a.maximumAcceleration == b.maximumAcceleration && a.accumulatedForce == b.accumulatedForce;
}

inline void actuationOwnershipContracts() {
    std::size_t cases{};
    for (float scale : {.5F, 1.F, 2.F}) {
        PhysicsActuationObservation retained;
        {
            auto source = inputFixture(scale);
            const auto selected = source;
            const Terrain terrain{source};
            PhysicsWorld world;
            requireInputs(!world.actuationObservation(), "uninitialized actuation has no invented default observation");
            requireInputs(world.initialize(terrain, source, Vec3{0, 0, 3} * scale), "actuation owner initialized");
            const auto before = world.state();
            const auto value = world.actuationObservation();
            requireInputs(value.has_value(), "initialized actuation is observable");
            retained = *value;
            requireInputs(retained.velocity == before.velocity && retained.actuatorMass == selected.agent.mass
                              && retained.maximumAcceleration == selected.agent.maximumAcceleration
                              && retained.gravityFactor == selected.agent.gravityFactor
                              && retained.inverseMass == 1.F / selected.agent.mass
                              && retained.linearDamping >= 0 && std::isfinite(retained.linearDamping)
                              && retained.maximumLinearVelocity > 0 && std::isfinite(retained.maximumLinearVelocity)
                              && retained.worldGravity.finite() && retained.accumulatedForce == Vec3{},
                          "actuation facts come from the selected actuator and initialized backend");
            source.agent.mass *= 4;
            source.agent.maximumAcceleration *= 2;
            source.agent.gravityFactor = 1;
            requireInputs(sameActuation(retained, *world.actuationObservation()) && sameInputState(before, world.state()),
                          "reading actuation does not advance the body or reread mutable source settings");
            source.agent.mass = 0;
            requireInputs(!world.initialize(terrain, source, {0, 0, 3}), "invalid replacement refuses");
            const auto error = world.error();
            requireInputs(sameActuation(retained, *world.actuationObservation()) && error == world.error(),
                          "actuation observation preserves the admitted inputs and diagnostic after refusal");
            PhysicsWorld moved{std::move(world)};
            requireInputs(sameActuation(retained, *moved.actuationObservation()),
                          "actuation facts follow the single transferred owner");
            requireInputs(moved.step({scale, 0, 0}, 0, selected.timeStep), "observed actuator remains executable");
            requireInputs(moved.actuationObservation()->velocity == moved.state().velocity && retained.velocity == Vec3{},
                          "later observation refreshes actual velocity without changing an earlier value copy");
        }
        const auto pure = prepareVelocityServo(retained.velocity, {}, retained.linearDamping,
                                               retained.maximumAcceleration, retained.actuatorMass, 1.F / 64);
        requireInputs(pure.prepared(), "retained values remain usable after their World is destroyed");
        ++cases;
    }
    std::cout << "actuation_owned_observations=" << cases << " transferred_owners=" << cases << '\n';
}

// Diagnostic free-flight model only: use the backend's documented integration
// order with the real observed parameters. No body/World is captured or advanced
// here; no collision or support certificate is emitted. Tests remain below the
// observed backend speed clamp. Contacts are deliberately checked separately.
inline Vec3 freeActuationVelocity(const PhysicsActuationObservation& observed, Vec3 desired, float dt) {
    const auto force = prepareVelocityServo(observed.velocity, desired, observed.linearDamping,
                                            observed.maximumAcceleration, observed.actuatorMass, dt);
    requireInputs(force.prepared(), "diagnostic force proposal is representable");
    return (observed.velocity + (observed.worldGravity * observed.gravityFactor
                                + (observed.accumulatedForce + force.force) * observed.inverseMass) * dt)
           * (1 - observed.linearDamping * dt);
}

inline float actuationFloatTolerance(Vec3 value) {
    return 64 * std::numeric_limits<float>::epsilon() * std::max(1.F, value.length());
}

inline void freeActuationCase(float scale, float dt, Vec3 axis, float gravity,
                              std::size_t& steps, std::size_t& biases, float& maximumError) {
    auto scenario = inputFixture(scale);
    scenario.agent.gravityFactor = gravity;
    scenario.obstacle.travelDistance = 0;
    const Terrain terrain{scenario};
    PhysicsWorld world;
    requireInputs(world.initialize(terrain, scenario, Vec3{0, 0, 3} * scale), "free-flight body initialized");
    std::size_t tick{};
    for (float speed : {0.F, .25F, -.25F, 0.F}) {
        const auto observed = world.actuationObservation();
        requireInputs(observed.has_value(), "free-flight actuator can be sampled");
        const auto desired = axis * (speed * scale);
        const auto predicted = freeActuationVelocity(*observed, desired, dt);
        requireInputs(predicted.length() < observed->maximumLinearVelocity, "diagnostic stays below the backend speed clamp");
        requireInputs(world.step(desired, static_cast<float>(tick) * dt, dt), "one actual backend step per request");
        const auto actual = world.state();
        const auto error = distance(predicted, actual.velocity);
        maximumError = std::max(maximumError, error);
        requireInputs(actual.terrainContacts == 0 && actual.obstacleContacts == 0
                          && error <= actuationFloatTolerance(predicted),
                      "observed free-flight response agrees with the isolated model within float tolerance");
        if (tick == 0 && gravity > 0) {
            requireInputs(actual.velocity.z < 0 && actual.velocity != desired,
                          "a zero velocity request is not an exact physical hold under gravity");
            ++biases;
        }
        ++steps;
        ++tick;
    }
}

inline void freeActuationContracts() {
    std::size_t steps{};
    std::size_t biases{};
    float maximumError{};
    for (float scale : {.5F, 1.F, 2.F})
        for (float dt : {1.F / 128, 1.F / 64, 1.F / 32})
            for (const auto axis : {Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}})
                for (float sign : {-1.F, 1.F})
                    for (float gravity : {0.F, scale})
                        freeActuationCase(scale, dt, axis * sign, gravity, steps, biases, maximumError);
    std::cout << "actuation_free_steps=" << steps << " gravity_hold_mismatches=" << biases
              << " maximum_velocity_error=" << maximumError << '\n';
}

inline void contactActuationContracts() {
    std::size_t cases{};
    std::size_t mismatches{};
    for (float scale : {.5F, 1.F, 2.F})
        for (float dt : {1.F / 128, 1.F / 64, 1.F / 32})
            for (float halfHeight : {0.F, .5F}) {
                auto scenario = inputFixture(scale);
                scenario.agent.gravityFactor = scale;
                scenario.agent.halfHeight = halfHeight * scale;
                scenario.obstacle.travelDistance = 0;
                const Terrain terrain{scenario};
                PhysicsWorld world;
                requireInputs(world.initialize(terrain, scenario, {0, 0, scenario.agent.radius + scenario.agent.halfHeight}),
                              "contact body initialized at the physical floor");
                bool differs{};
                for (std::size_t tick = 0; tick < 4; ++tick) {
                    const auto observed = world.actuationObservation();
                    requireInputs(observed.has_value(), "contact actuator can be sampled");
                    const auto predicted = freeActuationVelocity(*observed, {}, dt);
                    requireInputs(world.step({}, static_cast<float>(tick) * dt, dt), "real contact response observed");
                    differs = differs || distance(predicted, world.state().velocity) > actuationFloatTolerance(predicted);
                }
                requireInputs(world.state().finite() && world.state().terrainContacts > 0 && differs,
                              "free-flight agreement never certifies the contact response");
                mismatches += differs;
                ++cases;
            }
    std::cout << "actuation_contact_cases=" << cases << " free_model_mismatches=" << mismatches << '\n';
}

inline void worldActuationContracts() {
    actuationOwnershipContracts();
    freeActuationContracts();
    contactActuationContracts();
}

} // namespace rgn::test_lab::test

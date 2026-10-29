#pragma once

#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>
#include <rgn/world/geometry/triangle_soup.h>

#include <array>
#include <cstddef>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <utility>

namespace rgn::test_lab::test {

inline void requireInputs(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}

inline bool sameInputState(const PhysicsState& a, const PhysicsState& b) {
    return a.position == b.position && a.velocity == b.velocity
           && a.obstaclePosition == b.obstaclePosition && a.active == b.active
           && a.obstacleContacts == b.obstacleContacts && a.terrainContacts == b.terrainContacts;
}

inline Scenario inputFixture(float scale) {
    Scenario result;
    result.name = "owned-world-inputs";
    result.timeStep = 1.F / 64;
    result.terrain.resolution = 9;
    result.terrain.cellSize = scale;
    result.terrain.amplitude = 0;
    result.agent.radius = .25F * scale;
    result.agent.halfHeight = .5F * scale;
    result.agent.mass = 2;
    result.agent.maximumAcceleration = 32 * scale;
    result.obstacle.center = Vec3{3, 3, 0} * scale;
    result.obstacle.halfExtents = Vec3{.125F, .125F, .125F} * scale;
    result.obstacle.travelDistance = scale;
    result.obstacle.periodSeconds = 2;
    return result;
}

inline void compareInputJourney(PhysicsWorld& control, PhysicsWorld& subject, float scale, Vec3 axis) {
    constexpr float dt = 1.F / 64;
    requireInputs(sameInputState(control.state(), subject.state()), "initialized input snapshot agrees with control");
    for (std::size_t tick = 0; tick < 16; ++tick) {
        const auto a = control.stepWithReceipt(axis * scale, static_cast<float>(tick) * dt, dt);
        const auto b = subject.stepWithReceipt(axis * scale, static_cast<float>(tick) * dt, dt);
        requireInputs(a.succeeded() && b.succeeded() && a.elapsedSeconds == b.elapsedSeconds
                      && sameInputState(a.observation, b.observation),
                      "owned world inputs preserve the initialized physical response");
    }
}

inline void settingsMutationContracts() {
    using Edit = void (*)(Scenario&);
    const std::array<Edit, 10> edits{
        [](Scenario& s) { s.agent.mass *= 4; },
        [](Scenario& s) { s.agent.maximumAcceleration *= 2; },
        [](Scenario& s) { s.agent.gravityFactor = 1; },
        [](Scenario& s) { s.agent.radius *= 2; },
        [](Scenario& s) { s.obstacle.center.x *= -1; },
        [](Scenario& s) { s.obstacle.halfExtents *= 2; },
        [](Scenario& s) { s.obstacle.travelDistance *= 2; },
        [](Scenario& s) { s.obstacle.periodSeconds *= .5F; },
        [](Scenario& s) { s.obstacle.phaseFraction = .25F; },
        [](Scenario& s) { s.obstacle.travelAxis = {1, 0, 0}; }};
    std::size_t cases{};
    for (float scale : {.5F, 1.F, 2.F})
        for (Vec3 axis : {Vec3{1, 0, 0}, Vec3{0, -1, 0}})
            for (auto edit : edits) {
                const auto original = inputFixture(scale);
                auto source = original;
                const Terrain terrain{original};
                PhysicsWorld control, subject;
                const auto start = Vec3{0, 0, 3} * scale;
                requireInputs(control.initialize(terrain, original, start), "control world initialized");
                requireInputs(subject.initialize(terrain, source, start), "mutation subject initialized");
                edit(source);
                requireInputs(source.valid(), "source mutation remains a valid user configuration");
                compareInputJourney(control, subject, scale, axis);
                ++cases;
            }
    std::cout << "world_input_settings_mutations=" << cases << " compared_steps=" << cases * 16 << '\n';
}

inline void terrainSnapshotContracts() {
    for (float scale : {.5F, 1.F, 2.F}) {
        const auto settings = inputFixture(scale);
        Terrain source{settings};
        const Terrain pinned = source;
        requireInputs(source.samples().data() == pinned.samples().data()
                      && source.geometry().triangles().data() == pinned.geometry().triangles().data(),
                      "terrain views pin samples and geometry without deep copies");
        PhysicsWorld control, subject;
        const auto start = Vec3{0, 0, 3} * scale;
        requireInputs(control.initialize(pinned, settings, start), "pinned control initialized");
        requireInputs(subject.initialize(source, settings, start), "terrain subject initialized");
        auto replacement = settings;
        replacement.terrain.baseHeight = 8 * scale;
        source = Terrain{replacement};
        requireInputs(source.height(0, 0) != pinned.height(0, 0), "source terrain changed independently");
        compareInputJourney(control, subject, scale, {1, 0, 0});
    }
    std::cout << "world_input_terrain_replacements=3 shared_backing_checks=6\n";
}

inline PhysicsWorld expiredInputWorld(float scale) {
    const auto local = inputFixture(scale);
    PhysicsWorld result;
    requireInputs(result.initialize(Terrain{local}, Scenario{local}, Vec3{0, 0, 3} * scale),
                  "temporary input world initialized");
    return result;
}

inline void inputLifetimeContracts() {
    for (float scale : {.5F, 1.F, 2.F}) {
        const auto settings = inputFixture(scale);
        const Terrain terrain{settings};
        PhysicsWorld control;
        requireInputs(control.initialize(terrain, settings, Vec3{0, 0, 3} * scale), "lifetime control initialized");
        auto expired = expiredInputWorld(scale);
        PhysicsWorld transferred{std::move(expired)};
        PhysicsWorld subject;
        subject = std::move(transferred);
        compareInputJourney(control, subject, scale, {0, -1, 0});
        Terrain copy = terrain;
        const Terrain moved{std::move(copy)};
        copy = terrain;
        requireInputs(copy.valid() && moved.valid() && moved.samples().data() == terrain.samples().data(),
                      "terrain transfer preserves its backing and source can be reassigned");
    }
    std::cout << "world_input_expired_sources=3 world_transfers=6 terrain_transfers=3\n";
}

inline void refusedInputContracts() {
    const auto original = inputFixture(1);
    const Terrain terrain{original};
    PhysicsWorld control, subject;
    requireInputs(control.initialize(terrain, original, {0, 0, 3}), "refusal control initialized");
    requireInputs(subject.initialize(terrain, original, {0, 0, 3}), "refusal subject initialized");
    auto invalid = original;
    invalid.agent.mass = 0;
    requireInputs(!subject.initialize(terrain, invalid, {}), "invalid replacement refuses before backend");
    auto degenerate = original;
    degenerate.terrain.cellSize = std::numeric_limits<float>::denorm_min();
    const Terrain backendRejected{degenerate};
    requireInputs(degenerate.valid() && backendRejected.valid(), "degenerate mesh reaches backend validation");
    requireInputs(!subject.initialize(backendRejected, degenerate, {0, 0, 3}),
                  "backend mesh refusal preserves the published world");
    compareInputJourney(control, subject, 1, {1, 0, 0});
    std::cout << "world_input_early_refusals=1 late_mesh_refusals=1 preserved_steps=16\n";
}

inline void admittedInputContracts() {
    for (float scale : {.5F, 1.F, 2.F}) {
        const auto old = inputFixture(scale);
        const Terrain terrain{old};
        PhysicsWorld subject, control;
        requireInputs(subject.initialize(terrain, old, Vec3{0, 0, 3} * scale), "old world initialized");
        requireInputs(subject.step({scale, 0, 0}, 0, old.timeStep), "old world actually advances");
        auto replacement = old;
        replacement.terrain.baseHeight = scale;
        replacement.agent.mass *= 4;
        replacement.agent.maximumAcceleration *= 2;
        replacement.obstacle.center.x *= -1;
        const Terrain next{replacement};
        const auto start = Vec3{0, 0, 5} * scale;
        requireInputs(control.initialize(next, replacement, start), "replacement control initialized");
        requireInputs(subject.initialize(next, replacement, start), "complete replacement admitted");
        requireInputs(subject.error().empty(), "admitted candidate owns a fresh error state");
        compareInputJourney(control, subject, scale, {0, -1, 0});
    }
    std::cout << "world_input_admitted_replacements=3 replaced_steps=48\n";
}

inline void worldInputsContracts() {
    settingsMutationContracts();
    terrainSnapshotContracts();
    inputLifetimeContracts();
    refusedInputContracts();
    admittedInputContracts();
}

} // namespace rgn::test_lab::test

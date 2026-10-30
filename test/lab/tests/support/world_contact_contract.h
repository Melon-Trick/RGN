#pragma once

#include "world_inputs_contract.h"

#include <rgn/test_lab/physics/terrain_contact.h>
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>

#include <cmath>
#include <cstddef>
#include <iostream>
#include <limits>
#include <utility>

namespace rgn::test_lab::test {

inline PhysicsTerrainContactQuery contactQuery(float scale, Vec3 preference = {0, 0, 1}) {
    return {preference, .0001F * scale, .0001F};
}

inline void requireContact(const PhysicsTerrainContactObservation& observed, Vec3 normal) {
    requireInputs(observed.status == PhysicsTerrainContactStatus::overlap && observed.penetration >= 0
                      && observed.position.finite() && observed.normal.finite() && dot(observed.normal, normal) > .99F,
                  "terrain query returns a finite overlap witness with the expected outward normal");
}

inline void contactQueryRefusals() {
    auto source = inputFixture(1);
    const Terrain terrain{source};
    PhysicsWorld world;
    requireInputs(world.terrainContact(contactQuery(1)).status == PhysicsTerrainContactStatus::unavailable,
                  "absent body is not a successful empty contact result");
    requireInputs(world.initialize(terrain, source, {0, 0, .75F}), "contact query owner initialized");
    const auto before = world.state();
    std::size_t cases{};
    for (float value : {0.F, -1.F, std::numeric_limits<float>::infinity(),
                        std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::denorm_min(),
                        std::numeric_limits<float>::max()}) {
        auto invalid = contactQuery(1);
        invalid.collisionTolerance = value;
        requireInputs(!invalid.valid() && world.terrainContact(invalid).status == PhysicsTerrainContactStatus::invalidRequest,
                      "unrepresentable collision precision refuses before dispatch");
        ++cases;
    }
    for (float value : {0.F, -1.F, 1.F, std::numeric_limits<float>::infinity(), std::numeric_limits<float>::quiet_NaN()}) {
        auto invalid = contactQuery(1);
        invalid.penetrationTolerance = value;
        requireInputs(!invalid.valid() && world.terrainContact(invalid).status == PhysicsTerrainContactStatus::invalidRequest,
                      "invalid relative penetration precision refuses before dispatch");
        ++cases;
    }
    for (const auto direction : {Vec3{}, Vec3{std::numeric_limits<float>::quiet_NaN(), 0, 1},
                                 Vec3{0, std::numeric_limits<float>::infinity(), 1}}) {
        auto invalid = contactQuery(1, direction);
        requireInputs(!invalid.valid() && world.terrainContact(invalid).status == PhysicsTerrainContactStatus::invalidRequest,
                      "undefined normal preference refuses before dispatch");
        ++cases;
    }
    requireInputs(sameInputState(before, world.state()), "invalid read-only query never moves or wakes a body");
    auto invalidSource = source;
    invalidSource.agent.mass = 0;
    requireInputs(!world.initialize(terrain, invalidSource, {0, 0, 3}), "replacement refuses");
    const auto diagnostic = world.error();
    requireContact(world.terrainContact(contactQuery(1)), {0, 0, 1});
    requireInputs(world.error() == diagnostic, "read-only contact query preserves the last execution diagnostic");
    std::cout << "terrain_contact_query_refusals=" << cases << " unavailable=1\n";
}

inline void contactGapCase(float scale, float halfHeight, float gap, std::size_t& overlaps, std::size_t& separated) {
    auto source = inputFixture(scale);
    source.agent.halfHeight = halfHeight * scale;
    source.obstacle.travelDistance = 0;
    const Terrain terrain{source};
    PhysicsWorld world;
    requireInputs(world.initialize(terrain, source, {0, 0, source.agent.radius + source.agent.halfHeight + gap * scale}),
                  "gap fixture initialized without contact mutation");
    for (std::size_t tick = 0; tick < 4; ++tick) {
        requireInputs(world.step({}, static_cast<float>(tick) * source.timeStep, source.timeStep), "gap body update succeeds");
        const auto before = world.state();
        const auto result = world.terrainContact(contactQuery(scale));
        requireInputs(sameInputState(before, world.state()), "query does not advance the initialized body");
        if (gap == 0) {
            requireContact(result, {0, 0, 1});
            ++overlaps;
        } else {
            requireInputs(result.status == PhysicsTerrainContactStatus::noOverlap && before.terrainContacts > 0,
                          "speculative cached contacts do not become geometric overlaps");
            ++separated;
        }
    }
}

inline void spatialContactCase(float scale, Vec3 axis, float sign, std::size_t& count) {
    auto source = inputFixture(scale);
    source.obstacle.travelDistance = 0;
    StaticBoxSettings wall;
    wall.center = axis * (sign * scale) + Vec3{0, 0, scale};
    wall.halfExtents = {.5F * scale, .5F * scale, scale};
    source.terrain.staticBoxes.push_back(wall);
    const Terrain terrain{source};
    const auto normal = axis * -sign;
    PhysicsWorld world;
    const auto center = axis * (sign * .3F * scale) + Vec3{0, 0, scale};
    requireInputs(world.initialize(terrain, source, center), "wall-only body initialized");
    requireContact(world.terrainContact(contactQuery(scale, normal)), normal);
    ++count;
    // The same actual pose has floor and wall overlaps. Select by the caller's
    // preferred normal, rather than silently returning the deepest wall contact.
    requireInputs(world.initialize(terrain, source, axis * (sign * .3F * scale) + Vec3{0, 0, .75F * scale}),
                  "corner body initialized");
    requireContact(world.terrainContact(contactQuery(scale)), {0, 0, 1});
    requireContact(world.terrainContact(contactQuery(scale, normal)), normal);
    count += 2;
}

inline void contactGeometryContracts() {
    std::size_t overlaps{}, separated{}, surfaces{};
    for (float scale : {.5F, 1.F, 2.F}) {
        for (float halfHeight : {0.F, .5F})
            for (float gap : {0.F, .00001F, .0005F})
                contactGapCase(scale, halfHeight, gap, overlaps, separated);
        for (const auto axis : {Vec3{1, 0, 0}, Vec3{0, 1, 0}})
            for (float sign : {-1.F, 1.F})
                spatialContactCase(scale, axis, sign, surfaces);
        auto source = inputFixture(scale);
        source.terrain.staticBoxes.push_back({Vec3{0, 0, 2} * scale, Vec3{1, 1, .25F} * scale, {}});
        const Terrain terrain{source};
        PhysicsWorld world;
        requireInputs(world.initialize(terrain, source, {0, 0, 1.1F * scale}), "ceiling-only body initialized");
        requireContact(world.terrainContact(contactQuery(scale, {0, 0, -1})), {0, 0, -1});
        ++surfaces;
    }
    std::cout << "terrain_contact_floor_overlaps=" << overlaps << " speculative_no_overlap=" << separated
              << " surface_witnesses=" << surfaces << '\n';
}

inline void contactSleepContracts() {
    std::size_t sleeping{}, reads{}, replacements{};
    for (float scale : {.5F, 1.F, 2.F})
        for (float halfHeight : {0.F, .5F}) {
            auto source = inputFixture(scale);
            source.agent.halfHeight = halfHeight * scale;
            source.agent.gravityFactor = scale;
            source.obstacle.travelDistance = 0;
            const Terrain terrain{source};
            PhysicsWorld world;
            requireInputs(world.initialize(terrain, source, {0, 0, source.agent.radius + source.agent.halfHeight})
                              && world.allowSleeping(true), "sleeping contact owner initialized");
            std::size_t tick{};
            while (world.state().active && tick < source.maximumSteps) {
                requireInputs(world.step({}, static_cast<float>(tick) * source.timeStep, source.timeStep), "settling update succeeds");
                ++tick;
            }
            requireInputs(!world.state().active && world.state().terrainContacts > 0, "real body reaches solver-owned sleep");
            requireInputs(world.step({}, static_cast<float>(tick) * source.timeStep, source.timeStep), "sleeping cache-removal step succeeds");
            const auto before = world.state();
            const auto saved = world.terrainContact(contactQuery(scale));
            requireContact(saved, {0, 0, 1});
            for (std::size_t query = 0; query < 8; ++query) {
                requireContact(world.terrainContact(contactQuery(scale)), {0, 0, 1});
                requireInputs(sameInputState(before, world.state()), "fresh query preserves sleeping body and event counters");
                ++reads;
            }
            source.terrain.baseHeight = 3 * scale;
            const Terrain replacement{source};
            requireInputs(world.initialize(replacement, source, {0, 0, 3 * scale + source.agent.radius + source.agent.halfHeight}),
                          "new source terrain admitted explicitly");
            PhysicsWorld transferred{std::move(world)};
            const auto current = transferred.terrainContact(contactQuery(scale));
            requireContact(current, {0, 0, 1});
            requireInputs(std::abs(current.position.z - 3 * scale) < .001F * scale
                              && std::abs(saved.position.z) < .001F * scale,
                          "query follows the current retained source while earlier values stay unchanged");
            ++replacements;
            ++sleeping;
        }
    std::cout << "terrain_contact_sleeping_bodies=" << sleeping << " nonmutating_reads=" << reads
              << " source_replacements=" << replacements << '\n';
}

inline void worldContactContracts() {
    contactQueryRefusals();
    contactGeometryContracts();
    contactSleepContracts();
}

} // namespace rgn::test_lab::test

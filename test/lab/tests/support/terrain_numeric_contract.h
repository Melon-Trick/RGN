#pragma once

#include "world_inputs_contract.h"

#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/geometry/box.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>
#include <rgn/world/geometry/triangle_soup.h>

#include <cmath>
#include <cstddef>
#include <iostream>
#include <limits>
#include <vector>

namespace rgn::test_lab::test {

inline Scenario numericTerrain() {
    auto s = inputFixture(1);
    s.terrain.amplitude = 1;
    s.terrain.octaves = 1;
    return s;
}

inline void latticeRangeContracts() {
    std::size_t cases{};
    for (std::size_t resolution : {9U, 17U, 33U})
        for (float cell : {.5F, 1.F, 2.F}) {
            auto s = numericTerrain();
            s.terrain.resolution = resolution;
            s.terrain.cellSize = cell;
            const auto half = static_cast<float>(resolution - 1) * cell * .5F;
            const float boundary = std::ldexp(1.F, 31) / half;
            s.terrain.frequency = std::nextafter(boundary, 0.F);
            requireInputs(Terrain{s}.valid(), "last representable lattice cell remains supported");
            s.terrain.frequency = boundary;
            const Terrain rejected{s};
            requireInputs(s.valid() && !rejected.valid() && rejected.geometry().triangles().empty(),
                          "unrepresentable lattice refuses before publishing geometry");
            s.terrain.amplitude = 0;
            requireInputs(Terrain{s}.valid(), "zero-amplitude noise needs no lattice representation");
            cases += 3;
        }
    auto s = numericTerrain();
    s.terrain.cellSize = std::numeric_limits<float>::max();
    requireInputs(s.valid() && !Terrain{s}.valid(), "overflowing grid extent refuses before coordinate casts");
    std::cout << "terrain_numeric_lattice_cases=" << cases << " extent_refusals=1\n";
}

inline void terrainWeightContracts() {
    std::size_t cases{};
    for (std::size_t octaves : {2U, 4U, 12U}) {
        auto s = numericTerrain();
        s.terrain.amplitude = std::numeric_limits<float>::max();
        s.terrain.persistence = 1;
        s.terrain.octaves = octaves;
        const Terrain invalid{s};
        requireInputs(s.valid() && !invalid.valid() && invalid.geometry().triangles().empty(),
                      "overflowing needed weights never publish a partial field");
        s.terrain.amplitude = 0;
        s.terrain.frequency = std::numeric_limits<float>::max();
        const Terrain flat{s};
        requireInputs(flat.valid() && flat.height(0, 0) == s.terrain.baseHeight,
                      "zero-amplitude field remains defined across unused frequency overflow");
        cases += 2;
    }
    std::cout << "terrain_numeric_weight_cases=" << cases << '\n';
}

inline void derivedBoxContracts() {
    std::size_t cases{};
    for (auto axis : {Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}})
        for (float sign : {-1.F, 1.F}) {
            auto s = numericTerrain();
            const auto largest = std::numeric_limits<float>::max();
            StaticBoxSettings box;
            box.center = axis * (sign * largest);
            box.halfExtents = {largest, largest, largest};
            requireInputs(!box.valid(), "finite box inputs cannot admit overflowing vertices");
            std::vector<Triangle> previous{{{0, 0, 0}, {1, 0, 0}, {0, 1, 0}}};
            appendBoxGeometry(previous, box);
            requireInputs(previous.size() == 1 && previous.front().b == Vec3{1, 0, 0},
                          "refused box leaves caller geometry intact");
            s.terrain.staticBoxes.push_back(box);
            requireInputs(!Terrain{s}.valid(), "terrain uses the shared box admission contract");
            ++cases;
        }
    std::cout << "terrain_numeric_box_refusals=" << cases << '\n';
}

inline void heightQueryContracts() {
    const Terrain terrain{numericTerrain()};
    std::size_t cases{};
    for (float bad : {std::numeric_limits<float>::quiet_NaN(),
                      std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity()}) {
        requireInputs(std::isnan(terrain.height(bad, 0)) && std::isnan(terrain.height(0, bad)),
                      "nonfinite lookup refuses with NaN before an index conversion");
        cases += 2;
    }
    const auto edge = terrain.extent() * .5F;
    const auto largest = std::numeric_limits<float>::max();
    requireInputs(terrain.height(largest, largest) == terrain.height(edge, edge)
                  && terrain.height(-largest, -largest) == terrain.height(-edge, -edge),
                  "finite outside queries preserve clamping at both grid ends");
    std::cout << "terrain_numeric_query_refusals=" << cases << " finite_clamps=2\n";
}

inline void obstacleNumericContracts() {
    auto settings = inputFixture(1);
    settings.obstacle.periodSeconds = std::numeric_limits<float>::min();
    const Terrain terrain{settings};
    PhysicsWorld control, subject;
    requireInputs(control.initialize(terrain, settings, {0, 0, 3}), "numeric obstacle control initialized");
    requireInputs(subject.initialize(terrain, settings, {0, 0, 3}), "numeric obstacle subject initialized");
    const auto before = subject.state();
    const auto refusal = subject.stepWithReceipt({}, std::numeric_limits<float>::max(), settings.timeStep);
    requireInputs(!refusal.completed() && refusal.failure == PhysicsStepFailure::unrepresentableObstacle
                  && refusal.elapsedSeconds == 0 && sameInputState(before, subject.state()),
                  "unrepresentable obstacle proposal cannot mutate or advance the host");
    compareInputJourney(control, subject, 1, {1, 0, 0});
    auto invalid = settings;
    invalid.obstacle.travelAxis = {1, 0, 0};
    invalid.obstacle.center.x = std::numeric_limits<float>::max();
    invalid.obstacle.travelDistance = std::numeric_limits<float>::max();
    invalid.obstacle.phaseFraction = .25F;
    requireInputs(invalid.valid() && !subject.initialize(terrain, invalid, {0, 0, 3}),
                  "overflowing initial target refuses a private world candidate");
    requireInputs(sameInputState(control.state(), subject.state()), "failed target admission retains prior bodies");
    settings.obstacle.travelDistance = 0;
    PhysicsWorld stationary;
    requireInputs(stationary.initialize(terrain, settings, {0, 0, 3}), "stationary obstacle world initialized");
    requireInputs(stationary.step({}, std::numeric_limits<float>::max(), settings.timeStep),
                  "stationary target needs no representable phase");
    std::cout << "terrain_numeric_obstacle_refusals=2 stationary_identity=1 continued_steps=16\n";
}

inline void terrainNumericContracts() {
    latticeRangeContracts();
    terrainWeightContracts();
    derivedBoxContracts();
    heightQueryContracts();
    obstacleNumericContracts();
}

} // namespace rgn::test_lab::test

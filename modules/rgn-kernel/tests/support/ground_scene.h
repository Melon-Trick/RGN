// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement_builder.h>
#include "box_world.h"
#include "tracking_resource.h"
#include "simulation/scene_world.h"
#include "simulation/movement_descriptions.h"
#include <array>

namespace rgn_tests {
using namespace rgn;
using rgn::studio::simulation::Platform;
namespace demo = rgn::studio::simulation::demonstration;
inline void sceneRequire(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
// Fixture configuration and deliberately faulty sampler behavior only.
struct GroundSceneHost final : rgn::studio::simulation::SceneWorld {
    std::function<void(WorkContext&)> onSample;
    SearchSourceStatus sampling{SearchSourceStatus::ready};
    bool variants{}, ignoreStop{};
    GroundSceneHost()
        : SceneWorld({{1}, {7, 1}, {0, -10, 0}, {.2, .5, .2}, true, 0, 20},
                     {{0, 4, -2, 2}, {5, 8, -2, 2}, {13, 17, -2, 2}}) {
        physics.obstacles.push_back(*Aabb::fromCorners({4.1, -.5, -3}, {4.9, 1.5, 3}));
    }
    SearchSourceStatus sample(const GroundMesh& mesh,
                              std::uint32_t polygon,
                              Vec3 point,
                              GroundStateSink& sink,
                              WorkContext& context) override {
        if (onSample)
            onSample(context);
        if (!variants && !ignoreStop) {
            const auto result = SceneWorld::sample(mesh, polygon, point, sink, context);
            return result == SearchSourceStatus::ready ? sampling : result;
        }
        if (!context.work.consume(1))
            return SearchSourceStatus::workLimit;
        const auto world = mesh.frame().toWorld(point);
        if (!world)
            return SearchSourceStatus::numericRange;
        for (std::size_t i = 0; i < platforms.size(); ++i) {
            if (!context.work.consume(1))
                return SearchSourceStatus::workLimit;
            const auto& p = platforms[i];
            if (world->x < p.x0 || world->x > p.x1 || world->z < p.z0 || world->z > p.z1)
                continue;
            MovementState state{{world->x, plane(), world->z}, {}, MovementSupport{i + 1}, 0};
            if (!sink.offer(state) && !ignoreStop)
                return SearchSourceStatus::invalid;
            if (variants) {
                state.velocity = {1, 0, 0};
                if (!sink.offer(state) && !ignoreStop)
                    return SearchSourceStatus::invalid;
            }
        }
        return sampling;
    }
};
struct GroundScene {
    rgn_tests::TrackingResource memory;
    GroundSceneHost host;
    std::unique_ptr<GroundMesh> mesh;
    std::array<double, 1> walkTimes{1}, jumpTimes{1.5}, dashTimes{1};
    std::array<MovementChoice, 3> choices;
    double scale;
    Vec3 origin;
    GroundScene(double scale = 1, Vec3 origin = {}, bool reordered = false)
        : choices{
              {{MovementBuilder(demo::walking({8 * scale, 40 * scale, 2 * scale, 5}, {.5, 0, 0}))
                    .build({10, 1})
                    .model,
                2 * scale,
                walkTimes},
               {MovementBuilder(
                    demo::jumping(
                        {12 * scale, 50 * scale, 3 * scale, 5}, {1, 3, 2}, 12 * scale, 12 * scale))
                    .build({11, 1})
                    .model,
                3 * scale,
                jumpTimes},
               {MovementBuilder(demo::dashing({30 * scale, 100 * scale, 7 * scale, 5}, {1, 7, 1}))
                    .build({12, 1})
                    .model,
                7 * scale,
                dashTimes}}},
          scale(scale), origin(origin) {
        host.physics.shape =
            studio::simulation::BodyBoxes(host.physics.shape.envelope().maximum() * scale);
        host.physics.field = host.physics.field * scale;
        for (auto& obstacle : host.physics.obstacles)
            obstacle = *Aabb::fromCorners(obstacle.minimum() * scale + origin,
                                          obstacle.maximum() * scale + origin);
        for (auto& p : host.platforms)
            p = {p.x0 * scale + origin.x,
                 p.x1 * scale + origin.x,
                 p.z0 * scale + origin.z,
                 p.z1 * scale + origin.z};
        std::vector<Triangle> geometry;
        for (const auto& p : host.platforms) {
            geometry.push_back(
                {{p.x0, -.5 * scale, p.z0}, {p.x0, -.5 * scale, p.z1}, {p.x1, -.5 * scale, p.z1}});
            geometry.push_back(
                {{p.x0, -.5 * scale, p.z0}, {p.x1, -.5 * scale, p.z1}, {p.x1, -.5 * scale, p.z0}});
        }
        if (reordered)
            std::reverse(geometry.begin(), geometry.end());
        WorkBudget work(20000000);
        RecastGroundBuilder builder;
        auto build =
            builder.build({geometry,
                           {origin, GroundUpAxis::positiveY},
                           *Aabb::fromCorners(Vec3{-1, -1, -3} * scale, Vec3{18, 5, 3} * scale),
                           {20, 1}},
                          {.25 * scale,
                           .125 * scale,
                           scale,
                           .2 * scale,
                           .25 * scale,
                           45,
                           1.3F,
                           12,
                           0,
                           0,
                           6,
                           .00001 * scale},
                          {1 << 24, 1 << 22, 1 << 20},
                          work,
                          memory);
        sceneRequire(build.status == GroundBuildStatus::built && bool(build.mesh),
                     "fixture Ground build");
        mesh = std::move(build.mesh);
    }
    GroundMovementBuild build(WorkBudget& work,
                              GroundMovementLimits limits = {1000, 1 << 22},
                              GroundMovementSettings settings = {.75, 1}) {
        return buildGroundMovementSource(
            *mesh, host, choices, {1}, settings, limits, {30, 1}, work, memory);
    }
};
} // namespace rgn_tests

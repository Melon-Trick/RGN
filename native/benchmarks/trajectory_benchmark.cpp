#include <beyond_the_stars/navigation/navigation.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_corridor.h>
#include <beyond_the_stars/navigation/trajectory/motion_plan.h>

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <ratio>

int main() {
    using namespace beyond_the_stars;
    const auto volume =
        Volume::empty({{0.0F, 0.0F, 0.0F}, {64.0F, 64.0F, 8.0F}}, {0.5F, 0.0F, 4'000'000});
    if (!volume)
        return EXIT_FAILURE;

    Path path;
    for (int index = 0; index < 16; ++index) {
        path.points.push_back(
            {{1.0F + static_cast<float>(index) * 4.0F, index % 2 == 0 ? 16.0F : 48.0F, 4.0F}});
    }
    NavigationTrajectorySettings settings;
    settings.agentRadius = 0.4F;
    settings.maximumChordLength = 0.5F;
    settings.maximumCurveDeviation = 0.025F;

    constexpr std::size_t iterationCount = 100;
    std::size_t sampleCount{};
    float checksum{};
    const auto begin = std::chrono::steady_clock::now();
    for (std::size_t iteration = 0; iteration < iterationCount; ++iteration) {
        auto trajectory = NavigationTrajectory::build(path, *volume.volume, settings);
        if (!trajectory)
            return EXIT_FAILURE;
        sampleCount += trajectory.trajectory->sampleCount();
        for (std::size_t sample = 0; sample < 64; ++sample) {
            const auto selected =
                trajectory.trajectory->sampleNormalized(static_cast<float>(sample) / 63.0F);
            if (selected)
                checksum += selected->position.x + selected->curvature;
        }
    }
    const auto elapsed =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - begin);
    std::cout << "iterations=" << iterationCount << '\n'
              << "build_and_sample_ms=" << elapsed.count() << '\n'
              << "mean_samples=" << static_cast<double>(sampleCount) / iterationCount << '\n'
              << "checksum=" << checksum << '\n';
    if (sampleCount == 0 || checksum == 0.0F)
        return EXIT_FAILURE;

    // A tessellated open sheet stresses certification independently of Ground build/query time.
    // This is not a Minecraft replay or a millions-of-input-triangles benchmark.
    auto corridor = std::make_shared<NavigationCorridorSnapshot>();
    corridor->domain = navigation_domains::ground;
    corridor->source = 1;
    corridor->bakedAgentRadius = 0.4F;
    corridor->bakedAgentHeight = 2.0F;
    for (int y = 0; y < 8; ++y) {
        for (int x = 0; x < 8; ++x) {
            const float x0 = static_cast<float>(x) * 8.0F;
            const float y0 = static_cast<float>(y) * 8.0F;
            const auto v = corridor->vertices.size();
            const auto t = corridor->triangles.size();
            corridor->vertices.insert(
                corridor->vertices.end(),
                {{x0, y0, 0}, {x0 + 8, y0, 0}, {x0 + 8, y0 + 8, 0}, {x0, y0 + 8, 0}});
            corridor->triangles.push_back({v, v + 1, v + 2});
            corridor->triangles.push_back({v, v + 2, v + 3});
            corridor->cells.push_back({corridor->cells.size() + 1, v, 4, 4, t, 2, false});
        }
    }
    Path groundPath = path;
    for (auto& point : groundPath.points)
        point.position.z = 0;
    groundPath.topology.push_back({0, groundPath.points.size() - 1, corridor});
    constexpr std::size_t groundIterations = 20;
    double groundMilliseconds{};
    std::size_t certified{};
    for (std::size_t iteration = 0; iteration < groundIterations; ++iteration) {
        const auto started = std::chrono::steady_clock::now();
        const auto plan = MotionPlan::buildGround(groundPath, 0.4F, 1.8F);
        groundMilliseconds +=
            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started)
                .count();
        if (plan.status() != MotionPlanStatus::certifiedGround || !plan.trajectory())
            return EXIT_FAILURE;
        for (std::size_t index = 0; index < 64; ++index) {
            const auto sample =
                plan.trajectory()->sampleNormalized(static_cast<float>(index) / 63.0F);
            if (!sample || !plan.constraint()->contains(sample->position))
                return EXIT_FAILURE;
        }
        ++certified;
    }
    std::cout << "ground_certified_plans=" << certified << '\n'
              << "ground_mean_build_ms=" << groundMilliseconds / groundIterations << '\n'
              << "ground_corridor_triangles=" << corridor->triangles.size() << '\n'
              << "ground_corridor_bytes=" << corridor->storageBytes() << '\n';
    return certified == groundIterations ? EXIT_SUCCESS : EXIT_FAILURE;
}

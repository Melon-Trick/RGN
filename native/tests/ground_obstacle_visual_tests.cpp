#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_runtime.h>
#include <beyond_the_stars/engine/navigation_engine_settings.h>
#include <beyond_the_stars/engine/streaming/ground/ground_navigation_stream.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>

#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <thread>

#include "ground_path_evidence.h"

namespace {
using namespace beyond_the_stars;

void check(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}

void waitMaintenance(NavigationEngine& engine) {
    const auto submitted = engine.runtimeStats().submittedJobs;
    const auto deadline = ground_test::Clock::now() + std::chrono::seconds(5);
    for (;;) {
        const auto state = engine.runtimeStats();
        if (state.completedJobs >= submitted && state.runningJobs == 0 && state.queuedJobs == 0)
            return;
        check(ground_test::Clock::now() < deadline, "maintenance watchdog");
        std::this_thread::yield();
    }
}

// Capture the exact generation and retained corridor used by the asserted query. Failed queries
// export an empty path, never the previous route still owned by the agent. All export is optional.
void scenario(const std::filesystem::path& directory, bool margin) {
    NavigationEngineSettings settings;
    settings.workerCount = 1;
    settings.temporaryObstacles.geometryPadding = margin ? 4.0F : 0.1F;
    NavigationEngine engine(settings);
    const float lowerY = margin ? 28.0F : 0.0F;
    const TriangleSoup floor({{{0, lowerY, 0}, {32, 32, 0}, {0, 32, 0}},
                              {{0, lowerY, 0}, {32, lowerY, 0}, {32, 32, 0}}});
    const Aabb bounds{{0, 0, -1}, {32, 32, 4}};
    GroundBuildSettings build;
    build.maximumGeneratedLinks = 0;
    GroundStreamingSettings streaming;
    streaming.tileSize = 32;
    streaming.coarseCellScale = 1;
    streaming.asynchronousRefinement = false;
    const auto began = ground_test::Clock::now();
    const auto region = engine.buildGroundStream(floor, bounds, build, streaming);
    double operationMs = ground_test::elapsedMs(began);
    const auto agent = engine.createAgent();
    check(region && agent, "visual fixture build failed");
    const Vec3 start{3, margin ? 30.0F : 16.0F, 0}, goal{29, start.y, 0};
    NavigationTemporaryObstacleObservation obstacle{
        1,
        {{14, margin ? 32.25F : -1.0F, 0}, {18, margin ? 34.0F : 33.0F, 3}},
        0,
        settings.temporaryObstacles.stationarySeconds};
    NavigationRequestSettings query;
    query.pathfinding.search.allowPartial = false;
    const std::string name = margin ? "margin" : "wall";
    std::ofstream manifest;
    if (!directory.empty()) {
        manifest.open(directory / (name + ".json"));
        manifest << std::setprecision(std::numeric_limits<float>::max_digits10)
                 << "{\"scenario\":\"" << name
                 << "\",\"padding\":" << settings.temporaryObstacles.geometryPadding
                 << ",\"frames\":[";
    }
    std::uint64_t previousRevision{};
    for (int phase = 0; phase < 6; ++phase) {
        const auto operation = ground_test::Clock::now();
        if (phase == 1)
            check(engine.observeTemporaryObstacle(obstacle)
                      == NavigationTemporaryObstacleState::integrated,
                  "obstacle was not integrated");
        if (phase == 2)
            check(static_cast<bool>(engine.synchronizeGroundStream(
                      region.region, floor, bounds, build, streaming)),
                  "synchronization failed");
        if (phase == 3) {
            auto limited = streaming;
            limited.maximumInputTriangles = 2;
            const auto result =
                engine.synchronizeGroundStream(region.region, floor, bounds, build, limited);
            check(!result && result.status == GroundStreamingStatus::budgetExceeded,
                  "combined capture must refuse the low budget");
        }
        if (phase == 4) {
            obstacle.bounds.min.x += 36;
            obstacle.bounds.max.x += 36;
            static_cast<void>(engine.observeTemporaryObstacle(obstacle));
        }
        if (phase == 5)
            check(engine.removeTemporaryObstacle(obstacle.id), "obstacle removal failed");
        waitMaintenance(engine);
        if (phase != 0)
            operationMs = ground_test::elapsedMs(operation);
        const auto state = engine.groundStreamState(region.region);
        check(state.has_value(), "missing stream state");
        if (phase == 2 || phase == 3)
            check(state->revision == previousRevision,
                  "unchanged/refused update changed the generation");
        previousRevision = state->revision;
        const bool expected = phase == 0 || phase >= 4;
        const auto queryStart = ground_test::Clock::now();
        const auto result = engine.navigate(*agent, start, goal, query);
        const double queryMs = ground_test::elapsedMs(queryStart);
        check(expected ? static_cast<bool>(result)
                       : !result && result.pathStatus == PathStatus::noPath,
              "visual query differs from expected occupancy");
        Path path;
        if (result) {
            const auto route = engine.route(*agent);
            check(route && !route->path.points.empty(), "successful route is missing");
            path = route->path;
            check(ground_test::selectedActionsMatch(path), "invalid retained corridor");
        }
        const auto debug = engine.captureGroundDebug(region.region);
        check(debug.has_value(), "missing native navmesh");
        if (!directory.empty()) {
            const std::string file = name + "-" + std::to_string(phase) + ".json";
            ground_test::writeEvidence((directory / file).string(),
                                       floor.triangles(),
                                       {},
                                       path,
                                       streaming.tileSize,
                                       debug->polygons,
                                       {0, operationMs, 0, queryMs});
            const auto point = [&](Vec3 p) {
                manifest << '[' << p.x << ',' << p.y << ',' << p.z << ']';
            };
            if (phase != 0)
                manifest << ',';
            manifest << "{\"file\":\"" << file << "\",\"clear\":" << (expected ? "true" : "false")
                     << ",\"obstacle\":" << (phase > 0 && phase < 5 ? "true" : "false")
                     << ",\"revision\":" << state->revision
                     << ",\"tiles\":" << state->activeTileCount << ",\"start\":";
            point(start);
            manifest << ",\"goal\":";
            point(goal);
            manifest << ",\"raw\":[";
            point(obstacle.bounds.min);
            manifest << ',';
            point(obstacle.bounds.max);
            manifest << "]}";
        }
        const auto reverse = engine.navigate(*agent, goal, start, query);
        check(expected ? static_cast<bool>(reverse)
                       : !reverse && reverse.pathStatus == PathStatus::noPath,
              "reverse visual query differs from expected occupancy");
    }
    if (!directory.empty()) {
        manifest << "]}\n";
        check(static_cast<bool>(manifest), "cannot write visual manifest");
    }
}
} // namespace

int main(int argc, char** argv) {
    try {
        check(argc <= 2, "expected optional existing export directory");
        const auto directory = argc == 2 ? std::filesystem::path(argv[1]) : std::filesystem::path{};
        scenario(directory, false);
        scenario(directory, true);
        std::cout << "24 directional queries and 4 revision checks passed\n";
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return EXIT_FAILURE;
    }
}

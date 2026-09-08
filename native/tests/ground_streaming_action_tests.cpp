#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/navigation/navigation.h>

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include "ground_path_evidence.h"

namespace {
using namespace beyond_the_stars;

bool scenario(int kind, bool rotated, bool negative, const std::string& evidence) {
    const float offset = negative ? -32.0F : 0.0F;
    const bool gap = kind == 0 || kind == 3;
    const auto point = [&](float x, float y, float z) {
        return Vec3{offset + (rotated ? y : x), offset + (rotated ? x : y), z};
    };
    const auto geometry = [&](bool edited) {
        std::vector<Triangle> triangles;
        for (int x = 0; x < 48; ++x) {
            for (int y = 0; y < 24; ++y) {
                if ((gap && x >= 15 && x < 17) || (edited && x == 40 && y == 20))
                    continue;
                const float height = !gap && x >= 16 ? 1.0F : 0.0F;
                const float a = static_cast<float>(x);
                const float b = static_cast<float>(y);
                const auto v0 = point(a, b, height);
                const auto v1 = point(a + 1, b, height);
                const auto v2 = point(a + 1, b + 1, height);
                const auto v3 = point(a, b + 1, height);
                triangles.push_back(rotated ? Triangle{v0, v2, v1} : Triangle{v0, v1, v2});
                triangles.push_back(rotated ? Triangle{v0, v3, v2} : Triangle{v0, v2, v3});
            }
        }
        return triangles;
    };
    GroundBuildSettings build;
    build.cellSize = 0.25F;
    build.cellHeight = 0.1F;
    build.agentRadius = 0.3F;
    build.minimumRegionSize = 1;
    build.mergedRegionSize = 4;
    build.maximumGeneratedLinks = kind == 3 ? 0 : 8192;
    build.maximumJumpRise = kind == 2 ? build.maximumClimb : 1.25F;
    build.maximumJumpDistance = 4;
    build.maximumFallDistance = 3;
    GroundStreamingSettings settings;
    settings.tileSize = 16;
    settings.tileBorder = 2;
    settings.coarseCellScale = 2;
    GroundNavigationProvider mono;
    GroundNavigationStream stream;
    const Aabb bounds{point(0, 0, -1), point(48, 24, 4)};
    for (int phase = 0; phase < 2; ++phase) {
        const auto triangles = geometry(phase != 0);
        const TriangleSoup mesh(triangles);
        ground_test::Timings timings;
        auto started = ground_test::Clock::now();
        const auto built = mono.build(mesh, bounds, build);
        timings.referenceBuildMs = ground_test::elapsedMs(started);
        started = ground_test::Clock::now();
        const auto update = stream.synchronize(mesh, bounds, build, settings);
        stream.waitForRefinement();
        timings.streamBuildMs = ground_test::elapsedMs(started);
        if (!built || !update || stream.lastRefinementStatus() != GroundStreamingStatus::success
            || (phase != 0 && update.rebuiltTileCount >= update.activeTileCount)) {
            std::cerr << "action seam build/local edit failed: " << update.message << '\n';
            return false;
        }
        const auto warm = stream.synchronize(mesh, bounds, build, settings);
        if (!warm || warm.rebuiltTileCount != 0) {
            std::cerr << "unchanged action halo rebuilt tiles: " << warm.rebuiltTileCount << " "
                      << warm.message << '\n';
            return false;
        }
        for (int reverse = 0; reverse < 2; ++reverse) {
            Vec3 start = point(2, 3, 0);
            Vec3 goal = point(46, 3, gap ? 0.0F : 1.0F);
            if (reverse != 0)
                std::swap(start, goal);
            started = ground_test::Clock::now();
            const auto expected = mono.findPath(start, goal);
            timings.referenceQueryMs = ground_test::elapsedMs(started);
            started = ground_test::Clock::now();
            const auto actual = stream.findPath(start, goal);
            timings.streamQueryMs = ground_test::elapsedMs(started);
            const bool reachable = kind != 3 && (kind != 2 || reverse != 0);
            const bool passed =
                reachable
                    ? expected && actual && expected.path.discontinuities.size() == 1
                          && actual.path.discontinuities.size() == 1
                          && ground_test::selectedActionsMatch(actual.path)
                    : expected.status == PathStatus::noPath && actual.status == PathStatus::noPath;
            if (passed && reachable) {
                MultiDomainPathResult route;
                route.query = actual;
                route.segments = {
                    {1, navigation_domains::ground, 0, actual.path.points.size() - 1}};
                const auto plan =
                    MotionPlan::buildRoute(route, build.agentRadius, build.agentHeight);
                const auto& action = actual.path.discontinuities.front();
                std::size_t departures{};
                for (std::size_t i = 0; i < plan.segmentCount(); ++i) {
                    const auto* departure = plan.departure(i);
                    if (!departure || !departure->providerLink)
                        continue;
                    ++departures;
                    const auto before = plan.segmentRange(i);
                    const auto after = plan.segmentRange(i + 1);
                    if (departure->providerLink->source != action.source
                        || departure->providerLink->reference != action.reference
                        || departure->providerLink->takeoff
                               != actual.path.points[action.entryPathPoint].position
                        || departure->providerLink->landing
                               != actual.path.points[action.exitPathPoint].position
                        || !before || before->lastPathPoint != action.entryPathPoint || !after
                        || after->firstPathPoint != action.exitPathPoint) {
                        std::cerr << "streamed MotionPlan action identity/endpoints mismatch\n";
                        return false;
                    }
                }
                // Failed surface-union fitting may retain several local leaves. Only physical
                // action count and exact execution boundaries are fixed by this regression.
                if (plan.status() != MotionPlanStatus::composite || departures != 1) {
                    std::cerr << "streamed action was lost during MotionPlan construction\n";
                    return false;
                }
                if (!evidence.empty() && kind < 2 && !rotated && !negative)
                    ground_test::writeEvidence(evidence + "-kind" + std::to_string(kind) + "-phase"
                                                   + std::to_string(phase) + "-reverse"
                                                   + std::to_string(reverse) + ".json",
                                               triangles,
                                               expected.path,
                                               actual.path,
                                               settings.tileSize,
                                               stream.debugSnapshot().polygons,
                                               timings);
            }
            if (!passed) {
                std::cerr << "action seam kind=" << kind << " rotated=" << rotated
                          << " negative=" << negative << " phase=" << phase
                          << " reverse=" << reverse << " mono=" << static_cast<int>(expected.status)
                          << " stream=" << static_cast<int>(actual.status)
                          << " actions=" << actual.path.discontinuities.size()
                          << " reason=" << actual.message << '\n';
                return false;
            }
        }
        if (kind == 0 && !rotated && !negative) {
            auto limited = settings;
            limited.maximumInputTriangles = triangles.size();
            limited.maximumTriangleReferences = triangles.size();
            const auto revision = stream.revision();
            const auto refused = stream.synchronize(mesh, bounds, build, limited);
            const auto retained = stream.findPath(point(2, 3, 0), point(46, 3, 0));
            if (refused.status != GroundStreamingStatus::budgetExceeded
                || stream.revision() != revision || !retained
                || retained.path.discontinuities.size() != 1
                || !ground_test::selectedActionsMatch(retained.path)) {
                std::cerr << "action halo budget rollback failed: " << refused.message << '\n';
                return false;
            }
        }
    }
    return true;
}
} // namespace

int main(int argc, char** argv) {
    const std::string evidence = argc == 2 ? argv[1] : "";
    bool ok = true;
    for (int kind = 0; kind < 4; ++kind)
        for (const bool rotated : {false, true})
            for (const bool negative : {false, true})
                ok &= scenario(kind, rotated, negative, evidence);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}

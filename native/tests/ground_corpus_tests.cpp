#include <beyond_the_stars/navigation/navigation.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <exception>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <random>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "../../tools/scene/obj_mesh.h"
#include "coordination_path_support.h"
#include "ground_path_evidence.h"
#include "ground_path_support.h"

namespace {
using namespace beyond_the_stars;

using bts_scene::readObj;

// The borrowed provider outlives this synchronous batch; production users retain an owning handle.
void verifyBatch(INavigationProvider& source,
                 const std::vector<std::pair<Vec3, Vec3>>& pairs,
                 std::span<const Triangle> triangles,
                 const std::string& evidence) {
    std::ofstream report;
    if (!evidence.empty()) {
        report.open(evidence + ".csv");
        if (!report)
            throw std::runtime_error("cannot open congestion evidence");
        report << "case,start_x,start_y,start_z,goal_x,goal_y,goal_z,baseline_cost,status,cost,"
                  "expanded,query_ms\n";
        report << std::setprecision(std::numeric_limits<float>::max_digits10);
    }
    std::size_t caseIndex{};
    const auto verify = [&](Vec3 start, Vec3 goal) {
        const auto id = caseIndex++;
        return coordination_test::verifyCongestion(
            source,
            start,
            goal,
            [&](const PathResult& baseline, const PathResult& actual, double elapsed) {
                if (evidence.empty())
                    return;
                report << id << ',' << start.x << ',' << start.y << ',' << start.z << ',' << goal.x
                       << ',' << goal.y << ',' << goal.z << ',' << baseline.path.cost << ','
                       << static_cast<unsigned>(actual.status) << ',' << actual.path.cost << ','
                       << actual.path.expandedNodes << ',' << elapsed << '\n';
                ground_test::Timings times;
                times.streamQueryMs = elapsed;
                const std::array endpoints{start, goal};
                ground_test::writeEvidence(evidence + "-" + std::to_string(id) + ".json",
                                           triangles,
                                           baseline.path,
                                           actual.path,
                                           16,
                                           {},
                                           times,
                                           endpoints);
            });
    };
    std::size_t checked{};
    for (const auto& [start, goal] : pairs) {
        checked += verify(start, goal) ? 1U : 0U;
        checked += verify(goal, start) ? 1U : 0U;
        if (checked >= 8)
            break;
    }
    if (checked == 0)
        throw std::runtime_error("external congestion routes unavailable");
    std::cout << "congestion_arrivals=" << checked << '\n';
    const auto provider = std::shared_ptr<const INavigationProvider>(&source, [](const auto*) {});
    NavigationEngine observerEngine;
    if (!observerEngine.registerProvider(provider))
        throw std::runtime_error("external observation provider registration");
    NavigationAgentSettings observationSettings;
    observationSettings.body.radius = 0;
    observationSettings.observation.noLocomotion = true;
    observationSettings.observation.replanOnDeviation = true;
    const auto observer = observerEngine.createAgent(observationSettings);
    if (!observer)
        throw std::runtime_error("external observation agent registration");
    std::size_t observedRoutes = 0;
    for (const auto& pair : pairs) {
        for (bool reverse : {false, true}) {
            const Vec3 from = reverse ? pair.second : pair.first;
            const Vec3 to = reverse ? pair.first : pair.second;
            if (!observerEngine.navigate(*observer, from, to))
                continue;
            const auto route = observerEngine.route(*observer);
            if (!route || route->path.points.empty() || observerEngine.motionPlan(*observer))
                throw std::runtime_error("external observer must retain only its route");
            MovementState state;
            for (const auto& point : route->path.points) {
                state.position = point.position;
                const auto frame = observerEngine.update(*observer, state, .05F);
                if (frame.movement.valid || frame.traversal
                    || observerEngine.pendingAction(*observer)
                    || frame.state == NavigationEngineAgentState::failed
                    || frame.state == NavigationEngineAgentState::awaitingPath)
                    throw std::runtime_error(
                        "external route observation emitted motion or lost its trace");
            }
            if (observerEngine.status(*observer).state != NavigationEngineAgentState::succeeded) {
                std::cerr << "observer endpoint projection=" << distance(state.position, to)
                          << " remaining="
                          << observerEngine.status(*observer).progress.referenceRemainingDistance
                          << '\n';
                throw std::runtime_error("external route observation did not observe arrival");
            }
            ++observedRoutes;
        }
        if (observedRoutes >= 8)
            break;
    }
    if (observedRoutes == 0)
        throw std::runtime_error("external observation routes unavailable");
    std::cout << "observation_routes=" << observedRoutes << '\n';

    NavigationPathBatch batch(provider,
                              NavigationPathBatchSettings{}.queries(pairs.size() * 2).workers(2));
    QueryOptions options;
    options.search.allowPartial = false;
    for (const auto& [start, goal] : pairs) {
        if (!batch.add(start, goal, options) || !batch.add(goal, start, options))
            throw std::runtime_error("corpus batch admission failed");
    }
    if (!batch.execute())
        throw std::runtime_error("corpus batch execution failed");
    for (std::size_t i = 0; i < batch.size(); ++i) {
        const auto& [a, b] = pairs[i / 2];
        const auto single = source.findPath(i % 2 ? b : a, i % 2 ? a : b, options);
        const auto* result = batch.result(i);
        if (!result || result->status != single.status || result->path.length != single.path.length
            || result->path.cost != single.path.cost
            || result->path.points.size() != single.path.points.size()
            || result->path.discontinuities.size() != single.path.discontinuities.size()
            || result->path.topology.size() != single.path.topology.size())
            throw std::runtime_error("corpus batch differs from single query");
        for (std::size_t j = 0; j < single.path.points.size(); ++j)
            if (single.path.points[j].position != result->path.points[j].position)
                throw std::runtime_error("corpus batch changed route geometry");
    }
}

bool wellFormed(const Path& path) {
    if (path.points.empty() || !std::isfinite(path.length) || path.length < 0)
        return false;
    for (const auto& point : path.points)
        if (!point.position.finite())
            return false;
    for (const auto& span : path.topology)
        if (!span.geometry.valid() || span.firstPathPoint > span.lastPathPoint
            || span.lastPathPoint >= path.points.size())
            return false;
    for (const auto& action : path.discontinuities)
        if (!action.valid(path.points.size()))
            return false;
    return !path.topology.empty() && ground_test::selectedActionsMatch(path);
}

struct Counts {
    std::size_t queries{};
    std::size_t referenceSuccess{};
    std::size_t lostRoutes{};
    std::size_t extraRoutes{};
    std::size_t actionDifferences{};
    std::size_t malformedRoutes{};
    std::size_t unsupportedOrigins{};
    std::size_t checkedPoints{};
    std::size_t unsupportedPoints{};
    std::size_t queryErrors{};
    float maximumLengthRatio{1};
};

void compare(GroundNavigationProvider& reference,
             GroundNavigationStream& stream,
             Vec3 start,
             Vec3 goal,
             Counts& counts,
             std::span<const Triangle> triangles,
             const std::string& evidence,
             ground_test::Timings timings,
             bool auditSupport = false) {
    QueryOptions options;
    options.search.allowPartial = false;
    auto started = ground_test::Clock::now();
    const auto expected = reference.findPath(start, goal, options);
    timings.referenceQueryMs = ground_test::elapsedMs(started);
    started = ground_test::Clock::now();
    const auto actual = stream.findPath(start, goal, options);
    timings.streamQueryMs = ground_test::elapsedMs(started);
    const auto capture = [&] {
        ground_test::writeEvidence(evidence,
                                   triangles,
                                   expected.path,
                                   actual.path,
                                   16,
                                   stream.debugSnapshot().polygons,
                                   timings,
                                   std::array{start, goal});
    };
    if (!evidence.empty() && expected && actual)
        if (!auditSupport
            || (counts.unsupportedPoints == 0
                && (ground_test::unsupportedPathPoints(expected.path) != 0
                    || ground_test::unsupportedPathPoints(actual.path) != 0)))
            capture();
    if (auditSupport && !evidence.empty() && !expected && actual)
        capture();
    if (auditSupport && !expected && actual) {
        const auto emit = [](const char* name, Vec3 point) {
            std::cerr << ' ' << name << '=' << point.x << ',' << point.y << ',' << point.z;
        };
        std::cerr << std::setprecision(9) << "extra_capture=" << evidence;
        emit("requested_start", start);
        emit("requested_goal", goal);
        emit("actual_start", actual.path.points.front().position);
        emit("actual_goal", actual.path.points.back().position);
        for (const auto& [name, point] :
             {std::pair{"reference_start", start}, {"reference_goal", goal}}) {
            const auto projection = reference.estimatePath(point, point, options);
            if (projection.status == PathStatus::success)
                emit(name, projection.endpoint);
        }
        std::cerr << '\n';
    }
    if (auditSupport && counts.unsupportedPoints == 0) {
        for (const auto& [name, result] :
             {std::pair{"reference", &expected}, {"streamed", &actual}}) {
            if (!*result)
                continue;
            std::size_t reported{};
            for (std::size_t index = 0; index < result->path.points.size() && reported < 8;
                 ++index) {
                if (ground_test::supportedPathPoint(result->path, index))
                    continue;
                ++reported;
                const Vec3 point = result->path.points[index].position;
                std::cerr << std::setprecision(9) << "unsupported_sample=" << name
                          << " capture=" << evidence << " index=" << index
                          << " position=" << point.x << ',' << point.y << ',' << point.z << '\n';
            }
        }
    }
    ++counts.queries;
    const bool reached = expected.status == PathStatus::success;
    const bool streamed = actual.status == PathStatus::success;
    counts.referenceSuccess += static_cast<std::size_t>(reached);
    counts.lostRoutes += static_cast<std::size_t>(reached && !streamed);
    counts.extraRoutes += static_cast<std::size_t>(!reached && streamed);
    counts.queryErrors += static_cast<std::size_t>(
        (expected.status != PathStatus::success && expected.status != PathStatus::noPath)
        || (actual.status != PathStatus::success && actual.status != PathStatus::noPath));
    if (reached && !streamed && counts.lostRoutes <= 8)
        std::cerr << "lost route start=" << start.x << ',' << start.y << ',' << start.z
                  << " goal=" << goal.x << ',' << goal.y << ',' << goal.z
                  << " reason=" << actual.message << '\n';
    if (!reached && streamed && counts.extraRoutes <= 8)
        std::cerr << "extra route start=" << start.x << ',' << start.y << ',' << start.z
                  << " goal=" << goal.x << ',' << goal.y << ',' << goal.z
                  << " reference_reason=" << expected.message << '\n';
    counts.malformedRoutes += static_cast<std::size_t>(reached && !wellFormed(expected.path));
    counts.malformedRoutes += static_cast<std::size_t>(streamed && !wellFormed(actual.path));
    counts.unsupportedOrigins +=
        static_cast<std::size_t>(reached && !ground_test::supportedPathPoint(expected.path, 0));
    counts.unsupportedOrigins +=
        static_cast<std::size_t>(streamed && !ground_test::supportedPathPoint(actual.path, 0));
    if (reached) {
        counts.checkedPoints += expected.path.points.size();
        counts.unsupportedPoints += ground_test::unsupportedPathPoints(expected.path);
    }
    if (streamed) {
        counts.checkedPoints += actual.path.points.size();
        counts.unsupportedPoints += ground_test::unsupportedPathPoints(actual.path);
    }
    if (reached && streamed) {
        counts.actionDifferences += static_cast<std::size_t>(expected.path.discontinuities.size()
                                                             != actual.path.discontinuities.size());
        if (expected.path.length > 1)
            counts.maximumLengthRatio =
                std::max(counts.maximumLengthRatio, actual.path.length / expected.path.length);
    }
}

bool run(const std::string& filename,
         std::size_t queryPairs,
         bool links,
         std::mt19937::result_type seed,
         const std::string& evidence,
         bool auditSupport,
         bool auditMotion = false) {
    auto mesh = readObj(filename);
    GroundBuildSettings build;
    build.cellSize = 0.3F;
    build.cellHeight = 0.2F;
    build.agentRadius = 0.6F;
    build.agentHeight = 2;
    build.maximumClimb = 0.9F;
    build.maximumJumpRise = 1.25F;
    build.maximumJumpDistance = 4;
    build.maximumFallDistance = 3;
    build.minimumRegionSize = 8;
    build.mergedRegionSize = 20;
    build.maximumGeneratedLinks = links ? 8'192U : 0U;
    build.maximumCellCount = 16'000'000;
    build.maximumPathPolygons = 8'192;
    build.maximumStraightPathPoints = 8'192;
    GroundStreamingSettings settings;
    settings.tileSize = 16;
    settings.tileBorder = 2;
    settings.maximumTiles = 4'096;
    settings.coarseCellScale = 2;
    settings.asynchronousRefinement = true;
    GroundNavigationProvider reference;
    GroundNavigationStream stream;
    std::vector<std::pair<Vec3, Vec3>> queries;
    Vec3 editCenter;
    bool ok = true;
    for (int phase = 0; phase < 2; ++phase) {
        std::size_t removed{};
        if (phase == 1) {
            removed = std::erase_if(mesh.triangles, [&](const Triangle& triangle) {
                const Vec3 center = (triangle.a + triangle.b + triangle.c) * (1.0F / 3.0F);
                return std::abs(center.x - editCenter.x) < 3
                       && std::abs(center.y - editCenter.y) < 3;
            });
            if (removed == 0 || mesh.triangles.empty())
                throw std::runtime_error("local edit must remove a nonempty part of the corpus");
        }
        const TriangleSoup geometry(mesh.triangles);
        ground_test::Timings timings;
        auto started = ground_test::Clock::now();
        const auto built = reference.build(geometry, mesh.bounds, build);
        timings.referenceBuildMs = ground_test::elapsedMs(started);
        started = ground_test::Clock::now();
        const auto published = stream.synchronize(geometry, mesh.bounds, build, settings);
        stream.waitForRefinement();
        timings.streamBuildMs = ground_test::elapsedMs(started);
        if (!built || !published || stream.lastRefinementStatus() != GroundStreamingStatus::success)
            throw std::runtime_error("corpus build/refinement failed: " + built.message + " "
                                     + published.message);
        if (phase == 0) {
            std::vector<Vec3> centers;
            for (const auto& polygon : reference.debugSnapshot().polygons) {
                Vec3 center;
                for (std::size_t index = 0; index < polygon.vertexCount; ++index)
                    center = center + polygon.vertices[index];
                centers.push_back(center * (1.0F / static_cast<float>(polygon.vertexCount)));
            }
            if (centers.size() < 2)
                throw std::runtime_error("corpus must produce multiple navigable polygons");
            editCenter = centers[centers.size() / 2];
            std::mt19937 random(seed);
            for (std::size_t query = 0; query < queryPairs; ++query) {
                const auto start = centers[random() % centers.size()];
                const auto goal = centers[random() % centers.size()];
                queries.emplace_back(start, goal);
            }
        } else if (published.rebuiltTileCount >= published.activeTileCount) {
            throw std::runtime_error("local corpus edit rebuilt the complete stream");
        }
        if (auditMotion) {
            const auto& [start, goal] = queries.back();
            if (!coordination_test::verifyCongestion(reference, start, goal, {}, true)
                || !coordination_test::verifyCongestion(reference, goal, start, {}, true))
                throw std::runtime_error("required projected physical route unavailable");
            std::cout << "projected_motion_arrivals=2 phase=" << phase << '\n';
        }
        const auto congestionPrefix =
            evidence.empty() ? "" : evidence + "-congestion-phase" + std::to_string(phase);
        verifyBatch(reference,
                    queries,
                    mesh.triangles,
                    congestionPrefix.empty() ? "" : congestionPrefix + "-monolithic");
        verifyBatch(stream,
                    queries,
                    mesh.triangles,
                    congestionPrefix.empty() ? "" : congestionPrefix + "-streaming");
        Counts counts;
        std::size_t index{};
        for (const auto& [start, goal] : queries) {
            const auto file = (!evidence.empty() && (index == 0 || index == 13))
                                      || (auditSupport && !evidence.empty())
                                  ? evidence + "-phase" + std::to_string(phase) + "-query"
                                        + std::to_string(index) + ".json"
                                  : "";
            compare(reference,
                    stream,
                    start,
                    goal,
                    counts,
                    mesh.triangles,
                    file,
                    timings,
                    auditSupport);
            if (auditSupport)
                compare(reference,
                        stream,
                        goal,
                        start,
                        counts,
                        mesh.triangles,
                        file.empty() ? "" : file + "-reverse.json",
                        timings,
                        true);
            else
                compare(reference, stream, goal, start, counts, mesh.triangles, "", timings);
            ++index;
        }
        std::cout << "mesh=" << filename << " phase=" << phase << " links=" << links
                  << " seed=" << seed << " triangles=" << mesh.triangles.size()
                  << " removed=" << removed << " tiles=" << published.activeTileCount
                  << " rebuilt=" << published.rebuiltTileCount << " queries=" << counts.queries
                  << " reference_success=" << counts.referenceSuccess
                  << " lost_routes=" << counts.lostRoutes << " extra_routes=" << counts.extraRoutes
                  << " action_differences=" << counts.actionDifferences
                  << " malformed_routes=" << counts.malformedRoutes
                  << " unsupported_origins=" << counts.unsupportedOrigins
                  << " checked_points=" << counts.checkedPoints
                  << " unsupported_points=" << counts.unsupportedPoints
                  << " query_errors=" << counts.queryErrors
                  << " max_length_ratio=" << counts.maximumLengthRatio << '\n'
                  << std::flush;
        // A success in the monolithic oracle establishes reachability to preserve. Extra routes
        // and length/action differences remain explicit audit results, not an equivalence claim.
        ok &= counts.referenceSuccess > 0 && counts.lostRoutes == 0 && counts.malformedRoutes == 0
              && counts.unsupportedOrigins == 0 && counts.queryErrors == 0;
        // Strict discrete support is an opt-in audit, not a swept-body certificate. Existing
        // connectors may fall outside the adjacent span ranges; retain these findings explicitly.
        if (auditSupport)
            ok &= counts.unsupportedPoints == 0;
    }
    return ok;
}
} // namespace

int main(int argc, char** argv) {
    try {
        if (argc < 2 || argc > 7
            || (argc == 7 && std::string(argv[6]) != "--audit-support"
                && std::string(argv[6]) != "--audit-motion"))
            throw std::runtime_error(
                "expected OBJ path, optional query-pair count, links/walk, "
                "seed, evidence output prefix and --audit-support/--audit-motion");
        const auto count = argc >= 3 ? std::stoull(argv[2]) : 64ULL;
        const std::string mode = argc >= 4 ? argv[3] : "walk";
        const auto seed = argc >= 5 ? std::stoull(argv[4]) : 42ULL;
        if (count == 0 || count > 4'096 || (mode != "links" && mode != "walk")
            || seed > std::mt19937::max())
            throw std::runtime_error("invalid corpus arguments");
        return run(argv[1],
                   static_cast<std::size_t>(count),
                   mode == "links",
                   static_cast<std::mt19937::result_type>(seed),
                   argc >= 6 ? argv[5] : "",
                   argc == 7 && std::string(argv[6]) == "--audit-support",
                   argc == 7 && std::string(argv[6]) == "--audit-motion")
                   ? EXIT_SUCCESS
                   : EXIT_FAILURE;
    } catch (const std::exception& failure) {
        std::cerr << failure.what() << '\n';
        return EXIT_FAILURE;
    }
}

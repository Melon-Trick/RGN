#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_query_policy.h>
#include <beyond_the_stars/planning/incremental/navigation_provider_graph.h>
#include <beyond_the_stars/planning/incremental/navigation_provider_routes.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <iostream>
#include <memory>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "../../tools/scene/obj_mesh.h"
#include "beyond_the_stars/navigation/foundation/navigation_topology.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/planning/core/query_options.h"
#include "beyond_the_stars/planning/incremental/navigation_incremental_routes.h"
#include "beyond_the_stars/world/topology/navigation_connectivity_graph.h"
#include "ground_path_evidence.h"
#include "ground_path_support.h"

using namespace beyond_the_stars;
namespace {
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
std::vector<Triangle> floorMesh(bool edited, bool links) {
    std::vector<Triangle> triangles;
    for (int x = 0; x < 24; ++x)
        for (int y = 0; y < 16; ++y) {
            if (links ? x >= 11 && x < 13 : x >= 9 && x < 14 && y < 12 && (edited || y > 3))
                continue;
            const float z = links && x >= 13 ? .8F : 0.F;
            const Vec3 a{static_cast<float>(x), static_cast<float>(y), z};
            const auto b = a + Vec3{1, 0, 0}, c = a + Vec3{1, 1, 0}, d = a + Vec3{0, 1, 0};
            triangles.push_back({a, b, c});
            triangles.push_back({a, c, d});
        }
    return triangles;
}
void policyContracts() {
    auto provider = std::make_shared<GroundNavigationProvider>();
    GroundBuildSettings settings;
    settings.maximumGeneratedLinks = 0;
    settings.minimumRegionSize = 1;
    require(static_cast<bool>(provider->build(
                TriangleSoup(floorMesh(false, false)), {{0, 0, -1}, {24, 16, 3}}, settings)),
            "policy fixture build");
    const auto polygon = provider->debugSnapshot().polygons.front();
    Vec3 start{};
    for (std::size_t i = 0; i < polygon.vertexCount; ++i)
        start = start + polygon.vertices[i];
    start = start / static_cast<float>(polygon.vertexCount);
    const auto goal = start * .9F + polygon.vertices[0] * .1F;
    QueryOptions query;
    query.search.algorithm = SearchAlgorithm::dijkstra;
    query.search.allowPartial = false;
    query.traversal.fixedTraversalCost = 2;
    NavigationProviderRoutes retained(provider);
    for (float value : {0.F, 7.F}) {
        auto policy = std::make_shared<NavigationQueryCallbacks>();
        policy->traversalCost([value](const auto&) { return value; });
        query.policies.generic = policy;
        const auto ordinary = provider->findPath(start, goal, query);
        const auto actual = retained.find(start, goal, query);
        require(ordinary.status == PathStatus::success && actual.status == PathStatus::success
                    && ordinary.path.cost == value && actual.path.cost == value,
                "fine Ground same-polygon cost must preserve the host override, including zero");
        if (value == 0) {
            const auto crossing = retained.find({2, 2, 0}, {22, 14, 0}, query);
            require(crossing.status == PathStatus::success && crossing.path.cost == 0,
                    "host edge override includes configured fixed costs");
        }
    }
    auto reject = std::make_shared<NavigationQueryCallbacks>();
    reject->filter([](const auto&) { return false; });
    query.policies.generic = reject;
    require(retained.find(start, goal, query).status != PathStatus::success,
            "retained geometry cannot bypass host filtering");
    query.policies.generic.reset();
    query.execution.memoryBudget = std::make_shared<RetainedMemoryBudget>(1);
    retained.clear();
    const auto refusedCapture = provider->captureRoutingGraph(query, {});
    require(refusedCapture.status == PathStatus::budgetExceeded && !refusedCapture.graph
                && query.execution.memoryBudget->used() == 0,
            "direct fine Ground capture refuses atomically without throwing");
    require(retained.find(start, goal, query).status == PathStatus::budgetExceeded
                && query.execution.memoryBudget->used() == 0,
            "fine Ground capture refuses and releases its memory budget");
    query.execution.memoryBudget = std::make_shared<RetainedMemoryBudget>(1024 * 1024);
    require(retained.find(start, goal, query).status == PathStatus::success
                && query.execution.memoryBudget->used() > 0,
            "fine Ground capture remains charged while retained");
    retained.clear();
    require(query.execution.memoryBudget->used() == 0, "clearing releases fine Ground buffers");
    query.execution.memoryBudget.reset();
    query.traversal.agentRadius = settings.agentRadius + 1;
    require(retained.find(start, goal, query).status == PathStatus::invalidRequest,
            "retained Ground must reject a body larger than its bake");
}
void run(const std::filesystem::path& corpus,
         bool links,
         const std::filesystem::path& evidence = {}) {
    std::vector<Triangle> original;
    Aabb bounds{{0, 0, -1}, {24, 16, 4}};
    if (!corpus.empty()) {
        auto mesh = bts_scene::readObj(corpus);
        original = std::move(mesh.triangles);
        bounds = mesh.bounds;
    }
    GroundBuildSettings bake;
    bake.cellSize = .3F;
    bake.cellHeight = .2F;
    bake.agentRadius = corpus.empty() ? .3F : .6F;
    bake.maximumClimb = corpus.empty() ? .3F : .9F;
    bake.minimumRegionSize = 1;
    bake.mergedRegionSize = 4;
    bake.maximumGeneratedLinks = links ? 1024 : 0;
    bake.maximumJumpRise = 1.25F;
    bake.maximumJumpDistance = 4;
    bake.maximumFallDistance = 3;
    QueryOptions query;
    query.search.algorithm = SearchAlgorithm::dijkstra;
    query.search.allowPartial = false;
    query.traversal.agentRadius = .3F;
    std::size_t checked{}, successful{}, actions{}, repaired{};
    for (const auto algorithm : {IncrementalAlgorithm::reverseLpa, IncrementalAlgorithm::dStarLite})
        for (const bool flow : {false, true}) {
            auto provider = std::make_shared<GroundNavigationProvider>();
            const auto settings = NavigationIncrementalSettings{}.strategy(algorithm);
            std::vector<std::unique_ptr<NavigationProviderRoutes>> contexts;
            std::vector<std::pair<Vec3, Vec3>> pairs;
            Vec3 edit{};
            std::shared_ptr<const NavigationProviderGraph> previous;
            NavigationRoute previousRoute;
            Vec3 previousStart{}, previousGoal{};
            std::uint64_t revision{};
            for (const bool edited : {false, true}) {
                auto triangles = corpus.empty() ? floorMesh(edited, links) : original;
                if (edited && !corpus.empty()) {
                    const auto removed = std::erase_if(triangles, [&](const auto& triangle) {
                        const auto c = (triangle.a + triangle.b + triangle.c) / 3.F;
                        return std::abs(c.x - edit.x) < 2 && std::abs(c.y - edit.y) < 2;
                    });
                    require(removed > 0, "external edit must remove geometry");
                }
                const auto built = provider->build(TriangleSoup(triangles), bounds, bake);
                require(static_cast<bool>(built), "Ground retained fixture build");
                require(provider->revision() > revision, "Ground publication revision advances");
                revision = provider->revision();
                const auto capture = provider->captureRoutingGraph(query, settings);
                require(capture.status == PathStatus::success && capture.graph,
                        "fine Ground graph capture");
                NavigationConnectivityGraph fresh;
                require(fresh.rebuild(capture.graph->nodes(),
                                      capture.graph->portals(),
                                      ConnectivityCostMode::explicitCost),
                        "reference fine graph");
                if (!edited) {
                    if (corpus.empty()) {
                        for (float y : {2.F, 6.F, 10.F, 14.F})
                            pairs.push_back({{2, y, 0}, {22, y, links ? .8F : 0.F}});
                    } else {
                        std::vector<Vec3> points;
                        for (const auto& polygon : provider->debugSnapshot().polygons) {
                            Vec3 c{};
                            for (std::size_t i = 0; i < polygon.vertexCount; ++i)
                                c = c + polygon.vertices[i];
                            points.push_back(c / static_cast<float>(polygon.vertexCount));
                        }
                        require(points.size() > 8, "external corpus has navigable polygons");
                        edit = points[points.size() / 2];
                        // Replaying terrain edits requires identical corpus endpoints.
                        // NOLINTNEXTLINE(bugprone-random-generator-seed)
                        std::mt19937 random(42);
                        for (int i = 0; i < 12; ++i)
                            pairs.push_back({points[random() % points.size()],
                                             points[random() % points.size()]});
                    }
                } else if (previous) {
                    require(
                        previous->materialize(previousStart, previousGoal, previousRoute, 0, query)
                                .status
                            == PathStatus::success,
                        "captured old mesh survives provider rebuild");
                }
                if (contexts.empty())
                    for (std::size_t i = 0; i < pairs.size() * 2; ++i)
                        contexts.push_back(
                            std::make_unique<NavigationProviderRoutes>(provider, settings, flow));
                std::size_t requestIndex{};
                for (const auto& pair : pairs)
                    for (const bool reverse : {false, true}) {
                        const auto start = reverse ? pair.second : pair.first,
                                   goal = reverse ? pair.first : pair.second;
                        auto& retained = contexts[requestIndex++];
                        const auto ordinary = provider->findPath(start, goal, query);
                        const auto actual = retained->find(start, goal, query);
                        ++checked;
                        repaired += edited && retained->info().reusedNodes > 0 ? 1U : 0U;
                        if (ordinary.status == PathStatus::success
                            && actual.status != PathStatus::success) {
                            std::cerr << "retained refusal: " << actual.message
                                      << " edited=" << edited << '\n';
                            require(false, "fine Ground route must preserve ordinary reachability");
                        }
                        const auto a = capture.graph->project(start, query),
                                   b = capture.graph->project(goal, query);
                        if (!a || !b)
                            continue;
                        const auto reference = fresh.route(*a, *b);
                        if (actual.status != PathStatus::success)
                            continue;
                        require(reference.valid(),
                                "successful retained route has a reference route");
                        ++successful;
                        actions += actual.path.discontinuities.size();
                        require(ground_test::selectedActionsMatch(actual.path),
                                "retained action identities and endpoints");
                        if (ground_test::unsupportedPathPoints(actual.path) != 0) {
                            ground_test::writeEvidence("ground-incremental-failure.json",
                                                       triangles,
                                                       ordinary.path,
                                                       actual.path,
                                                       16,
                                                       provider->debugSnapshot().polygons,
                                                       {},
                                                       std::array{start, goal});
                            for (std::size_t index = 0; index < actual.path.points.size(); ++index)
                                if (!ground_test::supportedPathPoint(actual.path, index)) {
                                    const auto p = actual.path.points[index].position;
                                    std::cerr << "unsupported point=" << index
                                              << " position=" << p.x << ',' << p.y << ',' << p.z
                                              << " ordinary="
                                              << ground_test::unsupportedPathPoints(ordinary.path)
                                              << '\n';
                                    break;
                                }
                        }
                        require(ground_test::unsupportedPathPoints(actual.path) == 0,
                                "retained detailed surface points");
                        if (!evidence.empty() && !edited && !flow
                            && algorithm == IncrementalAlgorithm::reverseLpa) {
                            std::filesystem::create_directories(evidence);
                            ground_test::writeEvidence(
                                (evidence / ("route-" + std::to_string(requestIndex) + ".json"))
                                    .string(),
                                triangles,
                                ordinary.path,
                                actual.path,
                                16,
                                provider->debugSnapshot().polygons,
                                {},
                                std::array{start, goal});
                        }
                        const auto field = retained->field(goal, query);
                        const auto entry =
                            std::ranges::find(field.entries, *a, &NavigationFlowEntry::node);
                        require(field.info.status == PathStatus::success
                                    && entry != field.entries.end() && entry->reachable
                                    && std::abs(entry->cost
                                                - static_cast<double>(reference.estimatedCost))
                                           < .001
                                                 * static_cast<double>(
                                                     std::max(1.F, reference.estimatedCost)),
                                "retained polygon field matches fresh directed graph Dijkstra");
                        if (!edited && !previous) {
                            previous = capture.graph;
                            previousRoute = reference;
                            previousStart = start;
                            previousGoal = goal;
                        }
                    }
            }
        }
    std::cout << "checked=" << checked << " successful=" << successful
              << " action_occurrences=" << actions << " repairs=" << repaired << '\n';
    require(successful >= (corpus.empty() ? 64U : 32U),
            "campaign must exercise reachable routes across both publications");
    if (links)
        require(actions > 0 && repaired > 0,
                "link fixture must cross actions and reuse unchanged polygon identities");
}
} // namespace
int main(int argc, char** argv) {
    try {
        policyContracts();
        if (argc == 1) {
            run({}, false);
            run({}, true);
        } else
            run(argv[1],
                false,
                argc > 2 ? std::filesystem::path(argv[2]) : std::filesystem::path{});
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

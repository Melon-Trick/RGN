#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/planning/core/navigation_query_policy.h>
#include <rgn/planning/core/query_waypoint_proposals.h>
#include <rgn/planning/incremental/navigation_provider_graph.h>
#include <rgn/planning/incremental/navigation_provider_routes.h>
#include <rgn/world/geometry/triangle_soup.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <functional>
#include <iostream>
#include <memory>
#include <optional>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "../../tools/scene/obj_mesh.h"
#include "ground_path_evidence.h"
#include "ground_path_support.h"
#include "rgn/navigation/foundation/navigation_topology.h"
#include "rgn/navigation/foundation/navigation_types.h"
#include "rgn/planning/core/navigation_pathing_types.h"
#include "rgn/planning/core/query_options.h"
#include "rgn/planning/incremental/navigation_incremental_routes.h"
#include "rgn/world/topology/navigation_connectivity_graph.h"

using namespace rgn;
namespace {
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
class WaypointObstacle final : public NavigationQueryPolicy,
                               public query_detail::QueryWaypointProposals {
public:
    Aabb patch;
    Vec3 center;
    float scale;
    mutable bool refining{};
    bool filterPortals{true};
    std::function<void()> onLeg;
    WaypointObstacle(Vec3 origin, float unit)
        : patch{origin - Vec3{unit, unit, 2 * unit}, origin + Vec3{unit, unit, 2 * unit}},
          center(origin), scale(unit) {}
    QueryPolicyOperations operations() const noexcept override {
        return queryPolicyOperation(QueryPolicyOperation::filter);
    }
    float evaluate(const QueryPolicyContext& context) const override {
        if (refining && onLeg)
            onLeg();
        if (!filterPortals && context.fromReference && context.toReference)
            return 1.F;
        return intersectSegmentAabb(context.from, context.to, patch).hit ? 0.F : 1.F;
    }
    std::size_t size() const noexcept override {
        return 2;
    }
    std::optional<query_detail::QueryWaypointProposal>
    proposal(const QueryPolicyContext&, std::size_t index) const noexcept override {
        if (index >= size())
            return std::nullopt;
        refining = true;
        const float side = index ? -2 * scale : 2 * scale;
        return query_detail::QueryWaypointProposal{
            {center + Vec3{-2 * scale, side, 0}, center + Vec3{2 * scale, side, 0}}};
    }
};
std::shared_ptr<GroundNavigationProvider>
waypointFloor(float scale, Vec3 center = {}, bool divided = false) {
    auto provider = std::make_shared<GroundNavigationProvider>();
    const float extent = 20 * scale;
    const Vec3 a = center + Vec3{-extent, -extent, 0}, b = center + Vec3{extent, -extent, 0},
               c = center + Vec3{extent, extent, 0}, d = center + Vec3{-extent, extent, 0};
    GroundBuildSettings build;
    build.agentRadius = .2F * scale;
    build.agentHeight = scale;
    build.cellSize = .2F * scale;
    build.cellHeight = .1F * scale;
    build.minimumRegionSize = 1;
    build.maximumGeneratedLinks = 0;
    build.maximumEdgeLength = (divided ? 4.F : 100.F) * scale;
    if (divided)
        build.maximumVerticesPerPolygon = 3;
    require(static_cast<bool>(provider->build(
                TriangleSoup({{a, b, c}, {a, c, d}}),
                {center - Vec3{extent, extent, scale}, center + Vec3{extent, extent, 3 * scale}},
                build)),
            "waypoint floor build");
    return provider;
}
QueryOptions waypointQuery(float scale, const std::shared_ptr<WaypointObstacle>& policy) {
    QueryOptions options;
    options.search.algorithm = SearchAlgorithm::dijkstra;
    options.search.allowPartial = false;
    options.traversal.agentRadius = .2F * scale;
    options.customPolicy(policy);
    return options;
}
void waypointMaterialization() {
    std::size_t checked{};
    for (float scale : {.5F, 1.F, 2.F})
        for (unsigned turn = 0; turn < 4; ++turn) {
            const Vec3 center{16 * scale, -8 * scale, 0};
            auto provider = waypointFloor(scale, center);
            Vec3 delta{6 * scale, 0, 0};
            for (unsigned i = 0; i < turn; ++i)
                delta = {-delta.y, delta.x, delta.z};
            for (bool reverse : {false, true})
                for (bool flow : {false, true})
                    for (auto algorithm :
                         {IncrementalAlgorithm::reverseLpa, IncrementalAlgorithm::dStarLite}) {
                        const auto start = center + delta * (reverse ? 1.F : -1.F);
                        const auto goal = center - delta * (reverse ? 1.F : -1.F);
                        auto policy = std::make_shared<WaypointObstacle>(center, scale);
                        const auto options = waypointQuery(scale, policy);
                        const auto direct = provider->findPath(start, goal, options);
                        NavigationProviderRoutes retained(
                            provider, NavigationIncrementalSettings{}.strategy(algorithm), flow);
                        const auto result = retained.find(start, goal, options);
                        require(direct.status == PathStatus::success
                                    && result.status == PathStatus::success
                                    && result.path.expandedNodes == retained.info().expandedNodes,
                                "retained materialization refines policy-rejected geometry under "
                                "the original graph expansion grant");
                        require(result.path.points.size() > 2 && std::isfinite(result.path.cost),
                                "complete finite waypoint path");
                        for (std::size_t i = 1; i < result.path.points.size(); ++i)
                            require(!intersectSegmentAabb(result.path.points[i - 1].position,
                                                          result.path.points[i].position,
                                                          policy->patch)
                                         .hit,
                                    "every composed segment obeys the original closed filter");
                        ++checked;
                    }
        }
    require(checked == 96, "waypoint transform/direction/solver/flow coverage");
}
void waypointRefusals() {
    auto provider = waypointFloor(1);
    const Vec3 start{-6, 0, 0}, goal{6, 0, 0};
    for (bool flow : {false, true}) {
        auto policy = std::make_shared<WaypointObstacle>(Vec3{}, 1);
        auto options = waypointQuery(1, policy);
        options.postProcessing.corridor(1);
        NavigationProviderRoutes retained(provider, {}, flow);
        auto result = retained.find(start, goal, options);
        require(result.status == PathStatus::budgetExceeded && result.path.points.empty(),
                "composition keeps the total cell cap and publishes no prefix");
        options.postProcessing.corridor(4096);
        auto cancelled = std::make_shared<std::atomic_bool>(false);
        options.execution.cancellationFlag = cancelled;
        policy->refining = false;
        policy->onLeg = [&] { cancelled->store(true); };
        result = retained.find(start, goal, options);
        require(result.status == PathStatus::cancelled && result.path.points.empty(),
                "cancellation during a waypoint leg refuses the full route");
        cancelled->store(false);
        policy->refining = false;
        policy->onLeg = [] { throw std::runtime_error("waypoint callback failure"); };
        result = retained.find(start, goal, options);
        require(result.status == PathStatus::invalidRequest && result.path.points.empty(),
                "a waypoint callback exception cannot publish the earlier feasible prefix");
        policy->onLeg = {};
        policy->refining = false;
        result = retained.find(start, goal, options);
        require(result.status == PathStatus::success,
                "retained state stays reusable after rejected waypoint execution");
    }
    auto budget = std::make_shared<RetainedMemoryBudget>(2 * 1024 * 1024);
    auto policy = std::make_shared<WaypointObstacle>(Vec3{}, 1);
    auto options = waypointQuery(1, policy);
    options.execution.memoryBudget = budget;
    NavigationProviderRoutes retained(provider, NavigationIncrementalSettings{}.memory(budget));
    {
        const auto result = retained.find(start, goal, options);
        require(result.status == PathStatus::success && budget->used() > 0,
                "refinement uses the original admitted graph and shared memory owner");
    }
    retained.clear();
    require(budget->used() == 0, "refinement and graph storage retire under their shared owner");
    bool rebuilt{};
    policy->refining = false;
    policy->onLeg = [&] {
        if (!rebuilt) {
            rebuilt = true;
            const std::vector<Triangle> triangles{{{-20, -20, 0}, {20, -20, 0}, {20, 20, 0}},
                                                  {{-20, -20, 0}, {20, 20, 0}, {-20, 20, 0}}};
            GroundBuildSettings build;
            build.maximumGeneratedLinks = 0;
            build.minimumRegionSize = 1;
            require(static_cast<bool>(provider->build(
                        TriangleSoup(triangles), {{-20, -20, -1}, {20, 20, 3}}, build)),
                    "reentrant source replacement fixture");
        }
    };
    const auto stale = retained.find(start, goal, options);
    require(rebuilt && stale.status == PathStatus::staleVolume && stale.path.points.empty(),
            "provider publication changes during refinement cannot escape the owner guard");
    retained.clear();
    require(budget->used() == 0, "stale refinement has no retained prefix after clear");
}
void waypointCorridors() {
    std::size_t multiCell{};
    for (float scale : {.5F, 1.F, 2.F}) {
        auto provider = waypointFloor(scale, {}, true);
        auto policy = std::make_shared<WaypointObstacle>(Vec3{}, scale);
        // Keep graph portals available; reject only the reconstructed continuous
        // segments. Both contexts are part of the immutable callback contract.
        policy->filterPortals = false;
        const auto options = waypointQuery(scale, policy);
        const auto capture = provider->captureRoutingGraph(options, {});
        require(capture.graph && capture.status == PathStatus::success,
                "divided waypoint graph capture");
        NavigationConnectivityGraph graph;
        require(graph.rebuild(capture.graph->nodes(),
                              capture.graph->portals(),
                              ConnectivityCostMode::explicitCost),
                "captured directed corridor fixture");
        for (const auto delta : {Vec3{6 * scale, 0, 0}, Vec3{0, 6 * scale, 0}})
            for (bool reverse : {false, true}) {
                const auto start = delta * (reverse ? 1.F : -1.F), goal = start * -1.F;
                const auto from = capture.graph->project(start, options),
                           to = capture.graph->project(goal, options);
                require(from && to, "divided corridor endpoints");
                const auto route = graph.route(*from, *to);
                require(route.valid(), "directed corridor route");
                multiCell += route.nodes.size() > 1 ? 1U : 0U;
                const auto result = capture.graph->materialize(start, goal, route, 0, options);
                require(result.status == PathStatus::success && result.path.expandedNodes == 0,
                        "waypoint legs use contiguous captured corridor spans without search");
                for (std::size_t i = 1; i < result.path.points.size(); ++i)
                    require(!intersectSegmentAabb(result.path.points[i - 1].position,
                                                  result.path.points[i].position,
                                                  policy->patch)
                                 .hit,
                            "multi-cell waypoint route keeps the continuous filter");
            }
    }
    require(multiCell > 0, "waypoint slicing must exercise nonempty portal spans");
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
        auto mesh = rgn_scene::readObj(corpus);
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
        waypointMaterialization();
        waypointRefusals();
        waypointCorridors();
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

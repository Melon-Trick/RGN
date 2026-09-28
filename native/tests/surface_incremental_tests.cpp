#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/surface/surface_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_query_policy.h>
#include <beyond_the_stars/planning/incremental/navigation_provider_graph.h>
#include <beyond_the_stars/planning/incremental/navigation_provider_routes.h>
#include <beyond_the_stars/test/surface_fixture.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../tools/scene/obj_mesh.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/planning/core/query_options.h"
#include "beyond_the_stars/planning/incremental/navigation_incremental_routes.h"
#include "beyond_the_stars/world/geometry/triangle_soup.h"
#include "beyond_the_stars/world/topology/navigation_connectivity_graph.h"

using namespace beyond_the_stars;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
QueryOptions options() {
    QueryOptions result;
    result.search.algorithm = SearchAlgorithm::dijkstra;
    result.search.allowPartial = false;
    return result;
}
void contracts() {
    auto provider = std::make_shared<SurfaceNavigationProvider>();
    require(static_cast<bool>(provider->build(test::makeFloorWallCeiling())), "fold fixture");
    // Interior endpoints keep the projected goal patch unambiguous under renumbering.
    const Vec3 start{.6F, .5F, 0}, goal{1.6F, .5F, 2};
    auto query = options();
    for (const auto algorithm : {IncrementalAlgorithm::reverseLpa, IncrementalAlgorithm::dStarLite})
        for (bool flow : {false, true}) {
            NavigationProviderRoutes routes(
                provider, NavigationIncrementalSettings{}.strategy(algorithm), flow);
            const auto result = routes.find(start, goal, query);
            require(result.status == PathStatus::success
                        && std::abs(result.path.length - std::sqrt(26.F)) < .001F,
                    "retained floor-wall-ceiling must unfold its intrinsic path");
            for (std::size_t i = 1; i < result.path.points.size(); ++i)
                for (int j = 0; j <= 20; ++j)
                    require(provider
                                ->project(lerp(result.path.points[i - 1].position,
                                               result.path.points[i].position,
                                               static_cast<float>(j) / 20),
                                          .0001F)
                                .has_value(),
                            "retained route cannot cut through a fold");
            require(routes.find(start, goal, query).status == PathStatus::success
                        && routes.info().expandedNodes == 0,
                    "warm surface route reuses destination costs");
            auto reordered = test::makeFloorWallCeiling().triangles();
            std::ranges::reverse(reordered);
            require(static_cast<bool>(provider->build(TriangleSoup(std::move(reordered)))),
                    "rebuild Surface with reordered triangle input");
            require(routes.find(start, goal, query).status == PathStatus::success
                        && routes.info().reusedNodes == 6,
                    "geometry identities preserve costs across triangle renumbering");
        }
    const auto capture = provider->captureRoutingGraph(query, {});
    require(capture.status == PathStatus::success, "surface graph capture");
    NavigationConnectivityGraph reference;
    require(reference.rebuild(capture.graph->nodes(),
                              capture.graph->portals(),
                              ConnectivityCostMode::explicitCost),
            "reference graph");
    auto route = reference.route(*capture.graph->project(start, query),
                                 *capture.graph->project(goal, query));
    require(route.valid(), "reference surface route");
    auto forged = route;
    forged.portals.front().traversalCost += 1;
    require(capture.graph->materialize(start, goal, forged, 0, query).status
                == PathStatus::invalidRequest,
            "reject forged edge");
    const auto patch = provider->patches()[2].id;
    require(provider->setPatchEnabled(patch, false), "disable folded patch");
    require(capture.graph->materialize(start, goal, route, 0, query).status == PathStatus::success,
            "old capture survives mutation");
    require(provider->setPatchEnabled(patch, true), "restore folded patch");
    NavigationProviderRoutes routes(provider);
    query.traversal.agentRadius = .2F;
    require(routes.find(start, goal, query).status == PathStatus::invalidRequest,
            "Surface body support remains explicit");
    query = options();
    query.execution.memoryBudget = std::make_shared<RetainedMemoryBudget>(1);
    require(routes.find(start, goal, query).status == PathStatus::budgetExceeded
                && query.execution.memoryBudget->used() == 0,
            "capture budget refusal releases storage");
    query.execution.memoryBudget = std::make_shared<RetainedMemoryBudget>(1U << 20U);
    require(routes.find(start, goal, query).status == PathStatus::success
                && query.execution.memoryBudget->used() > 0,
            "capture charged");
    routes.clear();
    require(query.execution.memoryBudget->used() == 0, "capture released");
    query = options();
    for (float cost : {0.F, 7.F}) {
        auto policy = std::make_shared<NavigationQueryCallbacks>();
        policy->traversalCost([cost](const auto&) { return cost; });
        query.policies.generic = policy;
        const auto result = routes.find({.2F, .1F, 0}, {1.3F, .2F, 0}, query);
        require(result.status == PathStatus::success && result.path.cost == cost,
                "same-patch host cost");
    }
}
void corpus(const std::filesystem::path& file, const std::filesystem::path& evidence) {
    const auto imported = bts_scene::readObj(file);
    const TriangleSoup soup(imported.triangles);
    std::size_t checked{}, succeeded{}, repairs{};
    bool exported{};
    for (const auto algorithm : {IncrementalAlgorithm::reverseLpa, IncrementalAlgorithm::dStarLite})
        for (bool flow : {false, true}) {
            auto provider = std::make_shared<SurfaceNavigationProvider>();
            require(static_cast<bool>(provider->build(soup)), "external Surface build");
            const auto patches = provider->patches();
            require(patches.size() > 20, "external patch count");
            std::vector<std::pair<Vec3, Vec3>> pairs(4);
            for (std::size_t i = 0; i < 4; ++i)
                pairs[i] = {patches[(i + 1) * patches.size() / 9].center,
                            patches[(i + 5) * patches.size() / 9].center};
            // Keep the disconnected pairs too; additionally exercise long reachable strips.
            for (std::size_t i = 0; i < 4; ++i) {
                const auto start = pairs[i].first;
                Vec3 selected = start;
                float longest{};
                for (std::size_t sample = 0; sample < 32; ++sample) {
                    const auto candidate = patches[sample * patches.size() / 32].center;
                    const auto path = provider->findPath(start, candidate, options());
                    if (path.status == PathStatus::success && path.path.length > longest) {
                        longest = path.path.length;
                        selected = candidate;
                    }
                }
                require(longest > 0, "external fixture needs connected endpoints");
                pairs.emplace_back(start, selected);
            }
            std::vector<std::unique_ptr<NavigationProviderRoutes>> routes;
            routes.reserve(pairs.size() * 2);
            for (std::size_t i = 0; i < pairs.size() * 2; ++i)
                routes.push_back(std::make_unique<NavigationProviderRoutes>(
                    provider, NavigationIncrementalSettings{}.strategy(algorithm), flow));
            auto query = options();
            for (bool edited : {false, true}) {
                if (edited)
                    require(provider->setPatchEnabled(patches[patches.size() / 2].id, false),
                            "external patch edit");
                const auto capture = provider->captureRoutingGraph(query, {});
                require(capture.status == PathStatus::success, "external graph capture");
                NavigationConnectivityGraph reference;
                require(reference.rebuild(capture.graph->nodes(),
                                          capture.graph->portals(),
                                          ConnectivityCostMode::explicitCost),
                        "external reference");
                std::size_t index{};
                for (const auto& pair : pairs)
                    for (bool reverse : {false, true}) {
                        const auto start = reverse ? pair.second : pair.first,
                                   goal = reverse ? pair.first : pair.second;
                        auto& retained = *routes[index++];
                        const auto expected = provider->findPath(start, goal, query),
                                   actual = retained.find(start, goal, query);
                        ++checked;
                        require(expected.status != PathStatus::success
                                    || actual.status == PathStatus::success,
                                "preserve ordinary Surface reachability");
                        if (actual.status != PathStatus::success)
                            continue;
                        ++succeeded;
                        repairs += edited && retained.info().reusedNodes > 0 ? 1U : 0U;
                        const auto a = capture.graph->project(start, query),
                                   b = capture.graph->project(goal, query);
                        require(a && b, "successful Surface endpoint projection");
                        const auto fresh = reference.route(*a, *b);
                        const auto field = retained.field(goal, query);
                        const auto entry =
                            std::ranges::find(field.entries, *a, &NavigationFlowEntry::node);
                        require(
                            fresh.valid() && field.info.status == PathStatus::success
                                && entry != field.entries.end()
                                && std::abs(entry->cost - static_cast<double>(fresh.estimatedCost))
                                       < .001
                                             * static_cast<double>(
                                                 std::max(1.F, fresh.estimatedCost)),
                            "Surface field agrees with fresh Dijkstra");
                        require(actual.path.topology.size() == 1
                                    && actual.path.topology.front().geometry.valid(),
                                "selected Surface corridor");
                        if (!evidence.empty() && !exported) {
                            std::ofstream output(evidence);
                            output << "node,next,x,y,z,cost,dx,dy,dz,reachable\n"
                                   << std::setprecision(17);
                            const auto nodes = capture.graph->nodes();
                            for (const auto& value : field.entries) {
                                const auto node = std::ranges::lower_bound(
                                    nodes, value.node, {}, &NavigationConnectivityNode::id);
                                require(node != nodes.end() && node->id == value.node,
                                        "field node position");
                                const auto center = node->bounds.center();
                                output << value.node << ',' << value.next << ',' << center.x << ','
                                       << center.y << ',' << center.z << ',' << value.cost << ','
                                       << value.direction.x << ',' << value.direction.y << ','
                                       << value.direction.z << ',' << value.reachable << '\n';
                            }
                            require(static_cast<bool>(output), "native field evidence output");
                            exported = true;
                        }
                        for (std::size_t i = 1; i < actual.path.points.size(); ++i)
                            for (float t : {0.F, .5F, 1.F})
                                require(provider
                                            ->project(lerp(actual.path.points[i - 1].position,
                                                           actual.path.points[i].position,
                                                           t),
                                                      .002F)
                                            .has_value(),
                                        "external Surface segment support");
                    }
            }
        }
    std::cout << "checked=" << checked << " successful=" << succeeded << " repairs=" << repairs
              << '\n';
    require(succeeded > 0 && repairs > 0,
            "external workload must exercise reachable repaired routes");
}
} // namespace
int main(int argc, char** argv) {
    try {
        contracts();
        if (argc > 1)
            corpus(argv[1], argc > 2 ? std::filesystem::path(argv[2]) : std::filesystem::path{});
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}

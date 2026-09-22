#include <beyond_the_stars/planning/incremental/navigation_incremental_routes.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <random>
#include <stdexcept>
#include <vector>

#include "../../tools/scene/obj_mesh.h"
#include "beyond_the_stars/navigation/foundation/navigation_topology.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/world/topology/navigation_connectivity_graph.h"

using namespace beyond_the_stars;
namespace {
void require(bool ok, const char* message) {
    if (!ok)
        throw std::runtime_error(message);
}
void compare(NavigationIncrementalRoutes& planner,
             const NavigationConnectivityGraph& graph,
             NavigationTopologyNodeId start,
             NavigationTopologyNodeId goal) {
    const auto expected = graph.route(start, goal);
    const auto actual = planner.find(start);
    require(actual.info.status == (expected ? PathStatus::success : PathStatus::noPath),
            "reachability mismatch");
    if (expected) {
        require(actual.route.valid() && actual.route.nodes.front() == start
                    && actual.route.nodes.back() == goal,
                "invalid incremental route");
        require(std::abs(actual.route.estimatedCost - expected.estimatedCost)
                    <= 1.e-5F * std::max(1.F, expected.estimatedCost),
                "cost differs from full graph search");
    }
}
void mutations() {
    auto graph = std::make_shared<NavigationConnectivityGraph>();
    // Repeatable graph mutations are necessary to reproduce failures.
    // NOLINTNEXTLINE(bugprone-random-generator-seed)
    std::mt19937 random(8191);
    std::size_t comparisons{};
    for (float scale : {.01F, 1.F, 100.F}) {
        std::vector<NavigationConnectivityNode> nodes;
        for (std::uint64_t i = 1; i <= 80; ++i) {
            const auto row = i / 10;
            const Vec3 p{static_cast<float>(i % 10) * scale, static_cast<float>(row) * scale, 0};
            nodes.push_back({i, {p, p}});
        }
        std::vector<NavigationPortal> portals;
        for (const auto& a : nodes)
            for (const auto& b : nodes)
                if (a.id != b.id && random() % 20 == 0)
                    portals.push_back({a.id, b.id, a.bounds.center(), b.bounds.center(), 0, 0});
        require(graph->rebuild(nodes, portals), "graph build");
        NavigationIncrementalRoutes planner(graph);
        for (const std::uint64_t goal : {1ULL, 80ULL}) {
            require(planner.refresh(goal) == PathStatus::success, "refresh");
            for (int edit = 0; edit < 12; ++edit) {
                for (const auto& node : nodes) {
                    compare(planner, *graph, node.id, goal);
                    ++comparisons;
                }
                const auto field = planner.flowField();
                require(field.info.status == PathStatus::success
                            && field.entries.size() == nodes.size(),
                        "complete field");
                for (const auto& entry : field.entries) {
                    auto cursor = entry.node;
                    std::size_t steps{};
                    if (!entry.reachable)
                        continue;
                    while (cursor != goal && steps++ < nodes.size()) {
                        const auto it =
                            std::find_if(field.entries.begin(),
                                         field.entries.end(),
                                         [cursor](auto& e) { return e.node == cursor; });
                        require(it != field.entries.end() && it->reachable && it->next,
                                "field continuity");
                        cursor = it->next;
                    }
                    require(cursor == goal, "field cycle");
                }
                for (auto& edge : portals)
                    if (random() % 9 == 0)
                        edge.traversalCost = static_cast<float>(random() % 50) * scale;
                if (edit % 3 == 0 && !portals.empty())
                    portals.erase(portals.begin()
                                  + static_cast<std::ptrdiff_t>(random() % portals.size()));
                require(graph->rebuild(nodes, portals), "edited graph build");
                require(planner.find(goal).info.status == PathStatus::staleVolume,
                        "stale query refusal");
                require(planner.flowField().entries.empty(), "no stale field");
                require(planner.refresh(goal) == PathStatus::success, "edited refresh");
            }
        }
    }
    std::cout << "full-search comparisons=" << comparisons << '\n';
}
void boundaries() {
    auto graph = std::make_shared<NavigationConnectivityGraph>();
    const Aabb bounds{{0, 0, 0}, {0, 0, 0}};
    std::vector<NavigationConnectivityNode> nodes{{1, bounds}, {2, bounds}, {3, bounds}};
    std::vector<NavigationPortal> portals{
        {1, 2, {}, {}, 0, 0}, {2, 1, {}, {}, 0, 0}, {2, 3, {}, {}, 0, 0}};
    require(graph->rebuild(nodes, portals), "zero graph");
    NavigationIncrementalRoutes planner(graph, NavigationIncrementalSettings{}.expansions(1));
    require(planner.refresh(3) == PathStatus::success, "zero refresh");
    require(planner.flowField().info.status == PathStatus::budgetExceeded, "bounded repair");
    auto field = planner.flowField();
    for (int i = 0; i < 8 && field.info.status == PathStatus::budgetExceeded; ++i)
        field = planner.flowField();
    require(field.info.status == PathStatus::success, "resumable repair");
    compare(planner, *graph, 1, 3);
    require(planner.find(1).info.expandedNodes == 0, "retained query must not expand again");
    portals.pop_back();
    require(graph->rebuild(nodes, portals), "disconnect zero cycle");
    require(planner.refresh(3) == PathStatus::success, "refresh removed edge");
    for (int i = 0; i < 16; ++i) {
        field = planner.flowField();
        if (field.info.status != PathStatus::budgetExceeded)
            break;
    }
    require(field.info.status == PathStatus::success, "zero cycle converges after removal");
    compare(planner, *graph, 1, 3);
    nodes.erase(nodes.begin() + 1);
    portals.clear();
    require(graph->rebuild(nodes, portals), "remove node");
    require(planner.refresh(3) == PathStatus::success, "refresh removed node");
    require(planner.find(2).info.status == PathStatus::invalidRequest, "removed node invalid");
    NavigationIncrementalRoutes limited(graph, NavigationIncrementalSettings{}.nodes(1));
    require(limited.refresh(3) == PathStatus::budgetExceeded, "snapshot quota");
    require(planner.refresh(999) == PathStatus::invalidRequest, "unknown goal");
    compare(planner, *graph, 3, 3);
}
void corpus(const std::filesystem::path& file, const std::filesystem::path& output) {
    const auto mesh = bts_scene::readObj(file);
    std::vector<NavigationConnectivityNode> nodes;
    std::vector<NavigationPortal> portals;
    using Point = std::array<float, 3>;
    std::map<std::array<Point, 2>, std::vector<std::size_t>> adjacency;
    for (const auto& triangle : mesh.triangles) {
        nodes.push_back({nodes.size() + 1, triangle.bounds()});
        const std::array vertices{triangle.a, triangle.b, triangle.c};
        for (std::size_t edge = 0; edge < 3; ++edge) {
            const auto a = vertices[edge], b = vertices[(edge + 1) % 3];
            std::array<Point, 2> key{{{a.x, a.y, a.z}, {b.x, b.y, b.z}}};
            if (key[1] < key[0])
                std::swap(key[0], key[1]);
            adjacency[key].push_back(nodes.size() - 1);
        }
    }
    for (const auto& [key, faces] : adjacency) {
        const Vec3 midpoint{(key[0][0] + key[1][0]) * .5F,
                            (key[0][1] + key[1][1]) * .5F,
                            (key[0][2] + key[1][2]) * .5F};
        for (const auto from : faces)
            for (const auto to : faces)
                if (from != to)
                    portals.push_back({nodes[from].id, nodes[to].id, midpoint, midpoint, 0, 0});
    }
    auto graph = std::make_shared<NavigationConnectivityGraph>();
    require(graph->rebuild(nodes, portals), "external topology build");
    NavigationIncrementalRoutes planner(graph);
    // Select the farthest reachable node in this component, then replay both directions.
    require(planner.refresh(1) == PathStatus::success, "external initial goal");
    const auto initial = planner.flowField();
    require(initial.info.status == PathStatus::success, "external field admitted");
    std::uint64_t far = 1;
    double largest{};
    for (const auto& e : initial.entries)
        if (e.reachable && e.cost > largest) {
            largest = e.cost;
            far = e.node;
        }
    require(far != 1, "external component must exercise nontrivial routes");
    std::size_t arrivals{}, refusals{}, reused{}, expanded{};
    for (const auto goal : {std::uint64_t{1}, far}) {
        require(planner.refresh(goal) == PathStatus::success, "external goal refresh");
        for (int edit = 0; edit < 4; ++edit) {
            const auto field = planner.flowField();
            require(field.info.status == PathStatus::success, "external repaired field");
            expanded += field.info.expandedNodes;
            reused += field.info.reusedNodes;
            for (std::size_t i = 0; i < nodes.size();
                 i += std::max<std::size_t>(1, nodes.size() / 64)) {
                compare(planner, *graph, nodes[i].id, goal);
                if (planner.find(nodes[i].id).route)
                    ++arrivals;
                else
                    ++refusals;
            }
            compare(planner, *graph, goal == 1 ? far : 1, goal);
            if (edit == 0 && goal == far) {
                std::ofstream csv(output);
                csv << "node,x,y,z,next,dx,dy,dz,cost,reachable\n";
                for (std::size_t i = 0; i < field.entries.size(); ++i) {
                    const auto& e = field.entries[i];
                    const auto p = nodes[i].bounds.center();
                    csv << e.node << ',' << p.x << ',' << p.y << ',' << p.z << ',' << e.next << ','
                        << e.direction.x << ',' << e.direction.y << ',' << e.direction.z << ','
                        << e.cost << ',' << e.reachable << '\n';
                }
            }
            for (std::size_t i = 0; i < portals.size(); ++i)
                if (i % 53 == static_cast<std::size_t>(edit))
                    portals[i].traversalCost = edit % 2 ? 0.F : 5.F;
            if (edit == 1)
                std::erase_if(portals, [](const auto& p) { return p.from % 101 == 0; });
            require(graph->rebuild(nodes, portals), "external edited topology");
            require(planner.refresh(goal) == PathStatus::success, "external changed costs refresh");
        }
    }
    std::cout << file.filename().string() << ": nodes=" << nodes.size()
              << " portals=" << portals.size() << " arrivals=" << arrivals << " noPath=" << refusals
              << " expansions=" << expanded << " reused=" << reused << '\n';
}
} // namespace
int main(int argc, char** argv) {
    try {
        boundaries();
        mutations();
        if (argc == 3)
            corpus(argv[1], argv[2]);
        std::cout << "incremental contracts passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}

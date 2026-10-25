#include <rgn/planning/incremental/navigation_incremental_routes.h>
#include <rgn/planning/incremental/frontier_key.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include "../../tools/scene/obj_mesh.h"
#include "connectivity_corpus_support.h"
#include "rgn/navigation/foundation/navigation_topology.h"
#include "rgn/navigation/foundation/navigation_types.h"
#include "rgn/planning/core/navigation_pathing_types.h"
#include "rgn/world/topology/navigation_connectivity_graph.h"

using namespace rgn;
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
void memoryAdmission(IncrementalAlgorithm algorithm) {
    auto graph = std::make_shared<NavigationConnectivityGraph>();
    const std::vector<NavigationConnectivityNode> nodes{{1, {{0, 0, 0}, {1, 1, 1}}},
                                                        {2, {{1, 0, 0}, {2, 1, 1}}}};
    require(graph->rebuild(nodes), "budget fixture graph");
    auto ledger = std::make_shared<RetainedMemoryBudget>(65536);
    {
        NavigationIncrementalRoutes routes(
            graph, NavigationIncrementalSettings{}.strategy(algorithm).memory(ledger));
        require(routes.refresh(2) == PathStatus::success, "admit retained solver");
        const auto charged = ledger->used();
        require(charged > 0, "solver charges frontier and immutable costs");
        {
            auto hold = ledger->tryReserve(ledger->maximum() - charged);
            require(hold.has_value(), "exhaust ledger for goal replacement");
            require(routes.refresh(1) == PathStatus::budgetExceeded,
                    "goal replacement refuses overlapping state when ledger full");
            require(routes.find(1).info.status == PathStatus::success,
                    "failed replacement keeps the old goal queryable");
        }
        require(ledger->used() == charged, "replacement failure releases temporary storage");
        require(routes.refresh(1) == PathStatus::success, "retry replacement after release");
    }
    require(ledger->used() == 0, "last solver releases charged storage");
}
void weighted(IncrementalAlgorithm algorithm) {
    auto graph = std::make_shared<NavigationConnectivityGraph>();
    const Vec3 a{0, 0, 0}, b{100, 0, 0}, c{1, 0, 0};
    const std::vector<NavigationConnectivityNode> nodes{{1, {a, a}}, {2, {b, b}}, {3, {c, c}}};
    std::vector<NavigationPortal> edges{
        {1, 3, a, c, 10, 0}, {1, 2, a, b, 1, 0}, {2, 3, b, c, 1, 0}};
    require(graph->rebuild(nodes, edges), "geometric mode");
    require(graph->route(1, 3).nodes == std::vector<std::uint64_t>{1, 3},
            "geometric default unchanged");
    NavigationIncrementalRoutes planner(graph, NavigationIncrementalSettings{}.strategy(algorithm));
    require(planner.refresh(3) == PathStatus::success, "geometric refresh");
    compare(planner, *graph, 1, 3);
    require(graph->rebuild(nodes, edges, ConnectivityCostMode::explicitCost), "exact objectives");
    require(planner.find(1).info.status == PathStatus::staleVolume,
            "cost mode invalidates captures");
    require(planner.refresh(3) == PathStatus::success, "changed cost mode refresh");
    compare(planner, *graph, 1, 3);
    require(graph->route(1, 3).nodes == std::vector<std::uint64_t>{1, 2, 3}
                && graph->route(1, 3).estimatedCost == 2,
            "no duplicate geometric cost for fine paths");
    auto field = planner.flowField();
    require(field.info.status == PathStatus::success && field.entries.front().next == 2
                && field.entries.front().cost == 2,
            "flow and retained source use exact objective");
    edges[1].traversalCost = 0;
    edges[2].traversalCost = 0;
    require(graph->rebuild(nodes, edges, ConnectivityCostMode::explicitCost)
                && planner.refresh(3) == PathStatus::success,
            "free physical-separation edges");
    compare(planner, *graph, 1, 3);
    require(planner.find(1).route.estimatedCost == 0, "zero-cost custom link remains admissible");
    const auto generation = graph->generation();
    // Deliberately malformed public enum: rejected without changing the publication.
    // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange)
    require(!graph->rebuild(nodes, edges, static_cast<ConnectivityCostMode>(99))
                && graph->generation() == generation,
            "invalid mode cannot replace publication");
    require(graph->rebuild(nodes, edges) && planner.refresh(3) == PathStatus::success,
            "restore default costs");
    compare(planner, *graph, 1, 3);
}
void roundedSuccessorChanges(IncrementalAlgorithm algorithm) {
    auto graph = std::make_shared<NavigationConnectivityGraph>();
    std::vector<NavigationConnectivityNode> nodes;
    for (std::uint64_t id = 1; id <= 5; ++id) {
        const Vec3 point{static_cast<float>(id), 0, 0};
        nodes.push_back({id, {point, point}});
    }
    const auto edge = [&](std::uint64_t from, std::uint64_t to, float cost) {
        return NavigationPortal{
            from, to, nodes[from - 1].bounds.center(), nodes[to - 1].bounds.center(), cost, 0};
    };
    std::vector<NavigationPortal> edges{
        edge(1, 2, 1.e30F), edge(1, 4, 1.e30F), edge(2, 5, 10),
        edge(2, 3, 20), edge(3, 5, 5), edge(4, 5, 8)};
    require(graph->rebuild(nodes, edges, ConnectivityCostMode::explicitCost),
            "rounded successor graph");
    NavigationIncrementalRoutes solver(graph, NavigationIncrementalSettings{}.strategy(algorithm));
    require(solver.refresh(5) == PathStatus::success, "rounded successor refresh");
    const auto before = solver.find(1);
    require(before.route && before.route.nodes == std::vector<std::uint64_t>{1, 2, 5},
            "equal rounded scores retain the first published portal");
    require(solver.flowField().info.status == PathStatus::success,
            "retain all successor scores before editing");
    edges[3].traversalCost = 4;
    require(graph->rebuild(nodes, edges, ConnectivityCostMode::explicitCost)
                && solver.refresh(5) == PathStatus::success,
            "decrease successor cost while increasing its hops");
    const auto after = solver.find(1);
    require(after.route && after.route.nodes == std::vector<std::uint64_t>{1, 4, 5}
                && after.route.estimatedCost == before.route.estimatedCost,
            "rounded edge score worsens in hops despite a cheaper successor");
    std::erase_if(edges, [](const auto& portal) { return portal.from == 1; });
    require(graph->rebuild(nodes, edges, ConnectivityCostMode::explicitCost)
                && solver.refresh(5) == PathStatus::success,
            "remove every source successor");
    require(solver.find(1).info.status == PathStatus::noPath,
            "an absent successor must not win an infinite-score tie");
}
void mutations(IncrementalAlgorithm algorithm, ConnectivityCostMode costs) {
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
        require(graph->rebuild(nodes, portals, costs), "graph build");
        NavigationIncrementalRoutes planner(graph,
                                            NavigationIncrementalSettings{}.strategy(algorithm));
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
                require(graph->rebuild(nodes, portals, costs), "edited graph build");
                require(planner.find(goal).info.status == PathStatus::staleVolume,
                        "stale query refusal");
                require(planner.flowField().entries.empty(), "no stale field");
                require(planner.refresh(goal) == PathStatus::success, "edited refresh");
            }
        }
    }
    std::cout << "full-search comparisons=" << comparisons << '\n';
}
void boundaries(IncrementalAlgorithm algorithm) {
    auto graph = std::make_shared<NavigationConnectivityGraph>();
    const Aabb bounds{{0, 0, 0}, {0, 0, 0}};
    std::vector<NavigationConnectivityNode> nodes{{1, bounds}, {2, bounds}, {3, bounds}};
    std::vector<NavigationPortal> portals{
        {1, 2, {}, {}, 0, 0}, {2, 1, {}, {}, 0, 0}, {2, 3, {}, {}, 0, 0}};
    require(graph->rebuild(nodes, portals), "zero graph");
    NavigationIncrementalRoutes planner(
        graph, NavigationIncrementalSettings{}.expansions(1).strategy(algorithm));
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
void corpus(const std::filesystem::path& file,
            const std::filesystem::path& output,
            IncrementalAlgorithm algorithm,
            ConnectivityCostMode costs) {
    const auto mesh = rgn_scene::readObj(file);
    auto topology = topology_test::build(mesh.triangles);
    auto& nodes = topology.nodes;
    auto& portals = topology.portals;
    if (costs == ConnectivityCostMode::explicitCost)
        for (auto& portal : portals)
            portal.traversalCost = 1.F + static_cast<float>((portal.from + portal.to) % 7);
    auto graph = std::make_shared<NavigationConnectivityGraph>();
    require(graph->rebuild(nodes, portals, costs), "external topology build");
    NavigationIncrementalRoutes planner(graph, NavigationIncrementalSettings{}.strategy(algorithm));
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
            // Exercise moving-source searches before full-field repair can solve every node.
            for (std::size_t i = 0; i < nodes.size();
                 i += std::max<std::size_t>(1, nodes.size() / 16)) {
                compare(planner, *graph, nodes[i].id, goal);
                expanded += planner.info().expandedNodes;
            }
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
            require(graph->rebuild(nodes, portals, costs), "external edited topology");
            require(planner.refresh(goal) == PathStatus::success, "external changed costs refresh");
        }
    }
    std::cout << file.filename().string() << " algorithm=" << static_cast<int>(algorithm)
              << " costs=" << static_cast<int>(costs) << ": nodes=" << nodes.size()
              << " portals=" << portals.size() << " arrivals=" << arrivals << " noPath=" << refusals
              << " expansions=" << expanded << " reused=" << reused << '\n';
}

void completeFrontierKeys() {
    using incremental_detail::FrontierKey;
    using incremental_detail::frontierNeedsRepair;
    const FrontierKey oldHops{10, {10, 8}}, newHops{10, {10, 4}}, rivalHops{10, {10, 6}};
    require(oldHops > rivalHops && newHops < rivalHops
                && frontierNeedsRepair(true, oldHops, newHops),
            "equal priority estimates still require repair when hops change heap order");
    const FrontierKey oldCost{1.e30, {3, 4}}, newCost{1.e30, {1, 4}}, rivalCost{1.e30, {2, 4}};
    require(oldCost > rivalCost && newCost < rivalCost
                && frontierNeedsRepair(true, oldCost, newCost),
            "rounded equal estimates still require repair when exact costs change heap order");
    const FrontierKey movedFocus{11, {10, 8}};
    require(frontierNeedsRepair(true, oldHops, movedFocus), "moved focus changes the complete key");
    require(!frontierNeedsRepair(true, oldHops, oldHops)
                && frontierNeedsRepair(false, oldHops, oldHops),
            "unchanged queued keys alone omit repair; unqueued nodes still need insertion");
}

void frontierContinuations(IncrementalAlgorithm algorithm) {
    for (int variant = 0; variant < 4; ++variant) {
        auto graph = std::make_shared<NavigationConnectivityGraph>();
        auto ledger = std::make_shared<RetainedMemoryBudget>(131072);
        std::vector<NavigationConnectivityNode> nodes;
        constexpr std::uint64_t side = 4, goal = side * side;
        const float scale = variant % 2 == 0 ? .125F : 32.F;
        for (std::uint64_t id = 1; id <= goal; ++id) {
            const auto x = static_cast<float>((id - 1) % side);
            // Grid rows require the integer quotient before conversion to world coordinates.
            const auto row = (id - 1) / side;
            const auto y = static_cast<float>(row);
            const Vec3 point = variant % 2 == 0 ? Vec3{x * scale, y * scale, 0}
                                                : Vec3{17 - y * scale, x * scale - 9, 3};
            nodes.push_back({id, {point, point}});
        }
        std::vector<NavigationPortal> portals;
        for (const auto& node : nodes) {
            const auto index = node.id - 1;
            for (const auto next : {index % side + 1 < side ? node.id + 1 : 0,
                                    index / side + 1 < side ? node.id + side : 0}) {
                if (!next)
                    continue;
                const float cost = variant >= 2 && node.id % 3 == 0 ? 0.F : 1.F;
                const auto a = node.bounds.center(), b = nodes[next - 1].bounds.center();
                portals.push_back({node.id, next, a, b, cost, 0});
                portals.push_back({next, node.id, b, a, cost, 0});
            }
        }
        if (variant % 2 != 0) {
            std::reverse(nodes.begin(), nodes.end());
            std::reverse(portals.begin(), portals.end());
        }
        {
            NavigationIncrementalRoutes solver(
                graph,
                NavigationIncrementalSettings{}.strategy(algorithm).expansions(1).memory(ledger));
            for (int phase = 0; phase < 3; ++phase) {
                if (phase == 1)
                    for (auto& portal : portals)
                        portal.traversalCost = portal.from % 3 == 0 ? 2.F : portal.traversalCost;
                if (phase == 2)
                    std::erase_if(portals, [](const auto& portal) { return portal.from == 3; });
                require(graph->rebuild(nodes, portals, ConnectivityCostMode::explicitCost)
                            && solver.refresh(goal) == PathStatus::success,
                        "frontier fixture refresh");
                const auto charged = ledger->used();
                auto hold = ledger->tryReserve(ledger->maximum() - charged);
                require(hold.has_value(), "frontier fixture exhausts the unused retained ledger");
                const auto check = [&](std::uint64_t start,
                                       const NavigationIncrementalResult& result) {
                    std::cout << "frontier_result " << static_cast<int>(algorithm) << ' '
                              << variant << ' ' << phase << ' ' << start << ' '
                              << static_cast<int>(result.info.status) << ' '
                              << result.info.expandedNodes << ' ' << result.info.queuedNodes << ' '
                              << result.info.reusedNodes << ' ' << result.route.estimatedCost;
                    for (const auto node : result.route.nodes)
                        std::cout << ' ' << node;
                    std::cout << '\n';
                    require(result.info.expandedNodes <= 1,
                            "frontier repair keeps the per-call quota");
                    if (result.info.status == PathStatus::budgetExceeded) {
                        require(!result.route, "refused continuation exposes no partial route");
                        return;
                    }
                    const auto expected = graph->route(start, goal);
                    require(result.info.status
                                == (expected ? PathStatus::success : PathStatus::noPath),
                            "frontier continuation preserves reachability");
                    if (expected)
                        require(result.route.valid() && result.route.nodes.front() == start
                                    && result.route.nodes.back() == goal
                                    && result.route.estimatedCost == expected.estimatedCost,
                                "frontier continuation matches independent graph search");
                };
                // Move the D* root while the frontier is still incomplete, then enter
                // full-field mode and return to focused repair. LPA* uses the same contract.
                for (const auto start : {1ULL, 7ULL, 15ULL, 2ULL})
                    check(start, solver.find(start));
                const auto pending = solver.flowField();
                require(pending.info.expandedNodes <= 1
                            && (pending.info.status != PathStatus::budgetExceeded
                                || pending.entries.empty()),
                        "bounded field transition exposes no partial field");
                for (const auto start : {3ULL, 8ULL, 1ULL, 15ULL, 5ULL, 2ULL}) {
                    auto result = solver.find(start);
                    for (int retry = 0;
                         retry < 128 && result.info.status == PathStatus::budgetExceeded;
                         ++retry) {
                        check(start, result);
                        result = solver.find(start);
                    }
                    check(start, result);
                    require(result.info.status != PathStatus::budgetExceeded,
                            "bounded frontier eventually converges");
                }
                auto field = solver.flowField();
                for (int retry = 0; retry < 128 && field.info.status == PathStatus::budgetExceeded;
                     ++retry) {
                    require(field.entries.empty() && field.info.expandedNodes <= 1,
                            "continued field keeps refusal and expansion contracts");
                    field = solver.flowField();
                }
                require(field.info.status == PathStatus::success
                            && field.entries.size() == nodes.size(),
                        "full frontier field eventually converges");
                for (const auto& entry : field.entries) {
                    const auto expected = graph->route(entry.node, goal);
                    require(entry.reachable == static_cast<bool>(expected)
                                && (!expected
                                    || entry.cost == static_cast<double>(expected.estimatedCost)),
                            "frontier field retains independent exact costs");
                }
                require(ledger->used() == ledger->maximum(),
                        "frontier repair allocates no new retained storage");
            }
        }
        require(ledger->used() == 0, "frontier solver releases all retained storage");
    }
    std::cout << "frontier continuations: algorithm=" << static_cast<int>(algorithm)
              << " variants=4 phases=3 quota=1\n";
}

void focusedSearch() {
    auto graph = std::make_shared<NavigationConnectivityGraph>();
    std::vector<NavigationConnectivityNode> nodes;
    constexpr std::uint64_t side = 40;
    for (std::uint64_t y = 0; y < side; ++y)
        for (std::uint64_t x = 0; x < side; ++x) {
            const Vec3 p{static_cast<float>(x), static_cast<float>(y), 0};
            nodes.push_back({1 + x + y * side, {p, p}});
        }
    std::vector<NavigationPortal> portals;
    for (const auto& node : nodes) {
        const auto index = node.id - 1;
        for (const auto next : {index % side + 1 < side ? node.id + 1 : 0,
                                index / side + 1 < side ? node.id + side : 0}) {
            if (!next)
                continue;
            const auto a = node.bounds.center(), b = nodes[next - 1].bounds.center();
            portals.push_back({node.id, next, a, b, 0, 0});
            portals.push_back({next, node.id, b, a, 0, 0});
        }
    }
    require(graph->rebuild(nodes, portals), "moving-root grid");
    NavigationIncrementalRoutes lpa(graph);
    NavigationIncrementalRoutes dstar(
        graph, NavigationIncrementalSettings{}.strategy(IncrementalAlgorithm::dStarLite));
    require(lpa.refresh(side) == PathStatus::success && dstar.refresh(side) == PathStatus::success,
            "focused initialization");
    const auto wide = lpa.find(1), focused = dstar.find(1);
    require(wide.route && focused.route && wide.route.estimatedCost == focused.route.estimatedCost
                && focused.info.expandedNodes < wide.info.expandedNodes / 2,
            "D* Lite must focus its first repair without changing optimal cost");
    std::cout << "moving-root first repair: LPA=" << wide.info.expandedNodes
              << " D*=" << focused.info.expandedNodes << '\n';
    for (std::uint64_t start = 2; start < side; ++start)
        compare(dstar, *graph, start, side);
    // A changed graph can both lower costs and disconnect the previously selected edge.
    std::erase_if(portals, [](const auto& edge) { return edge.from == 20 && edge.to == 21; });
    require(graph->rebuild(nodes, portals) && dstar.refresh(side) == PathStatus::success,
            "moving-root changed edge");
    for (const auto start : {19ULL, 10ULL, 81ULL, 1599ULL, 1ULL})
        compare(dstar, *graph, start, side);
    require(dstar.flowField().info.status == PathStatus::success, "focused to full field");
    compare(dstar, *graph, 1, side);
}
} // namespace
int main(int argc, char** argv) {
    try {
        completeFrontierKeys();
        focusedSearch();
        for (const auto algorithm :
             {IncrementalAlgorithm::reverseLpa, IncrementalAlgorithm::dStarLite}) {
            memoryAdmission(algorithm);
            weighted(algorithm);
            roundedSuccessorChanges(algorithm);
            frontierContinuations(algorithm);
            boundaries(algorithm);
            for (const auto costs :
                 {ConnectivityCostMode::geometric, ConnectivityCostMode::explicitCost}) {
                mutations(algorithm, costs);
                if (argc == 3) {
                    const auto output =
                        std::string(argv[2])
                        + (algorithm == IncrementalAlgorithm::dStarLite ? ".dstar.csv" : "")
                        + (costs == ConnectivityCostMode::explicitCost ? ".weighted.csv" : "");
                    corpus(argv[1], output, algorithm, costs);
                }
            }
        }
        std::cout << "incremental contracts passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}

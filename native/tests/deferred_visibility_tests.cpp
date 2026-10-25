#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/control/guidance/deferred_visibility_graph.h>
#include <rgn/motion/control/guidance/deferred_visibility_search.h>
#include <rgn/motion/control/navigation_stationary_ground.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_topology.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/incremental/navigation_compute_backend.h>
#include <rgn/planning/incremental/navigation_incremental_routes.h>
#include <rgn/world/geometry/trajectory_constraint.h>
#include <rgn/world/topology/navigation_connectivity_graph.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <new>
#include <random>
#include <span>
#include <stdexcept>
#include <vector>

namespace {
using namespace rgn;
using guidance_detail::DeferredVisibilityGraph;
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
constexpr std::size_t count = 6;
using Nodes = std::array<NavigationConnectivityNode, count>;
Nodes nodes() {
    Nodes result{};
    const std::array<Vec3, count> positions{
        {{0, 0, 0}, {7, 2, 0}, {2, 1, 0}, {4, -1, 0}, {3, 3, 0}, {6, 1, 0}}};
    for (std::size_t i = 0; i < count; ++i)
        result[i] = {i + 1, {positions[i], positions[i]}};
    return result;
}
struct Oracle {
    const Nodes& vertices;
    std::array<bool, count * count> permitted{};
    std::array<unsigned, count * count> calls{};
    std::size_t checks{}, queries{};
    void check() {
        ++checks;
    }
    bool chord(Vec3 a, Vec3 b) {
        const auto index = [&](Vec3 p) {
            for (std::size_t i = 0; i < count; ++i)
                if (vertices[i].bounds.min == p)
                    return i;
            throw std::runtime_error("unrecognized oracle point");
        };
        const auto from = index(a), to = index(b);
        require(from != to && calls[from * count + to]++ == 0 && calls[to * count + from]++ == 0,
                "each unordered pair is evaluated at most once");
        ++queries;
        return permitted[from * count + to];
    }
};
double optimum(const Nodes& vertices, const Oracle& oracle) {
    std::array<double, count * count> costs;
    for (std::size_t a = 0; a < count; ++a)
        for (std::size_t b = 0; b < count; ++b)
            costs[a * count + b] =
                a == b ? 0.0
                : oracle.permitted[a * count + b]
                    ? static_cast<double>(distance(vertices[a].bounds.min, vertices[b].bounds.min))
                    : std::numeric_limits<double>::infinity();
    for (std::size_t via = 0; via < count; ++via)
        for (std::size_t a = 0; a < count; ++a)
            for (std::size_t b = 0; b < count; ++b)
                costs[a * count + b] =
                    std::min(costs[a * count + b], costs[a * count + via] + costs[via * count + b]);
    return costs[1];
}
void finiteGraphs() {
    auto vertices = nodes();
    // This fixed seed defines the reproducible finite-graph regression corpus.
    // NOLINTNEXTLINE(bugprone-random-generator-seed)
    std::mt19937 random(20102026);
    std::size_t variants{}, evaluated{};
    for (const auto algorithm : {IncrementalAlgorithm::reverseLpa, IncrementalAlgorithm::dStarLite})
        for (unsigned sample = 0; sample < 256; ++sample) {
            Oracle oracle{vertices};
            for (std::size_t a = 0; a < count; ++a)
                for (std::size_t b = a + 1; b < count; ++b)
                    oracle.permitted[a * count + b] = oracle.permitted[b * count + a] =
                        (random() & 3U) < sample % 5U;
            const auto expected = optimum(vertices, oracle);
            const auto budget = std::make_shared<RetainedMemoryBudget>(64 * 1024);
            NavigationIncrementalSettings settings;
            settings.strategy(algorithm).memory(budget).nodes(count).portals(30).expansions(1024);
            std::array<NavigationTopologyNodeId, count> ids{};
            std::size_t spent{};
            const auto result =
                guidance_detail::solveDeferredVisibility(vertices, settings, ids, oracle, spent);
            require(spent == result.expandedNodes, "every completed expansion is retained");
            require(budget->used() == 0, "query graph and search storage are retired");
            require(result.expandedNodes <= settings.maximumExpansions, "cumulative expansion cap");
            require(oracle.queries <= count * (count - 1) / 2, "finite evaluation ceiling");
            evaluated += oracle.queries;
            if (!std::isfinite(expected))
                require(result.status == PathStatus::noPath && result.written == 0,
                        "unreachable finite graph refuses");
            else {
                require(result.status == PathStatus::success && result.written >= 2
                            && ids[0] == vertices[0].id
                            && ids[result.written - 1] == vertices[1].id,
                        "reachable graph publishes source to goal staging");
                double cost{};
                for (std::size_t p = 1; p < result.written; ++p) {
                    const auto a = static_cast<std::size_t>(ids[p - 1] - 1),
                               b = static_cast<std::size_t>(ids[p] - 1);
                    require(oracle.permitted[a * count + b] && oracle.calls[a * count + b] == 1,
                            "every returned edge has a complete oracle certificate");
                    cost += static_cast<double>(
                        distance(vertices[a].bounds.min, vertices[b].bounds.min));
                }
                require(std::abs(cost - expected) < 1.e-10,
                        "independent finite shortest-path optimum");
            }
            ++variants;
        }
    std::cout << "deferred_graph_variants=" << variants << " evaluations=" << evaluated << '\n';
}
void viewsAndAdmission() {
    const auto vertices = nodes();
    const auto budget = std::make_shared<RetainedMemoryBudget>(64 * 1024);
    {
        DeferredVisibilityGraph graph(vertices, budget.get(), 2, [] {});
        require(graph.visibility(0, 1) == DeferredVisibilityGraph::Visibility::unknown,
                "unknown edges are optimistic, not certified");
        graph.resolve(0, 1, true);
        graph.resolve(1, 0, true);
        bool exceeded{};
        try {
            graph.resolve(0, 2, true);
        } catch (const std::length_error&) {
            exceeded = true;
        }
        require(exceeded && graph.visibility(0, 2) == DeferredVisibilityGraph::Visibility::unknown,
                "portal cap precedes publication of another certificate");
        graph.resolve(0, 2, false);
        for (const auto edge : graph.outgoingEdges(0))
            require(graph.edge(edge).to != 2, "rejected pair absent from outgoing view");
        for (const auto edge : graph.incomingEdges(0))
            require(graph.edge(edge).from != 2, "rejected pair absent from incoming view");
        for (std::size_t a = 0; a < count; ++a)
            for (std::size_t b = 0; b < count; ++b)
                for (std::size_t c = 0; c < count; ++c)
                    require(graph.heuristic(a, c)
                                <= graph.edge(a * count + b).cost + graph.heuristic(b, c) + 1.e-12,
                            "fixed heuristic remains consistent after deletions");
    }
    require(budget->used() == 0, "view storage lease is released");
    const auto tiny = std::make_shared<RetainedMemoryBudget>(1);
    bool refused{};
    try {
        DeferredVisibilityGraph graph(vertices, tiny.get(), 30, [] {});
    } catch (const std::bad_alloc&) {
        refused = true;
    }
    require(refused && tiny->used() == 0, "failed graph admission retains no lease");
}
struct Plane final : TrajectoryConstraint {
    mutable std::size_t queries{};
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::ground, 1, 1};
    }
    bool contains(Vec3 value) const override {
        return value.finite();
    }
    bool permitsSegment(Vec3, Vec3, float) const override {
        ++queries;
        return true;
    }
};
void boundedPublicProposal() {
    Plane plane;
    std::vector<NavigationStationaryGroundBody> obstacles{{{0, 0, 0}, {}, {}, {}, .5F}};
    for (unsigned i = 1; i < 8; ++i)
        obstacles.push_back({{12 + static_cast<float>(i) * 4, 20, 0}, {}, {}, {}, .5F});
    const auto budget = std::make_shared<RetainedMemoryBudget>(1048576);
    NavigationIncrementalSettings routing;
    routing.memory(budget).nodes(64).portals(4096).expansions(4096);
    QueryControl execution;
    NavigationStationaryGroundQuery query{{{-5, 0, 0}, {}, {}, {}, .25F},
                                          {5, 0, 0},
                                          obstacles,
                                          plane,
                                          .25F,
                                          .1F,
                                          9,
                                          64,
                                          routing,
                                          execution};
    std::array<Vec3, 64> output{};
    NavigationStationaryGroundWork historical;
    const auto refused = proposeNavigationStationaryGroundRoute(query, output, historical);
    require(refused.status == PathStatus::budgetExceeded && historical.pairChecks == 64,
            "materialized default keeps its bounded historical refusal");
    query.visibilityPolicy = StationaryVisibilityPolicy::deferred;
    NavigationStationaryGroundWork deferred;
    const auto accepted = proposeNavigationStationaryGroundRoute(query, output, deferred);
    require(accepted.status == PathStatus::success && accepted.written >= 2
                && deferred.pairChecks <= query.maximumPairChecks && budget->used() == 0,
            "explicit deferred mode certifies the route under the SAME geometric quota");
    std::cout << "public_deferred_pairs=" << deferred.pairChecks
              << " expansions=" << accepted.expandedNodes << '\n';
    query.maximumPairChecks = deferred.pairChecks - 1;
    NavigationStationaryGroundWork late;
    const auto lateRefusal = proposeNavigationStationaryGroundRoute(query, output, late);
    require(lateRefusal.status == PathStatus::budgetExceeded && lateRefusal.expandedNodes > 0
                && lateRefusal.expandedNodes <= query.routing.maximumExpansions
                && late.pairChecks == query.maximumPairChecks,
            "late geometric quota preserves earlier search expansions without refund");
    query.routing.algorithm = IncrementalAlgorithm::batchBellmanFord;
    query.maximumPairChecks = 64;
    deferred = {};
    plane.queries = 0;
    bool unsupported{};
    try {
        static_cast<void>(proposeNavigationStationaryGroundRoute(query, output, deferred));
    } catch (const NavigationComputeNotSupported&) {
        unsupported = true;
    }
    require(unsupported && plane.queries == 0 && budget->used() == 0,
            "deferred batch refuses before any oracle or allocation, no fallback");
}
} // namespace
int main() {
    try {
        finiteGraphs();
        viewsAndAdmission();
        boundedPublicProposal();
        std::cout << "deferred visibility contracts passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

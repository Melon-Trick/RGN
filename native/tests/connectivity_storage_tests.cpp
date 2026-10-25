#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/navigation/foundation/navigation_topology.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/world/topology/connectivity_snapshot.h>
#include <rgn/world/topology/navigation_connectivity_graph.h>

#include <algorithm>
#include <cstddef>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <vector>

namespace {
using namespace rgn;
using connectivity_detail::Snapshot;
using connectivity_detail::SnapshotAccess;

void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
// For n caller-owned fixture nodes, reserve once before graph admission. Both
// this and repeated push_back have amortized O(n) construction and O(n) retained
// storage; reserving removes capacity growth/copies, not an asymptotic cost.
// Auxiliary storage is O(1) excluding the returned vector and its allocator.
// Allocation/reclamation costs are excluded; IDs, bounds and order are unchanged.
// These inputs are outside the graph's admission ledger, which is tested later.
std::vector<NavigationConnectivityNode> fixtureNodes(std::size_t count, Aabb bounds) {
    std::vector<NavigationConnectivityNode> nodes;
    nodes.reserve(count);
    for (std::size_t node = 0; node < count; ++node)
        nodes.push_back({node + 1, bounds});
    return nodes;
}
Snapshot capture(const NavigationConnectivityGraph& graph) {
    Snapshot result;
    require(SnapshotAccess::capture(graph,
                                    std::numeric_limits<std::size_t>::max(),
                                    std::numeric_limits<std::size_t>::max(),
                                    result),
            "capture published graph");
    return result;
}
void rows(const Snapshot& snapshot) {
    require(snapshot.storage->outgoing.size() == snapshot.nodes.size(), "row cardinality");
    for (std::size_t node = 0; node < snapshot.nodes.size(); ++node) {
        std::vector<std::size_t> expected;
        for (std::size_t edge = 0; edge < snapshot.portals.size(); ++edge)
            if (snapshot.portals[edge].from == snapshot.nodes[node].id)
                expected.push_back(edge);
        require(std::ranges::equal(snapshot.storage->outgoing[node], expected),
                "published outgoing rows match independent scan in original portal order");
    }
}
void variants() {
    for (const std::size_t count : {0U, 1U, 2U, 17U, 127U}) {
        for (const float scale : {0.25F, 1.0F, 64.0F}) {
            std::vector<NavigationPortal> portals;
            const Aabb bounds{{-scale, -scale, -scale}, {scale, scale, scale}};
            auto nodes = fixtureNodes(count, bounds);
            for (std::size_t node = 1; node < count; ++node) {
                portals.push_back({node, node + 1, {}, {}, scale, node});
                portals.push_back({node, node + 1, {}, {}, scale, node + count});
                portals.push_back({node + 1, node, {}, {}, scale, node});
            }
            for (unsigned order = 0; order < 3; ++order) {
                if (order == 1) {
                    std::reverse(nodes.begin(), nodes.end());
                    std::reverse(portals.begin(), portals.end());
                }
                if (order == 2 && !portals.empty())
                    std::rotate(portals.begin(), portals.begin() + 1, portals.end());
                NavigationConnectivityGraph graph;
                auto ledger = std::make_shared<RetainedMemoryBudget>(1U << 20U);
                require(SnapshotAccess::rebuild(graph, nodes, portals, ledger), "publish variant");
                const auto snapshot = capture(graph);
                rows(snapshot);
                require(snapshot.costMode == ConnectivityCostMode::explicitCost, "cost mode");
                if (count > 1) {
                    for (const bool reverse : {false, true}) {
                        const auto route = graph.route(reverse ? count : 1, reverse ? 1 : count);
                        require(route.valid() && route.nodes.size() == count,
                                "chain both directions");
                        require(route.estimatedCost == static_cast<float>(count - 1) * scale,
                                "explicit weighted route");
                    }
                }
            }
        }
    }
}
void publication() {
    NavigationConnectivityGraph graph;
    const std::vector<NavigationConnectivityNode> nodes{{1, {{0, 0, 0}, {1, 1, 1}}},
                                                        {2, {{1, 0, 0}, {2, 1, 1}}}};
    const std::vector<NavigationPortal> portals{{1, 2, {1, 0, 0}, {1, 0, 0}, 3, 0}};
    auto ledger = std::make_shared<RetainedMemoryBudget>(65536);
    require(SnapshotAccess::rebuild(graph, nodes, portals, ledger), "initial publication");
    auto old = capture(graph);
    auto copy = SnapshotAccess::copy(graph);
    const auto used = ledger->used();
    auto invalid = portals;
    invalid[0].from = 999;
    require(!SnapshotAccess::rebuild(graph, nodes, invalid, ledger), "invalid endpoint rejected");
    require(capture(graph).storage == old.storage && graph.info().generation == old.generation,
            "invalid publication preserves generation and snapshot");
    require(ledger->used() == used, "partial invalid storage released");
    invalid[0].from = invalid[0].to;
    require(!SnapshotAccess::rebuild(graph, nodes, invalid, ledger)
                && capture(graph).storage == old.storage && ledger->used() == used,
            "self portal remains rejected without replacing storage");
    auto tiny = std::make_shared<RetainedMemoryBudget>(1);
    bool refused{};
    try {
        static_cast<void>(SnapshotAccess::rebuild(graph, nodes, portals, tiny));
    } catch (const foundation_detail::MemoryBudgetExceeded&) {
        refused = true;
    }
    require(refused && tiny->used() == 0 && capture(graph).storage == old.storage,
            "admission failure is transactional");
    graph.clear();
    require(graph.info().generation == old.generation + 1 && capture(graph).nodes.empty(),
            "clear publishes independent empty graph");
    rows(old);
    require(copy->route(1, 2).valid() && ledger->used() == used,
            "independent graph and snapshot retain storage after clear");
    old = {};
    copy.reset();
    require(ledger->used() == 0, "last reader releases all ledger storage");
}
void sparseAdmission() {
    const auto nodes = fixtureNodes(128, {{0, 0, 0}, {1, 1, 1}});
    auto ledger = std::make_shared<RetainedMemoryBudget>(12000);
    NavigationConnectivityGraph graph;
    require(SnapshotAccess::rebuild(graph, nodes, {}, ledger), "sparse graph admitted compactly");
    rows(capture(graph));
    require(!graph.route(1, 128).valid(), "isolated endpoints remain unreachable");
    graph.clear();
    require(ledger->used() == 0, "sparse storage released");
}
} // namespace

int main() {
    try {
        variants();
        publication();
        sparseAdmission();
        std::cout
            << "connectivity storage: 45 variants, publication/ownership and sparse admission\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

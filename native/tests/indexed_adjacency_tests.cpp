#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/world/topology/indexed_adjacency.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {
using rgn::connectivity_detail::IndexedAdjacency;
struct Edge {
    std::size_t from{}, to{};
};
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
template <class Endpoint>
void verify(const IndexedAdjacency& adjacency, std::span<const Edge> edges, Endpoint endpoint) {
    for (std::size_t node = 0; node < adjacency.size(); ++node) {
        std::vector<std::size_t> expected;
        for (std::size_t edge = 0; edge < edges.size(); ++edge)
            if (endpoint(edges[edge]) == node)
                expected.push_back(edge);
        const auto actual = adjacency[node];
        require(std::ranges::equal(actual, expected), "stable original edge order and membership");
    }
}
void variants() {
    const auto incoming = [](const Edge& edge) noexcept { return edge.to; };
    const auto outgoing = [](const Edge& edge) noexcept { return edge.from; };
    std::uint64_t state = 0x243f6a8885a308d3ULL;
    for (const std::size_t nodes : {0U, 1U, 2U, 17U, 127U}) {
        std::vector<Edge> edges;
        for (std::size_t index = 0; nodes && index < nodes * 3 + 7; ++index) {
            state = state * 6364136223846793005ULL + 1442695040888963407ULL;
            edges.push_back({index % nodes, static_cast<std::size_t>(state % nodes)});
        }
        for (unsigned variant = 0; variant < 4; ++variant) {
            if (variant == 1)
                std::reverse(edges.begin(), edges.end());
            if (variant == 2 && !edges.empty())
                std::rotate(edges.begin(),
                            edges.begin()
                                + static_cast<std::vector<Edge>::difference_type>(edges.size() / 2),
                            edges.end());
            if (variant == 3)
                for (auto& edge : edges)
                    edge.to = edge.from;
            for (bool reverse : {false, true}) {
                rgn::RetainedMemoryBudget budget(65536);
                const auto endpoint = [&](const Edge& edge) noexcept {
                    return reverse ? incoming(edge) : outgoing(edge);
                };
                {
                    auto adjacency = IndexedAdjacency::build(
                        nodes, std::span<const Edge>(edges), endpoint, &budget);
                    require(adjacency.size() == nodes, "all isolated nodes retained");
                    const auto bytes = nodes ? (nodes + 1 + edges.size()) * sizeof(std::size_t) : 0;
                    require(budget.used() == bytes, "one exact charged adjacency buffer");
                    verify(adjacency, edges, endpoint);
                    auto held = budget.tryReserve(budget.maximum() - budget.used());
                    require(held.has_value(), "exhaust remaining retained ledger");
                    verify(adjacency, edges, endpoint);
                    auto moved = std::move(adjacency);
                    // Check the owning type's specified zero-node moved-from state.
                    // NOLINTNEXTLINE(bugprone-use-after-move,clang-analyzer-cplusplus.Move)
                    require(adjacency.size() == 0 && moved.size() == nodes,
                            "move construction preserves ownership and valid empty source");
                    adjacency = std::move(moved);
                    // Successful assignment has the same explicit source postcondition.
                    // NOLINTNEXTLINE(bugprone-use-after-move,clang-analyzer-cplusplus.Move)
                    require(moved.size() == 0, "same-ledger move assignment empties source");
                    verify(adjacency, edges, endpoint);
                    // Deliberate self move must preserve the existing views and ledger.
                    auto& alias = adjacency;
                    adjacency = std::move(alias);
                    require(adjacency.size() == nodes, "self move retains every node row");
                    verify(adjacency, edges, endpoint);
                }
                require(budget.used() == 0, "all adjacency and held bytes released");
            }
        }
    }
}
void failuresAndLifetime() {
    const auto endpoint = [](const Edge& edge) noexcept { return edge.to; };
    const std::array<Edge, 4> edges{{{0, 1}, {1, 0}, {0, 1}, {1, 1}}};
    const auto requiredBytes = (2 + 1 + edges.size()) * sizeof(std::size_t);
    for (const std::size_t cap : std::array<std::size_t, 3>{0, 1, requiredBytes - 1}) {
        rgn::RetainedMemoryBudget budget(cap);
        bool refused = false;
        try {
            auto adjacency =
                IndexedAdjacency::build(2, std::span<const Edge>(edges), endpoint, &budget);
        } catch (const rgn::foundation_detail::MemoryBudgetExceeded&) {
            refused = true;
        }
        require(refused && budget.used() == 0, "failed admission leaves no partial charge");
    }
    rgn::RetainedMemoryBudget sourceBudget(1024), targetBudget(0);
    auto source = IndexedAdjacency::build(2, std::span<const Edge>(edges), endpoint, &sourceBudget);
    IndexedAdjacency target(&targetBudget);
    bool refused = false;
    try {
        target = std::move(source);
    } catch (const rgn::foundation_detail::MemoryBudgetExceeded&) {
        refused = true;
    }
    // A rejected admission is not a completed move; assert both original owners.
    // NOLINTNEXTLINE(bugprone-use-after-move)
    require(refused && source.size() == 2 && target.size() == 0 && targetBudget.used() == 0,
            "cross-ledger refused move preserves both owners");
    verify(source, edges, endpoint);
    rgn::RetainedMemoryBudget admittedTarget(1024);
    IndexedAdjacency transferred(&admittedTarget);
    transferred = std::move(source);
    // Keep the successful cross-ledger source postcondition under regression.
    // NOLINTNEXTLINE(bugprone-use-after-move)
    require(source.size() == 0 && transferred.size() == 2 && admittedTarget.used() == requiredBytes,
            "cross-ledger admitted move charges destination and preserves data");
    verify(transferred, edges, endpoint);
    rgn::RetainedMemoryBudget budget(1024);
    const std::array<Edge, 1> invalid{{{0, 2}}};
    refused = false;
    try {
        auto adjacency =
            IndexedAdjacency::build(2, std::span<const Edge>(invalid), endpoint, &budget);
    } catch (const std::out_of_range&) {
        refused = true;
    }
    require(refused && budget.used() == 0, "invalid endpoint releases partial storage");
    for (const auto nodes :
         {std::numeric_limits<std::size_t>::max(), std::numeric_limits<std::size_t>::max() - 1}) {
        refused = false;
        try {
            auto adjacency =
                IndexedAdjacency::build(nodes, std::span<const Edge>(edges), endpoint, &budget);
        } catch (const std::length_error&) {
            refused = true;
        }
        require(refused && budget.used() == 0, "combined offset and edge sizes cannot wrap");
    }
    auto owner = std::make_unique<rgn::RetainedMemoryBudget>(1024);
    auto retained = IndexedAdjacency::build(2, std::span<const Edge>(edges), endpoint, owner.get());
    owner.reset();
    verify(retained, edges, endpoint);
}
} // namespace
int main() {
    try {
        variants();
        failuresAndLifetime();
        std::cout << "indexed adjacency: order, directions, admission, moves and lifetime passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

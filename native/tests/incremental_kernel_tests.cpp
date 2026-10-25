#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/planning/incremental/compute/batch_types.h>
#include <rgn/planning/incremental/frontier_key.h>
#include <rgn/planning/incremental/route_state_kernel.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <random>
#include <ranges>
#include <span>
#include <stdexcept>

namespace {
using namespace rgn;
using namespace incremental_detail;
using compute_detail::Edge;
using compute_detail::Score;
using foundation_detail::MemoryBudgetExceeded;
constexpr std::size_t count = 6;
constexpr double blocked = std::numeric_limits<double>::infinity();
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
struct Data {
    std::array<double, count * count> costs;
    bool metric{};
    std::array<std::uint64_t, count> ids{91, 4, 75, 19, 3, 88};
    Data() {
        costs.fill(blocked);
    }
};
// Test-only adapters share values and stable logical edge IDs. One materializes
// edges/adjacency; the other returns edge values and computed traversal ranges.
struct Materialized {
    std::array<Edge, count * count> edges{};
    std::array<std::array<std::size_t, count - 1>, count> outgoing{}, incoming{};
    std::array<std::size_t, count> outgoingCount{}, incomingCount{};
    Data data;
    explicit Materialized(const Data& input) : data(input) {
        rebuild();
    }
    void rebuild() {
        for (std::size_t from = 0; from < count; ++from) {
            std::size_t out{}, in{};
            for (std::size_t to = 0; to < count; ++to) {
                edges[from * count + to] = {from, to, data.costs[from * count + to]};
                if (from != to && std::isfinite(data.costs[from * count + to]))
                    outgoing[from][out++] = from * count + to;
                if (from != to && std::isfinite(data.costs[to * count + from]))
                    incoming[from][in++] = to * count + from;
            }
            outgoingCount[from] = out;
            incomingCount[from] = in;
        }
    }
    std::uint64_t nodeId(std::size_t node) const noexcept {
        return data.ids[node];
    }
    double heuristic(std::size_t from, std::size_t to) const noexcept {
        return data.metric ? std::abs(static_cast<double>(from) - static_cast<double>(to)) : 0;
    }
    const Edge& edge(std::size_t index) const noexcept {
        return edges[index];
    }
    auto outgoingEdges(std::size_t node) const noexcept {
        return std::span<const std::size_t>(outgoing[node]).first(outgoingCount[node]);
    }
    auto incomingEdges(std::size_t node) const noexcept {
        return std::span<const std::size_t>(incoming[node]).first(incomingCount[node]);
    }
    void cost(std::size_t index, double value) {
        data.costs[index] = value;
        rebuild();
    }
};
struct Procedural {
    Data data;
    explicit Procedural(const Data& input) : data(input) {}
    std::uint64_t nodeId(std::size_t node) const noexcept {
        return data.ids[node];
    }
    double heuristic(std::size_t from, std::size_t to) const noexcept {
        return data.metric ? std::abs(static_cast<double>(from) - static_cast<double>(to)) : 0;
    }
    Edge edge(std::size_t index) const noexcept {
        return {index / count, index % count, data.costs[index]};
    }
    auto outgoingEdges(std::size_t node) const noexcept {
        return std::views::iota(std::size_t{}, count)
               | std::views::filter([this, node](auto to) noexcept {
                     return to != node && std::isfinite(data.costs[node * count + to]);
                 })
               | std::views::transform([node](auto to) noexcept { return node * count + to; });
    }
    auto incomingEdges(std::size_t node) const noexcept {
        return std::views::iota(std::size_t{}, count)
               | std::views::filter([this, node](auto from) noexcept {
                     return from != node && std::isfinite(data.costs[from * count + node]);
                 })
               | std::views::transform([node](auto from) noexcept { return from * count + node; });
    }
    void cost(std::size_t index, double value) {
        data.costs[index] = value;
    }
};
static_assert(RouteGraphView<Materialized> && RouteGraphView<Procedural>);
static_assert(!RouteGraphView<Data>);
struct ConversionOnlyEdge : Procedural {
    struct Proxy {
        operator Edge() const noexcept {
            return {};
        }
    };
    // Deliberately hide the valid base port with a conversion-only result:
    // the negative concept assertion below must reject this malformed adapter.
    // NOLINTNEXTLINE(bugprone-derived-method-shadowing-base-method)
    Proxy edge(std::size_t) const noexcept {
        return {};
    }
};
// A convertible proxy without Edge's fields is not the port consumed by repair.
static_assert(!RouteGraphView<ConversionOnlyEdge>);
struct Execution {
    std::size_t stop{noSearchFocus};
    void check(std::size_t expanded) const {
        if (expanded == stop)
            throw expanded;
    }
};
template <RouteGraphView Graph>
RouteStateKernel<Graph>
state(const std::shared_ptr<Graph>& graph, const RetainedMemoryBudget* budget, std::size_t focus) {
    RouteStateKernel<Graph> result(budget);
    result.topology = graph;
    result.goal = count - 1;
    result.g.resize(count);
    result.rhs.resize(count);
    result.keys.resize(count);
    result.best.resize(count, noSearchFocus);
    result.positions.resize(count, noSearchFocus);
    result.heap.reserve(count);
    result.moveFocus(focus);
    for (std::size_t node = 0; node < count; ++node)
        result.update(node);
    return result;
}
template <class A, class B>
void equal(const A& a, const B& b) {
    require(a.g == b.g && a.rhs == b.rhs && a.keys == b.keys && a.best == b.best && a.heap == b.heap
                && a.positions == b.positions && a.focus == b.focus && a.keyOffset == b.keyOffset,
            "substituted views preserve every frontier value and tie");
}
// Independent exhaustive simple-path oracle: nonnegative costs and hop tie-break
// guarantee that removing a cycle never worsens a shortest result.
Score oracle(const Data& data, std::size_t node, unsigned visited = 0) {
    if (node == count - 1)
        return {0, 0};
    visited |= 1U << node;
    Score best;
    for (std::size_t to = 0; to < count; ++to) {
        if ((visited & (1U << to)) || !std::isfinite(data.costs[node * count + to]))
            continue;
        const auto tail = oracle(data, to, visited);
        if (std::isfinite(tail.cost))
            best = std::min(best, Score{data.costs[node * count + to] + tail.cost, tail.hops + 1});
    }
    return best;
}
void substitutionAndMutation() {
    // Preserve the fixed topology/edit sequence used by the substitution oracle.
    // NOLINTNEXTLINE(bugprone-random-generator-seed)
    std::mt19937 random(260620);
    for (std::size_t sample = 0; sample < 72; ++sample) {
        Data data;
        for (auto& cost : data.costs) {
            const auto value = random() % 7;
            cost = value == 6 ? blocked : static_cast<double>(value);
        }
        auto dense = std::make_shared<Materialized>(data);
        auto implicit = std::make_shared<Procedural>(data);
        auto budget = std::make_shared<RetainedMemoryBudget>(65536);
        {
            const auto focus = sample % 2 ? 0 : noSearchFocus;
            auto a = state(dense, budget.get(), focus);
            auto b = state(implicit, budget.get(), focus);
            for (std::size_t round = 0; round < 8; ++round) {
                const auto start = round % count;
                const auto target = focus == noSearchFocus ? noSearchFocus : start;
                a.moveFocus(target);
                b.moveFocus(target);
                std::size_t work{};
                while (!a.ready(target)) {
                    const auto expanded = a.repair(target, 1, Execution{});
                    require(expanded == b.repair(target, 1, Execution{}), "same expansion credits");
                    equal(a, b);
                    require(expanded == 1 && ++work < 256, "bounded continuation converges");
                }
                require(b.ready(target), "same readiness");
                if (target == noSearchFocus) {
                    for (std::size_t node = 0; node < count; ++node)
                        require(a.g[node] == oracle(dense->data, node),
                                "full field matches oracle");
                } else
                    require(a.g[start] == oracle(dense->data, start),
                            "focused route matches oracle");
                const auto index = static_cast<std::size_t>(random() % (count * count));
                const auto value = round % 3 ? static_cast<double>(random() % 5) : blocked;
                dense->cost(index, value);
                implicit->cost(index, value);
                // A self edge is deliberately absent in both views.
                if (index / count != index % count) {
                    a.update(index / count);
                    b.update(index / count);
                }
                equal(a, b);
            }
        }
        require(budget->used() == 0, "both mutable frontiers retire all ledger credits");
    }
}
void movingFocus() {
    Data data;
    data.metric = true;
    for (std::size_t node = 0; node + 1 < count; ++node) {
        data.costs[node * count + node + 1] = 1;
        data.costs[(node + 1) * count + node] = 1;
    }
    auto dense = std::make_shared<Materialized>(data);
    auto implicit = std::make_shared<Procedural>(data);
    auto a = state(dense, nullptr, 0);
    auto b = state(implicit, nullptr, 0);
    for (const auto source :
         {std::size_t{0}, std::size_t{2}, std::size_t{1}, noSearchFocus, std::size_t{3}}) {
        a.moveFocus(source);
        b.moveFocus(source);
        require(a.repair(source, 256, Execution{}) == b.repair(source, 256, Execution{}),
                "moving consistent heuristic preserves expansion work");
        equal(a, b);
        require(a.ready(source) && b.ready(source), "moving focus/full field complete");
        if (source != noSearchFocus)
            require(a.g[source] == oracle(data, source), "moved heuristic matches path oracle");
    }
}
void interruptionAndAdmission() {
    Data data;
    for (std::size_t node = 0; node + 1 < count; ++node)
        data.costs[node * count + node + 1] = 1;
    auto graph = std::make_shared<Procedural>(data);
    auto budget = std::make_shared<RetainedMemoryBudget>(65536);
    {
        auto interrupted = state(graph, budget.get(), noSearchFocus);
        auto reference = state(graph, budget.get(), noSearchFocus);
        bool caught{};
        try {
            static_cast<void>(interrupted.repair(noSearchFocus, count, Execution{1}));
        } catch (std::size_t expanded) {
            caught = expanded == 1;
        }
        require(caught, "interruption occurs after one complete incident update");
        require(reference.repair(noSearchFocus, 1, Execution{}) == 1, "reference one expansion");
        equal(interrupted, reference);
        const auto used = budget->used();
        auto hold = budget->tryReserve(budget->maximum() - used);
        require(hold.has_value(), "exhaust ledger after frontier admission");
        require(interrupted.repair(noSearchFocus, count, Execution{})
                    == reference.repair(noSearchFocus, count, Execution{}),
                "resumption needs no allocation");
        equal(interrupted, reference);
        require(interrupted.ready(noSearchFocus) && interrupted.g[0] == Score{5, 5},
                "resumed route completes");
        bool refused{};
        try {
            static_cast<void>(state(graph, budget.get(), noSearchFocus));
        } catch (const MemoryBudgetExceeded&) {
            refused = true;
        }
        require(refused && budget->used() == budget->maximum(),
                "refused state releases partial storage");
    }
    require(budget->used() == 0, "interrupted/refused owners release credits");
}
} // namespace
int main() {
    try {
        substitutionAndMutation();
        movingFocus();
        interruptionAndAdmission();
        std::cout << "incremental graph port: substitution, mutation/oracle, interruption, "
                     "admission passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

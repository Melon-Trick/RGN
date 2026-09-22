#include <beyond_the_stars/planning/incremental/navigation_incremental_routes.h>
#include <beyond_the_stars/world/topology/connectivity_snapshot.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <unordered_map>
#include <utility>
#include <vector>

#include "beyond_the_stars/navigation/foundation/navigation_topology.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/world/topology/navigation_connectivity_graph.h"

namespace beyond_the_stars {
namespace {
constexpr auto absent = std::numeric_limits<std::size_t>::max();
struct Score {
    double cost{std::numeric_limits<double>::infinity()};
    std::size_t hops{absent};
    auto operator<=>(const Score&) const = default;
};
struct Edge {
    std::size_t from{}, to{};
    double cost{};
};
struct State {
    connectivity_detail::Snapshot snapshot;
    std::unordered_map<NavigationTopologyNodeId, std::size_t> indices;
    std::vector<Edge> edges;
    std::vector<std::vector<std::size_t>> outgoing, incoming;
    std::vector<Score> g, rhs;
    std::vector<std::size_t> best, heap, positions;
    std::size_t goal{}, reused{};

    Score key(std::size_t node) const {
        return std::min(g[node], rhs[node]);
    }
    bool less(std::size_t a, std::size_t b) const {
        const auto ka = key(a), kb = key(b);
        return ka < kb || (ka == kb && snapshot.nodes[a].id < snapshot.nodes[b].id);
    }
    void exchange(std::size_t a, std::size_t b) {
        std::swap(heap[a], heap[b]);
        positions[heap[a]] = a;
        positions[heap[b]] = b;
    }
    void fix(std::size_t pos) {
        while (pos && less(heap[pos], heap[(pos - 1) / 2])) {
            const auto parent = (pos - 1) / 2;
            exchange(pos, parent);
            pos = parent;
        }
        while (pos * 2 + 1 < heap.size()) {
            auto child = pos * 2 + 1;
            if (child + 1 < heap.size() && less(heap[child + 1], heap[child]))
                ++child;
            if (!less(heap[child], heap[pos]))
                break;
            exchange(pos, child);
            pos = child;
        }
    }
    void erase(std::size_t node) {
        const auto pos = positions[node];
        if (pos == absent)
            return;
        exchange(pos, heap.size() - 1);
        heap.pop_back();
        positions[node] = absent;
        if (pos < heap.size())
            fix(pos);
    }
    void queue(std::size_t node) {
        if (g[node] == rhs[node]) {
            erase(node);
            return;
        }
        if (positions[node] == absent) {
            positions[node] = heap.size();
            heap.push_back(node);
        }
        fix(positions[node]);
    }
    void update(std::size_t node) {
        Score value;
        auto selected = absent;
        if (node == goal)
            value = {0.0, 0};
        else
            for (const auto index : outgoing[node]) {
                const auto& edge = edges[index];
                if (!std::isfinite(g[edge.to].cost))
                    continue;
                const Score candidate{edge.cost + g[edge.to].cost, g[edge.to].hops + 1};
                if (candidate < value) {
                    value = candidate;
                    selected = index;
                }
            }
        rhs[node] = value;
        best[node] = selected;
        queue(node);
    }
    std::size_t repair(std::size_t start, std::size_t budget) {
        std::size_t expanded{};
        while (!heap.empty() && expanded < budget) {
            if (start != absent && !(key(heap.front()) < key(start)) && rhs[start] == g[start])
                break;
            const auto node = heap.front();
            erase(node);
            if (g[node] > rhs[node])
                g[node] = rhs[node];
            else {
                g[node] = {};
                update(node);
            }
            for (const auto edge : incoming[node])
                update(edges[edge].from);
            ++expanded;
        }
        return expanded;
    }
    bool ready(std::size_t start) const {
        if (start == absent)
            return heap.empty();
        return g[start] == rhs[start] && (heap.empty() || !(key(heap.front()) < key(start)));
    }
};

std::unique_ptr<State> prepare(connectivity_detail::Snapshot snapshot,
                               NavigationTopologyNodeId goal,
                               const State* previous) {
    auto state = std::make_unique<State>();
    state->snapshot = std::move(snapshot);
    const auto count = state->snapshot.nodes.size();
    state->outgoing.resize(count);
    state->incoming.resize(count);
    state->g.resize(count);
    state->rhs.resize(count);
    state->best.resize(count, absent);
    state->positions.resize(count, absent);
    state->heap.reserve(count);
    state->indices.reserve(count);
    for (std::size_t i = 0; i < count; ++i)
        state->indices.emplace(state->snapshot.nodes[i].id, i);
    state->goal = state->indices.at(goal);
    const bool reuse = previous && previous->snapshot.nodes[previous->goal].id == goal;
    for (std::size_t i = 0; reuse && i < count; ++i) {
        const auto old = previous->indices.find(state->snapshot.nodes[i].id);
        if (old != previous->indices.end()) {
            state->g[i] = previous->g[old->second];
            if (std::isfinite(state->g[i].cost))
                ++state->reused;
        }
    }
    state->edges.reserve(state->snapshot.portals.size());
    for (const auto& portal : state->snapshot.portals) {
        const auto from = state->indices.at(portal.from), to = state->indices.at(portal.to);
        const double cost = static_cast<double>(connectivity_detail::edgeCost(
            state->snapshot.nodes[from], portal, state->snapshot.nodes[to]));
        if (!std::isfinite(cost))
            throw std::invalid_argument("nonfinite connectivity cost");
        const auto index = state->edges.size();
        state->edges.push_back({from, to, cost});
        state->outgoing[from].push_back(index);
        state->incoming[to].push_back(index);
    }
    for (std::size_t i = 0; i < count; ++i)
        state->update(i);
    return state;
}
} // namespace

struct NavigationIncrementalRoutes::Impl {
    std::shared_ptr<const NavigationConnectivityGraph> graph;
    NavigationIncrementalSettings settings;
    mutable std::mutex mutex;
    std::unique_ptr<State> state;
    NavigationIncrementalInfo report;

    void describe(PathStatus status, std::size_t expanded = 0) {
        report = {};
        report.status = status;
        if (state) {
            report.generation = state->snapshot.generation;
            report.goal = state->snapshot.nodes[state->goal].id;
            report.nodeCount = state->g.size();
            report.portalCount = state->edges.size();
            report.reusedNodes = state->reused;
            report.queuedNodes = state->heap.size();
        }
        report.expandedNodes = expanded;
    }
    PathStatus solve(std::size_t start) {
        if (!state) {
            describe(PathStatus::invalidRequest);
            return report.status;
        }
        if (state->snapshot.generation != graph->generation()) {
            describe(PathStatus::staleVolume);
            return report.status;
        }
        const auto expanded = state->repair(start, settings.maximumExpansions);
        auto status = state->ready(start) ? PathStatus::success : PathStatus::budgetExceeded;
        if (graph->generation() != state->snapshot.generation)
            status = PathStatus::staleVolume;
        describe(status, expanded);
        return status;
    }
    void checkPublication() {
        if (state->snapshot.generation != graph->generation())
            report.status = PathStatus::staleVolume;
    }
};

bool NavigationIncrementalSettings::valid() const noexcept {
    return maximumNodes > 0 && maximumPortals > 0 && maximumExpansions > 0;
}
NavigationIncrementalRoutes::NavigationIncrementalRoutes(
    std::shared_ptr<const NavigationConnectivityGraph> graph,
    NavigationIncrementalSettings settings)
    : impl_(std::make_unique<Impl>()) {
    if (!graph || !settings.valid())
        throw std::invalid_argument("invalid incremental configuration");
    impl_->graph = std::move(graph);
    impl_->settings = settings;
}
NavigationIncrementalRoutes::~NavigationIncrementalRoutes() = default;
PathStatus NavigationIncrementalRoutes::refresh(NavigationTopologyNodeId goal) {
    std::lock_guard lock(impl_->mutex);
    if (impl_->state && impl_->state->snapshot.nodes[impl_->state->goal].id == goal
        && impl_->state->snapshot.generation == impl_->graph->generation()) {
        impl_->describe(PathStatus::success);
        impl_->checkPublication();
        return impl_->report.status;
    }
    connectivity_detail::Snapshot snapshot;
    if (!connectivity_detail::SnapshotAccess::capture(*impl_->graph,
                                                      impl_->settings.maximumNodes,
                                                      impl_->settings.maximumPortals,
                                                      snapshot)) {
        impl_->describe(PathStatus::budgetExceeded);
        return impl_->report.status;
    }
    if (!goal
        || std::none_of(snapshot.nodes.begin(), snapshot.nodes.end(), [goal](const auto& node) {
               return node.id == goal;
           })) {
        impl_->describe(PathStatus::invalidRequest);
        return impl_->report.status;
    }
    if (!impl_->state || impl_->state->snapshot.generation != snapshot.generation
        || impl_->state->snapshot.nodes[impl_->state->goal].id != goal) {
        try {
            auto replacement = prepare(std::move(snapshot), goal, impl_->state.get());
            impl_->state = std::move(replacement);
        } catch (const std::invalid_argument&) {
            impl_->describe(PathStatus::invalidRequest);
            return impl_->report.status;
        }
    }
    impl_->describe(PathStatus::success);
    impl_->checkPublication();
    return impl_->report.status;
}
NavigationIncrementalResult NavigationIncrementalRoutes::find(NavigationTopologyNodeId start) {
    std::lock_guard lock(impl_->mutex);
    if (!impl_->state || !impl_->state->indices.contains(start)) {
        impl_->describe(PathStatus::invalidRequest);
        return {impl_->report, {}};
    }
    auto& state = *impl_->state;
    const auto from = state.indices.at(start);
    if (impl_->solve(from) != PathStatus::success)
        return {impl_->report, {}};
    if (!std::isfinite(state.g[from].cost)) {
        impl_->report.status = PathStatus::noPath;
        return {impl_->report, {}};
    }
    NavigationRoute route;
    route.topologyGeneration = state.snapshot.generation;
    route.estimatedCost = static_cast<float>(state.g[from].cost);
    if (!std::isfinite(route.estimatedCost)) {
        impl_->report.status = PathStatus::budgetExceeded;
        return {impl_->report, {}};
    }
    for (auto cursor = from;;) {
        route.nodes.push_back(state.snapshot.nodes[cursor].id);
        if (cursor == state.goal)
            break;
        const auto edge = state.best[cursor];
        if (edge == absent || route.nodes.size() >= state.g.size()) {
            impl_->report.status = PathStatus::noPath;
            return {impl_->report, {}};
        }
        route.portals.push_back(state.snapshot.portals[edge]);
        cursor = state.edges[edge].to;
    }
    impl_->checkPublication();
    if (impl_->report.status != PathStatus::success)
        return {impl_->report, {}};
    return {impl_->report, std::move(route)};
}
NavigationFlowField NavigationIncrementalRoutes::flowField() {
    std::lock_guard lock(impl_->mutex);
    if (impl_->solve(absent) != PathStatus::success)
        return {impl_->report, {}};
    auto& state = *impl_->state;
    NavigationFlowField field;
    field.entries.reserve(state.g.size());
    for (std::size_t i = 0; i < state.g.size(); ++i) {
        NavigationFlowEntry entry;
        entry.node = state.snapshot.nodes[i].id;
        entry.cost = state.g[i].cost;
        entry.reachable = std::isfinite(entry.cost);
        entry.portalIndex = absent;
        if (entry.reachable && state.best[i] != absent) {
            const auto index = state.best[i];
            const auto& portal = state.snapshot.portals[index];
            entry.next = portal.to;
            entry.portalIndex = index;
            const auto origin = state.snapshot.nodes[i].bounds.center();
            auto delta = portal.exit - origin;
            if (delta.lengthSquared() == 0.0F)
                delta = portal.entry - origin;
            if (delta.lengthSquared() == 0.0F)
                delta = state.snapshot.nodes[state.edges[index].to].bounds.center() - origin;
            entry.direction = delta.normalized();
        }
        field.entries.push_back(entry);
    }
    impl_->checkPublication();
    field.info = impl_->report;
    if (field.info.status != PathStatus::success)
        field.entries.clear();
    return field;
}
NavigationIncrementalInfo NavigationIncrementalRoutes::info() const {
    std::lock_guard lock(impl_->mutex);
    auto report = impl_->report;
    if (impl_->state && impl_->graph->generation() != impl_->state->snapshot.generation)
        report.status = PathStatus::staleVolume;
    return report;
}
} // namespace beyond_the_stars

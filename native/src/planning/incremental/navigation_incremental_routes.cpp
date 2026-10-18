#include <rgn/navigation/foundation/distance.h>
#include <rgn/planning/incremental/batch_field.h>
#include <rgn/planning/incremental/compute/batch_types.h>
#include <rgn/planning/incremental/compute_modes.h>
#include <rgn/planning/incremental/route_state.h>
#include <rgn/planning/incremental/navigation_incremental_routes.h>
#include <rgn/planning/incremental/search_policy.h>
#include <rgn/world/topology/connectivity_snapshot.h>
#include <rgn/world/topology/indexed_adjacency.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <memory>
#include <mutex>
#include <new>
#include <span>
#include <stdexcept>
#include <unordered_map>
#include <utility>
#include <vector>

#include "rgn/framework/memory/shared_budget_allocator.h"
#include "rgn/navigation/foundation/navigation_topology.h"
#include "rgn/planning/core/navigation_pathing_types.h"
#include "rgn/planning/incremental/navigation_compute_backend.h"
#include "rgn/world/topology/navigation_connectivity_graph.h"

namespace rgn {
namespace {
using foundation_detail::SharedBudgetAllocator;
constexpr auto absent = incremental_detail::noSearchFocus;
using compute_detail::Edge;
using Topology = incremental_detail::RouteTopology;
using State = incremental_detail::RouteState;
std::shared_ptr<const Topology> prepareTopology(const connectivity_detail::Snapshot& snapshot,
                                                const RetainedMemoryBudget* budget) {
    auto topology = std::allocate_shared<Topology>(SharedBudgetAllocator<Topology>(budget), budget);
    topology->snapshot = snapshot;
    const auto count = topology->snapshot.nodes.size();
    topology->edges.reserve(topology->snapshot.portals.size());
    double scale = 1.0;
    for (const auto& portal : topology->snapshot.portals) {
        const auto from = topology->indices().at(portal.from),
                   to = topology->indices().at(portal.to);
        const double cost =
            static_cast<double>(connectivity_detail::edgeCost(topology->snapshot.nodes[from],
                                                              portal,
                                                              topology->snapshot.nodes[to],
                                                              topology->snapshot.costMode));
        if (!std::isfinite(cost))
            throw std::invalid_argument("nonfinite connectivity cost");
        topology->edges.push_back({from, to, cost});
        const auto separation =
            geometry_detail::distanceDouble(topology->snapshot.nodes[from].bounds.center(),
                                            topology->snapshot.nodes[to].bounds.center());
        if (separation > 0)
            scale = std::min(scale, cost / separation);
    }
    topology->incoming = connectivity_detail::IndexedAdjacency::build(
        count,
        std::span<const Edge>(topology->edges),
        [](const Edge& edge) noexcept { return edge.to; },
        budget);
    // Costs are published as floats, while heuristic geometry uses doubles. Derive a
    // conservative scale from EVERY directed edge, including free/teleport-like links.
    topology->distanceScale =
        scale * (1.0 - 8.0 * static_cast<double>(std::numeric_limits<float>::epsilon()));
    return topology;
}
std::shared_ptr<State> prepare(const connectivity_detail::Snapshot& snapshot,
                               NavigationTopologyNodeId goal,
                               const State* previous,
                               const RetainedMemoryBudget* budget,
                               bool batch) {
    auto state = std::allocate_shared<State>(SharedBudgetAllocator<State>(budget), budget);
    // Retargeting invalidates costs, not the immutable edge geometry. Identity matters:
    // two independent publications may have the same generation but different topology.
    const bool sameTopology = previous && previous->topology->snapshot.storage == snapshot.storage
                              && previous->topology->snapshot.generation == snapshot.generation
                              && previous->topology->snapshot.costMode == snapshot.costMode;
    state->topology = sameTopology ? previous->topology : prepareTopology(snapshot, budget);
    const auto& topology = state->topology;
    const auto count = topology->snapshot.nodes.size();
    state->g.resize(count);
    state->rhs.resize(count);
    state->keys.resize(count);
    state->best.resize(count, absent);
    state->positions.resize(count, absent);
    state->heap.reserve(count);
    state->goal = topology->indices().at(goal);
    const bool reuse =
        !batch && previous && previous->topology->snapshot.nodes[previous->goal].id == goal;
    for (std::size_t i = 0; reuse && i < count; ++i) {
        const auto old = previous->topology->indices().find(topology->snapshot.nodes[i].id);
        if (old != previous->topology->indices().end()) {
            state->g[i] = previous->g[old->second];
            if (std::isfinite(state->g[i].cost))
                ++state->reused;
        }
    }
    if (batch) {
        state->g[state->goal] = {0.0, 0};
        state->rhs[state->goal] = {0.0, 0};
    } else {
        for (std::size_t i = 0; i < count; ++i)
            state->update(i);
    }
    return state;
}
} // namespace

struct NavigationIncrementalRoutes::Impl {
    std::shared_ptr<const NavigationConnectivityGraph> graph;
    NavigationIncrementalSettings settings;
    incremental_detail::SearchPolicy policy{};
    mutable std::mutex mutex;
    std::shared_ptr<State> state;
    NavigationIncrementalInfo report;
    std::unique_ptr<compute_detail::BatchField> batch;

    void describe(PathStatus status, std::size_t expanded = 0) {
        report = {};
        report.status = status;
        if (state) {
            report.generation = state->topology->snapshot.generation;
            report.goal = state->topology->snapshot.nodes[state->goal].id;
            report.nodeCount = state->g.size();
            report.portalCount = state->topology->edges.size();
            report.reusedNodes = state->reused;
            report.queuedNodes =
                batch ? (state->batchReady ? 0 : state->g.size()) : state->heap.size();
        }
        report.expandedNodes = expanded;
    }
    PathStatus solve(std::size_t start) {
        if (!state) {
            describe(PathStatus::invalidRequest);
            return report.status;
        }
        if (state->topology->snapshot.generation != graph->generation()) {
            describe(PathStatus::staleVolume);
            return report.status;
        }
        if (batch) {
            compute_detail::BatchResult result{state->batchReady, 0};
            if (!state->batchReady) {
                try {
                    result = batch->solve(state->topology->edges,
                                          state->goal,
                                          state->g,
                                          state->best,
                                          settings.maximumExpansions);
                } catch (const std::bad_alloc&) {
                    describe(PathStatus::budgetExceeded);
                    return report.status;
                } catch (const std::length_error&) {
                    describe(PathStatus::budgetExceeded);
                    return report.status;
                }
                state->batchReady = result.converged;
            }
            auto status = result.converged ? PathStatus::success : PathStatus::budgetExceeded;
            if (graph->generation() != state->topology->snapshot.generation)
                status = PathStatus::staleVolume;
            describe(status, result.expanded);
            return status;
        }
        state->moveFocus(policy(start).focus);
        const auto expanded = state->repair(start, settings.maximumExpansions);
        auto status = state->ready(start) ? PathStatus::success : PathStatus::budgetExceeded;
        if (graph->generation() != state->topology->snapshot.generation)
            status = PathStatus::staleVolume;
        describe(status, expanded);
        return status;
    }
    void checkPublication() {
        if (state->topology->snapshot.generation != graph->generation())
            report.status = PathStatus::staleVolume;
    }
};

bool NavigationIncrementalSettings::valid() const noexcept {
    return maximumNodes > 0 && maximumPortals > 0 && maximumExpansions > 0
           && incremental_detail::searchPolicy(algorithm)
           && (computeBackend == NavigationComputeBackend::cpu
               || computeBackend == NavigationComputeBackend::vulkan);
}
void NavigationIncrementalSettings::requireSupportedCompute() const {
    if (!compute_detail::supports(algorithm, computeBackend))
        throw NavigationComputeNotSupported(
            "Vulkan supports batch Bellman-Ford fields, not incremental LPA*/D* repair");
}
NavigationIncrementalRoutes::NavigationIncrementalRoutes(
    std::shared_ptr<const NavigationConnectivityGraph> graph,
    const NavigationIncrementalSettings& settings)
    : impl_(std::make_unique<Impl>()) {
    if (!graph || !settings.valid())
        throw std::invalid_argument("invalid incremental configuration");
    impl_->graph = std::move(graph);
    settings.requireSupportedCompute();
    impl_->settings = settings;
    impl_->policy = incremental_detail::searchPolicy(settings.algorithm);
    if (impl_->policy(absent).batch)
        impl_->batch = std::make_unique<compute_detail::BatchField>(settings.computeBackend,
                                                                    settings.memoryBudget);
}
NavigationIncrementalRoutes::~NavigationIncrementalRoutes() = default;
NavigationIncrementalRoutes::NavigationIncrementalRoutes(
    const NavigationIncrementalRoutes& other,
    std::shared_ptr<const NavigationConnectivityGraph> graph)
    : impl_(std::make_unique<Impl>()) {
    std::lock_guard lock(other.impl_->mutex);
    impl_->graph = std::move(graph);
    impl_->settings = other.impl_->settings;
    impl_->policy = other.impl_->policy;
    if (impl_->policy(absent).batch)
        impl_->batch = std::make_unique<compute_detail::BatchField>(impl_->settings.computeBackend,
                                                                    impl_->settings.memoryBudget);
    if (other.impl_->state) {
        impl_->state = std::allocate_shared<State>(
            SharedBudgetAllocator<State>(impl_->settings.memoryBudget.get()), *other.impl_->state);
        // A copied heap otherwise loses its spare capacity. Admit its entire repair frontier
        // before publishing the copy so future queue updates cannot fail halfway through.
        impl_->state->heap.reserve(impl_->state->g.size());
    }
    impl_->report = other.impl_->report;
}
PathStatus NavigationIncrementalRoutes::refresh(NavigationTopologyNodeId goal) {
    std::lock_guard lock(impl_->mutex);
    if (impl_->state && impl_->state->topology->snapshot.nodes[impl_->state->goal].id == goal
        && impl_->state->topology->snapshot.generation == impl_->graph->generation()) {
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
    if (!impl_->state || impl_->state->topology->snapshot.generation != snapshot.generation
        || impl_->state->topology->snapshot.nodes[impl_->state->goal].id != goal) {
        try {
            auto replacement = prepare(snapshot,
                                       goal,
                                       impl_->state.get(),
                                       impl_->settings.memoryBudget.get(),
                                       impl_->policy(absent).batch);
            impl_->state = std::move(replacement);
        } catch (const std::bad_alloc&) {
            impl_->describe(PathStatus::budgetExceeded);
            return impl_->report.status;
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
    if (!impl_->state || !impl_->state->topology->indices().contains(start)) {
        impl_->describe(PathStatus::invalidRequest);
        return {impl_->report, {}};
    }
    auto& state = *impl_->state;
    const auto from = state.topology->indices().at(start);
    if (impl_->solve(from) != PathStatus::success)
        return {impl_->report, {}};
    if (!std::isfinite(state.g[from].cost)) {
        impl_->report.status = PathStatus::noPath;
        return {impl_->report, {}};
    }
    NavigationRoute route;
    route.topologyGeneration = state.topology->snapshot.generation;
    route.estimatedCost = static_cast<float>(state.g[from].cost);
    if (!std::isfinite(route.estimatedCost)) {
        impl_->report.status = PathStatus::budgetExceeded;
        return {impl_->report, {}};
    }
    for (auto cursor = from;;) {
        route.nodes.push_back(state.topology->snapshot.nodes[cursor].id);
        if (cursor == state.goal)
            break;
        const auto edge = state.best[cursor];
        if (edge == absent || route.nodes.size() >= state.g.size()) {
            impl_->report.status = PathStatus::noPath;
            return {impl_->report, {}};
        }
        route.portals.push_back(state.topology->snapshot.portals[edge]);
        cursor = state.topology->edges[edge].to;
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
        entry.node = state.topology->snapshot.nodes[i].id;
        entry.position = state.topology->snapshot.nodes[i].bounds.center();
        entry.cost = state.g[i].cost;
        entry.reachable = std::isfinite(entry.cost);
        entry.portalIndex = absent;
        if (entry.reachable && state.best[i] != absent) {
            const auto index = state.best[i];
            const auto& portal = state.topology->snapshot.portals[index];
            entry.next = portal.to;
            entry.portalIndex = index;
            const auto origin = entry.position;
            auto delta = portal.exit - origin;
            if (delta.lengthSquared() == 0.0F)
                delta = portal.entry - origin;
            if (delta.lengthSquared() == 0.0F)
                delta =
                    state.topology->snapshot.nodes[state.topology->edges[index].to].bounds.center()
                    - origin;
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
    if (impl_->state && impl_->graph->generation() != impl_->state->topology->snapshot.generation)
        report.status = PathStatus::staleVolume;
    return report;
}
} // namespace rgn

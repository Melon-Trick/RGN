#include <rgn/navigation/foundation/distance.h>
#include <rgn/planning/core/query_interruption.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/incremental/batch_field.h>
#include <rgn/planning/incremental/compute/batch_types.h>
#include <rgn/planning/incremental/compute_modes.h>
#include <rgn/planning/incremental/navigation_incremental_routes.h>
#include <rgn/planning/incremental/route_execution.h>
#include <rgn/planning/incremental/route_state.h>
#include <rgn/planning/incremental/search_policy.h>
#include <rgn/world/topology/connectivity_snapshot.h>
#include <rgn/world/topology/indexed_adjacency.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <limits>
#include <memory>
#include <mutex>
#include <new>
#include <optional>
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
struct QueryInterrupted {
    PathStatus status;
    std::size_t expanded{};
};
struct Uncontrolled {
    void check(std::size_t = 0) const noexcept {}
};
struct Controlled {
    const QueryControl& execution;
    void check(std::size_t expanded = 0) const {
        const auto status = query_detail::interruptionStatus(execution);
        if (status != PathStatus::success)
            throw QueryInterrupted{status, expanded};
    }
};
const QueryControl* activeExecution(const QueryControl* execution) noexcept {
    return execution
                   && (execution->cancellationFlag || !execution->runtimeCancellationFlags.empty()
                       || execution->deadline != std::chrono::steady_clock::time_point::max())
               ? execution
               : nullptr;
}
void checkExecution(const QueryControl* execution, std::size_t expanded = 0) {
    if (execution)
        Controlled{*execution}.check(expanded);
}

template <class Execution>
std::shared_ptr<const Topology> prepareTopology(const connectivity_detail::Snapshot& snapshot,
                                                const RetainedMemoryBudget* budget,
                                                Execution execution) {
    execution.check();
    auto topology = std::allocate_shared<Topology>(SharedBudgetAllocator<Topology>(budget), budget);
    topology->snapshot = snapshot;
    const auto count = topology->snapshot.nodes.size();
    topology->edges.reserve(topology->snapshot.portals.size());
    double scale = 1.0;
    for (const auto& portal : topology->snapshot.portals) {
        execution.check();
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
    execution.check();
    topology->incoming = connectivity_detail::IndexedAdjacency::build(
        count,
        std::span<const Edge>(topology->edges),
        [](const Edge& edge) noexcept { return edge.to; },
        budget);
    // Costs are published as floats, while heuristic geometry uses doubles. Derive a
    // conservative scale from EVERY directed edge, including free/teleport-like links.
    topology->distanceScale =
        scale * (1.0 - 8.0 * static_cast<double>(std::numeric_limits<float>::epsilon()));
    execution.check();
    return topology;
}
template <class Execution>
std::shared_ptr<State> prepare(const connectivity_detail::Snapshot& snapshot,
                               NavigationTopologyNodeId goal,
                               const State* previous,
                               const RetainedMemoryBudget* budget,
                               bool batch,
                               Execution execution) {
    execution.check();
    auto state = std::allocate_shared<State>(SharedBudgetAllocator<State>(budget), budget);
    // Retargeting invalidates costs, not the immutable edge geometry. Identity matters:
    // two independent publications may have the same generation but different topology.
    const bool sameTopology = previous && previous->topology->snapshot.storage == snapshot.storage
                              && previous->topology->snapshot.generation == snapshot.generation
                              && previous->topology->snapshot.costMode == snapshot.costMode;
    state->topology =
        sameTopology ? previous->topology : prepareTopology(snapshot, budget, execution);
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
        execution.check();
        const auto old = previous->topology->indices().find(topology->snapshot.nodes[i].id);
        if (old != previous->topology->indices().end()) {
            state->g[i] = previous->g[old->second];
            if (std::isfinite(state->g[i].cost))
                ++state->reused;
        }
    }
    execution.check();
    if (batch) {
        state->g[state->goal] = {0.0, 0};
        state->rhs[state->goal] = {0.0, 0};
    } else {
        for (std::size_t i = 0; i < count; ++i) {
            execution.check();
            state->update(i);
        }
    }
    execution.check();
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

    PathStatus refresh(NavigationTopologyNodeId, const QueryControl*);
    NavigationIncrementalResult find(NavigationTopologyNodeId, const QueryControl*);
    NavigationFlowField field(const QueryControl*);
    incremental_detail::RouteNodesResult
    writeNodes(NavigationTopologyNodeId, std::span<NavigationTopologyNodeId>, const QueryControl*);
    std::optional<std::size_t> routeStart(NavigationTopologyNodeId start,
                                          const QueryControl* execution) {
        if (!state || !state->topology->indices().contains(start)) {
            describe(PathStatus::invalidRequest);
            return {};
        }
        const auto from = state->topology->indices().at(start);
        if (solve(from, execution) != PathStatus::success)
            return {};
        if (!std::isfinite(state->g[from].cost)) {
            report.status = PathStatus::noPath;
            return {};
        }
        if (!std::isfinite(static_cast<float>(state->g[from].cost))) {
            report.status = PathStatus::budgetExceeded;
            return {};
        }
        return from;
    }
    template <class Output>
    std::size_t reconstruct(std::size_t from, const QueryControl* execution, Output output) {
        auto& cache = *state;
        std::size_t count{};
        for (auto cursor = from;;) {
            checkExecution(execution, report.expandedNodes);
            const auto edge = cursor == cache.goal ? absent : cache.best[cursor];
            const auto* portal = edge == absent ? nullptr : &cache.topology->snapshot.portals[edge];
            if (!output(count, cache.topology->snapshot.nodes[cursor].id, portal)) {
                report.status = PathStatus::budgetExceeded;
                return 0;
            }
            ++count;
            if (cursor == cache.goal)
                return count;
            if (edge == absent || count >= cache.g.size()) {
                report.status = PathStatus::noPath;
                return 0;
            }
            cursor = cache.topology->edges[edge].to;
        }
    }
    void validateExecution(const QueryControl* execution) const {
        checkExecution(execution);
        if (execution && execution->memoryBudget
            && execution->memoryBudget != settings.memoryBudget)
            throw QueryInterrupted{PathStatus::invalidRequest};
    }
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
    PathStatus solve(std::size_t start, const QueryControl* execution) {
        try {
            checkExecution(execution);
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
                                              settings.maximumExpansions,
                                              execution);
                    } catch (const std::bad_alloc&) {
                        describe(PathStatus::budgetExceeded);
                        return report.status;
                    } catch (const std::length_error&) {
                        describe(PathStatus::budgetExceeded);
                        return report.status;
                    }
                    state->batchReady = result.converged;
                }
                if (result.interruption != PathStatus::success) {
                    describe(result.interruption, result.expanded);
                    return report.status;
                }
                checkExecution(execution, result.expanded);
                auto status = result.converged ? PathStatus::success : PathStatus::budgetExceeded;
                if (graph->generation() != state->topology->snapshot.generation)
                    status = PathStatus::staleVolume;
                describe(status, result.expanded);
                return status;
            }
            state->moveFocus(policy(start).focus);
            // V nodes/E edges: both paths retain the existing repair bounds and storage.
            // Select the no-op policy once for legacy calls; its per-expansion checks
            // compile away instead of adding a virtual call or copying O(F) signals.
            // Controlled polling is O(1+F) at each complete node boundary (F flags),
            // with O(1) borrowed state. Allocators/fan-out/retirement retain their costs.
            const auto expanded =
                execution ? state->repair(start, settings.maximumExpansions, Controlled{*execution})
                          : state->repair(start, settings.maximumExpansions, Uncontrolled{});
            checkExecution(execution, expanded);
            auto status = state->ready(start) ? PathStatus::success : PathStatus::budgetExceeded;
            if (graph->generation() != state->topology->snapshot.generation)
                status = PathStatus::staleVolume;
            describe(status, expanded);
            return status;
        } catch (const QueryInterrupted& stopped) {
            describe(stopped.status, stopped.expanded);
            return report.status;
        }
    }
    void checkPublication(const QueryControl* execution = nullptr) {
        checkExecution(execution, report.expandedNodes);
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
PathStatus NavigationIncrementalRoutes::Impl::refresh(NavigationTopologyNodeId goal,
                                                      const QueryControl* execution) {
    std::lock_guard lock(mutex);
    try {
        validateExecution(execution);
        execution = activeExecution(execution);
        if (state && state->topology->snapshot.nodes[state->goal].id == goal
            && state->topology->snapshot.generation == graph->generation()) {
            describe(PathStatus::success);
            checkPublication();
            return report.status;
        }
        connectivity_detail::Snapshot snapshot;
        if (!connectivity_detail::SnapshotAccess::capture(
                *graph, settings.maximumNodes, settings.maximumPortals, snapshot)) {
            describe(PathStatus::budgetExceeded);
            return report.status;
        }
        if (!goal
            || std::none_of(snapshot.nodes.begin(), snapshot.nodes.end(), [goal](const auto& node) {
                   return node.id == goal;
               })) {
            describe(PathStatus::invalidRequest);
            return report.status;
        }
        if (!state || state->topology->snapshot.generation != snapshot.generation
            || state->topology->snapshot.nodes[state->goal].id != goal) {
            try {
                auto replacement = execution ? prepare(snapshot,
                                                       goal,
                                                       state.get(),
                                                       settings.memoryBudget.get(),
                                                       policy(absent).batch,
                                                       Controlled{*execution})
                                             : prepare(snapshot,
                                                       goal,
                                                       state.get(),
                                                       settings.memoryBudget.get(),
                                                       policy(absent).batch,
                                                       Uncontrolled{});
                checkExecution(execution);
                state = std::move(replacement);
            } catch (const std::bad_alloc&) {
                describe(PathStatus::budgetExceeded);
                return report.status;
            } catch (const std::invalid_argument&) {
                describe(PathStatus::invalidRequest);
                return report.status;
            }
        }
        describe(PathStatus::success);
        checkPublication();
        return report.status;
    } catch (const QueryInterrupted& stopped) {
        describe(stopped.status, stopped.expanded);
        return report.status;
    }
}
NavigationIncrementalResult NavigationIncrementalRoutes::Impl::find(NavigationTopologyNodeId start,
                                                                    const QueryControl* execution) {
    std::lock_guard lock(mutex);
    try {
        validateExecution(execution);
        execution = activeExecution(execution);
        const auto from = routeStart(start, execution);
        if (!from)
            return {report, {}};
        NavigationRoute route;
        route.topologyGeneration = state->topology->snapshot.generation;
        route.estimatedCost = static_cast<float>(state->g[*from].cost);
        if (!reconstruct(
                *from, execution, [&](std::size_t, auto id, const NavigationPortal* portal) {
                    route.nodes.push_back(id);
                    if (portal)
                        route.portals.push_back(*portal);
                    return true;
                }))
            return {report, {}};
        checkPublication(execution);
        if (report.status != PathStatus::success)
            return {report, {}};
        return {report, std::move(route)};
    } catch (const QueryInterrupted& stopped) {
        describe(stopped.status, stopped.expanded);
        return {report, {}};
    }
}
incremental_detail::RouteNodesResult
NavigationIncrementalRoutes::Impl::writeNodes(NavigationTopologyNodeId start,
                                              std::span<NavigationTopologyNodeId> output,
                                              const QueryControl* execution) {
    std::lock_guard lock(mutex);
    try {
        validateExecution(execution);
        execution = activeExecution(execution);
        const auto from = routeStart(start, execution);
        if (!from)
            return {report};
        const auto written =
            reconstruct(*from, execution, [&](std::size_t i, auto id, const NavigationPortal*) {
                if (i >= output.size())
                    return false;
                output[i] = id;
                return true;
            });
        checkPublication(execution);
        if (!written || report.status != PathStatus::success)
            return {report};
        return {report, written, static_cast<float>(state->g[*from].cost)};
    } catch (const QueryInterrupted& stopped) {
        describe(stopped.status, stopped.expanded);
        return {report};
    }
}
NavigationFlowField NavigationIncrementalRoutes::Impl::field(const QueryControl* execution) {
    std::lock_guard lock(mutex);
    try {
        validateExecution(execution);
        execution = activeExecution(execution);
        if (solve(absent, execution) != PathStatus::success)
            return {report, {}};
        auto& cache = *this->state;
        NavigationFlowField field;
        field.entries.reserve(cache.g.size());
        for (std::size_t i = 0; i < cache.g.size(); ++i) {
            checkExecution(execution, report.expandedNodes);
            NavigationFlowEntry entry;
            entry.node = cache.topology->snapshot.nodes[i].id;
            entry.position = cache.topology->snapshot.nodes[i].bounds.center();
            entry.cost = cache.g[i].cost;
            entry.reachable = std::isfinite(entry.cost);
            entry.portalIndex = absent;
            if (entry.reachable && cache.best[i] != absent) {
                const auto index = cache.best[i];
                const auto& portal = cache.topology->snapshot.portals[index];
                entry.next = portal.to;
                entry.portalIndex = index;
                const auto origin = entry.position;
                auto delta = portal.exit - origin;
                if (delta.lengthSquared() == 0.0F)
                    delta = portal.entry - origin;
                if (delta.lengthSquared() == 0.0F)
                    delta = cache.topology->snapshot.nodes[cache.topology->edges[index].to]
                                .bounds.center()
                            - origin;
                entry.direction = delta.normalized();
            }
            field.entries.push_back(entry);
        }
        checkPublication(execution);
        field.info = report;
        if (field.info.status != PathStatus::success)
            field.entries.clear();
        return field;
    } catch (const QueryInterrupted& stopped) {
        describe(stopped.status, stopped.expanded);
        return {report, {}};
    }
}
PathStatus NavigationIncrementalRoutes::refresh(NavigationTopologyNodeId goal) {
    return impl_->refresh(goal, nullptr);
}
NavigationIncrementalResult NavigationIncrementalRoutes::find(NavigationTopologyNodeId start) {
    return impl_->find(start, nullptr);
}
NavigationFlowField NavigationIncrementalRoutes::flowField() {
    return impl_->field(nullptr);
}
incremental_detail::RouteNodesResult
incremental_detail::RouteExecution::writeNodes(NavigationIncrementalRoutes& routes,
                                               NavigationTopologyNodeId start,
                                               std::span<NavigationTopologyNodeId> output,
                                               const QueryControl& execution) {
    return routes.impl_->writeNodes(start, output, &execution);
}
PathStatus incremental_detail::RouteExecution::refresh(NavigationIncrementalRoutes& routes,
                                                       NavigationTopologyNodeId goal,
                                                       const QueryControl& execution) {
    return routes.impl_->refresh(goal, &execution);
}
NavigationIncrementalResult
incremental_detail::RouteExecution::find(NavigationIncrementalRoutes& routes,
                                         NavigationTopologyNodeId start,
                                         const QueryControl& execution) {
    return routes.impl_->find(start, &execution);
}
NavigationFlowField incremental_detail::RouteExecution::field(NavigationIncrementalRoutes& routes,
                                                              const QueryControl& execution) {
    return routes.impl_->field(&execution);
}
NavigationIncrementalInfo NavigationIncrementalRoutes::info() const {
    std::lock_guard lock(impl_->mutex);
    auto report = impl_->report;
    if (impl_->state && impl_->graph->generation() != impl_->state->topology->snapshot.generation)
        report.status = PathStatus::staleVolume;
    return report;
}
} // namespace rgn

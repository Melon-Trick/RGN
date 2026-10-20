#pragma once
#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/navigation/foundation/distance.h>
#include <rgn/planning/incremental/compute/batch_types.h>
#include <rgn/planning/incremental/route_state_kernel.h>
#include <rgn/world/topology/connectivity_snapshot.h>
#include <rgn/world/topology/indexed_adjacency.h>

#include <cstddef>
#include <cstdint>

namespace rgn::incremental_detail {
using compute_detail::Edge;
using foundation_detail::SharedBudgetAllocator;
using foundation_detail::SharedBudgetVector;
/// Materialized snapshot adapter for RouteGraphView. Contexts share immutable
/// topology; node IDs, distances, costs and incident-edge order are the existing
/// publication's values. O(1), allocation-free accessors; O(V+E) retained topology.
struct RouteTopology {
    explicit RouteTopology(const RetainedMemoryBudget* budget)
        : edges(SharedBudgetAllocator<Edge>(budget)), incoming(budget) {}
    // Read-only across independent routing contexts. Only costs, priorities and frontiers
    // belong to a mutable solver state; copying a route must not duplicate all its edges.
    connectivity_detail::Snapshot snapshot;
    SharedBudgetVector<Edge> edges;
    connectivity_detail::IndexedAdjacency incoming;
    const auto& indices() const {
        return snapshot.storage->indices;
    }
    const auto& outgoing() const noexcept {
        return snapshot.storage->outgoing;
    }
    [[nodiscard]] std::uint64_t nodeId(std::size_t node) const noexcept {
        return snapshot.nodes[node].id;
    }
    [[nodiscard]] double heuristic(std::size_t from, std::size_t to) const noexcept {
        return distanceScale
               * geometry_detail::distanceDouble(snapshot.nodes[from].bounds.center(),
                                                 snapshot.nodes[to].bounds.center());
    }
    [[nodiscard]] const Edge& edge(std::size_t index) const noexcept {
        return edges[index];
    }
    [[nodiscard]] auto outgoingEdges(std::size_t node) const noexcept {
        return outgoing()[node];
    }
    [[nodiscard]] auto incomingEdges(std::size_t node) const noexcept {
        return incoming[node];
    }
    double distanceScale{};
};
static_assert(RouteGraphView<RouteTopology>);
using RouteState = RouteStateKernel<RouteTopology>;

} // namespace rgn::incremental_detail

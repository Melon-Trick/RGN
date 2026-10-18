#pragma once
#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/navigation/foundation/distance.h>
#include <rgn/planning/incremental/compute/batch_types.h>
#include <rgn/planning/incremental/frontier_key.h>
#include <rgn/planning/incremental/search_policy.h>
#include <rgn/world/topology/connectivity_snapshot.h>
#include <rgn/world/topology/indexed_adjacency.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <utility>

namespace rgn::incremental_detail {
using compute_detail::Edge;
using foundation_detail::SharedBudgetAllocator;
using foundation_detail::SharedBudgetVector;
/// Shared retained topology and mutable LPA*/D* frontier. The caller serializes access;
/// immutable edges may be shared, while costs/keys belong to one context. This is
/// the common state kernel, not a separate search strategy or public entry point.
/// Keep the existing heap/edge primitives inline: extraction adds no allocation,
/// virtual dispatch or asymptotic work/storage. V nodes/E edges retain O(V+E)
/// topology and O(V) mutable state; allocator/copy/retirement costs remain separate.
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
    const auto& outgoing() const {
        return snapshot.storage->outgoing;
    }
    double distanceScale{};
};
struct RouteState {
    using Score = compute_detail::Score;
    using Key = FrontierKey;
    explicit RouteState(const RetainedMemoryBudget* budget)
        : g(SharedBudgetAllocator<Score>(budget)), rhs(SharedBudgetAllocator<Score>(budget)),
          keys(SharedBudgetAllocator<Key>(budget)),
          best(SharedBudgetAllocator<std::size_t>(budget)),
          heap(SharedBudgetAllocator<std::size_t>(budget)),
          positions(SharedBudgetAllocator<std::size_t>(budget)) {}
    std::shared_ptr<const RouteTopology> topology;
    SharedBudgetVector<Score> g, rhs;
    SharedBudgetVector<Key> keys;
    SharedBudgetVector<std::size_t> best, heap, positions;
    std::size_t goal{}, reused{};
    bool batchReady{};
    std::size_t focus{noSearchFocus};
    double keyOffset{};

    double heuristic(std::size_t from, std::size_t to) const {
        return topology->distanceScale
               * geometry_detail::distanceDouble(topology->snapshot.nodes[from].bounds.center(),
                                                 topology->snapshot.nodes[to].bounds.center());
    }
    Key key(std::size_t node) const {
        const auto score = std::min(g[node], rhs[node]);
        return {score.cost + (focus == noSearchFocus ? 0.0 : heuristic(focus, node)) + keyOffset,
                score};
    }
    bool less(std::size_t a, std::size_t b) const {
        const auto ka = keys[a], kb = keys[b];
        return ka < kb
               || (ka == kb && topology->snapshot.nodes[a].id < topology->snapshot.nodes[b].id);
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
        if (pos == noSearchFocus)
            return;
        exchange(pos, heap.size() - 1);
        heap.pop_back();
        positions[node] = noSearchFocus;
        if (pos < heap.size())
            fix(pos);
    }
    void queue(std::size_t node) {
        if (g[node] == rhs[node]) {
            erase(node);
            return;
        }
        const bool queued = positions[node] != noSearchFocus;
        if (!queued) {
            positions[node] = heap.size();
            heap.push_back(node);
        }
        const auto nextKey = key(node);
        // Recompute the full key, including D* Lite's moved focus and offset.
        // An unchanged key cannot change the order of an already queued node:
        // its ID tie-break and all other heap keys remain fixed here.
        if (!incremental_detail::frontierNeedsRepair(queued, keys[node], nextKey))
            return;
        keys[node] = nextKey;
        fix(positions[node]);
    }
    void moveFocus(std::size_t start) {
        if (start == focus)
            return;
        if (start != noSearchFocus && focus != noSearchFocus) {
            keyOffset += heuristic(focus, start);
            focus = start;
            if (std::isfinite(keyOffset))
                return;
        }
        // Entering/leaving full-field mode changes the heuristic. Re-key only queued nodes;
        // g/rhs and all solved costs remain retained. A topology refresh builds its own heap.
        focus = start;
        keyOffset = 0;
        for (const auto node : heap)
            keys[node] = key(node);
        std::make_heap(heap.begin(), heap.end(), [this](auto a, auto b) { return less(b, a); });
        for (std::size_t i = 0; i < heap.size(); ++i)
            positions[heap[i]] = i;
    }
    void update(std::size_t node) {
        Score value;
        auto selected = noSearchFocus;
        if (node == goal)
            value = {0.0, 0};
        else
            for (const auto index : topology->outgoing()[node]) {
                const auto& edge = topology->edges[index];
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
    // A changed successor affects only this edge. Published outgoing lists
    // are in ascending portal order; the lowest index preserves the full scan's
    // first-equal tie. Rescan if the selected edge worsens (including rounded
    // costs with changed hops). Always refresh the queue, even for unchanged rhs,
    // so D* Lite's lazy keys and bounded continuation keep their old semantics.
    // Repair visits all incoming edges before its next budget check/publication.
    void updateEdge(std::size_t index) {
        const auto& edge = topology->edges[index];
        const auto node = edge.from;
        if (node == goal) {
            queue(node);
            return;
        }
        Score candidate;
        const bool reachable = std::isfinite(g[edge.to].cost);
        if (reachable)
            candidate = {edge.cost + g[edge.to].cost, g[edge.to].hops + 1};
        if (best[node] == index && candidate > rhs[node]) {
            update(node);
            return;
        }
        if (reachable
            && (candidate < rhs[node] || (candidate == rhs[node] && index < best[node]))) {
            rhs[node] = candidate;
            best[node] = index;
        }
        queue(node);
    }
    template <class Execution>
    std::size_t repair(std::size_t start, std::size_t budget, Execution execution) {
        std::size_t expanded{};
        while (!heap.empty() && expanded < budget) {
            // Interrupt only between complete node/incident-edge updates. Heap, g/rhs
            // and predecessor repair remain mutually consistent for a resumed call.
            execution.check(expanded);
            if (start != noSearchFocus && !(keys[heap.front()] < key(start))
                && rhs[start] == g[start])
                break;
            const auto node = heap.front();
            const auto previousKey = keys[node];
            erase(node);
            ++expanded;
            // D* Lite keeps old lower-bound keys after the source moves. Refresh them lazily;
            // this work consumes the same budget as an ordinary expansion.
            if (previousKey < key(node)) {
                queue(node);
                continue;
            }
            if (g[node] > rhs[node])
                g[node] = rhs[node];
            else {
                g[node] = {};
                update(node);
            }
            for (const auto edge : topology->incoming[node])
                updateEdge(edge);
        }
        return expanded;
    }
    bool ready(std::size_t start) const {
        if (start == noSearchFocus)
            return heap.empty();
        return g[start] == rhs[start] && (heap.empty() || !(keys[heap.front()] < key(start)));
    }
};

} // namespace rgn::incremental_detail

#pragma once

#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/planning/incremental/frontier_key.h>

#include <algorithm>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <ranges>
#include <type_traits>
#include <utility>

namespace rgn::incremental_detail {
/// Static graph-view port for the common reverse LPA*/D* Lite repair kernel.
/// Node indices and unique node IDs are stable for the state lifetime. Edge IDs
/// identify directed edges; each adjacency enumerates every incident live edge
/// once, in ascending ID order (the first equal-cost edge wins). Parallel and
/// self edges are allowed. Live costs are finite and nonnegative; blocked edge
/// IDs are absent from both adjacency ranges. edge() may still address them.
/// The heuristic is finite, nonnegative, consistent for every live edge and zero
/// at equal nodes. All accessors/range operations are pure, allocation-free and
/// nonthrowing. Value accessors are O(1); adjacency traversal cost is view-specific.
/// Ranges borrow the retained graph or own only their traversal state.
/// The graph is immutable during repair. Between calls, callers must update every
/// affected predecessor after cost/adjacency changes; node/edge identities and the
/// heuristic stay fixed. Focus changes go through moveFocus. Callers serialize
/// mutation and keep the graph, borrowed backing storage and budget alive; no
/// host callback is invoked.
/// A concept checks signatures, while the shared tests check these semantic duties.
template <class Range>
concept RouteEdgeIndices =
    std::ranges::input_range<Range>
    && std::convertible_to<std::ranges::range_reference_t<Range>, std::size_t>;

template <class Value>
concept RouteEdgeValue = std::same_as<std::remove_cvref_t<Value>, compute_detail::Edge>;

template <class Graph>
concept RouteGraphView = requires(const Graph& graph, std::size_t node, std::size_t index) {
    { graph.nodeId(node) } noexcept -> std::same_as<std::uint64_t>;
    { graph.heuristic(node, node) } noexcept -> std::same_as<double>;
    { graph.edge(index) } noexcept -> RouteEdgeValue;
    { graph.outgoingEdges(node) } noexcept -> RouteEdgeIndices;
    { graph.incomingEdges(node) } noexcept -> RouteEdgeIndices;
};

using foundation_detail::SharedBudgetAllocator;
using foundation_detail::SharedBudgetVector;
/// One shared kernel, specialized through the graph-view contract without virtual
/// dispatch or an algorithm copy. Retains O(V) mutable state for V nodes; graph
/// storage belongs to the view. Heap operations cost O(log V). If T_out(v) is
/// the view traversal work for node v, update costs O(T_out(v) + log V); repair
/// traverses incoming edges per expanded node (a worsened selected successor
/// may rescan its outgoing range). This includes skipped entries in computed
/// ranges, not just the number of live edges. Allocation, graph construction,
/// destruction/reclamation and the Execution::check callback are excluded from those bounds. This
/// extraction preserves the existing work, tie order, cancellation boundaries and budgets; it
/// claims no asymptotic or measured CPU improvement.
template <RouteGraphView Graph>
struct RouteStateKernel {
    using Score = compute_detail::Score;
    using Key = FrontierKey;
    explicit RouteStateKernel(const RetainedMemoryBudget* budget)
        : g(SharedBudgetAllocator<Score>(budget)), rhs(SharedBudgetAllocator<Score>(budget)),
          keys(SharedBudgetAllocator<Key>(budget)),
          best(SharedBudgetAllocator<std::size_t>(budget)),
          heap(SharedBudgetAllocator<std::size_t>(budget)),
          positions(SharedBudgetAllocator<std::size_t>(budget)) {}
    std::shared_ptr<const Graph> topology;
    SharedBudgetVector<Score> g, rhs;
    SharedBudgetVector<Key> keys;
    SharedBudgetVector<std::size_t> best, heap, positions;
    std::size_t goal{}, reused{};
    bool batchReady{};
    std::size_t focus{noSearchFocus};
    double keyOffset{};

    double heuristic(std::size_t from, std::size_t to) const {
        return topology->heuristic(from, to);
    }
    Key key(std::size_t node) const {
        const auto score = std::min(g[node], rhs[node]);
        return {score.cost + (focus == noSearchFocus ? 0.0 : heuristic(focus, node)) + keyOffset,
                score};
    }
    bool less(std::size_t a, std::size_t b) const {
        const auto ka = keys[a], kb = keys[b];
        return ka < kb || (ka == kb && topology->nodeId(a) < topology->nodeId(b));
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
            for (const auto index : topology->outgoingEdges(node)) {
                const auto& edge = topology->edge(index);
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
        const auto& edge = topology->edge(index);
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
            for (const auto edge : topology->incomingEdges(node))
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

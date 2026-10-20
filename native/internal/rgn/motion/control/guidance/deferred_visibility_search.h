#pragma once

#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/motion/control/guidance/deferred_visibility_graph.h>
#include <rgn/motion/control/navigation_stationary_ground.h>
#include <rgn/planning/incremental/navigation_compute_backend.h>
#include <rgn/planning/incremental/route_state_kernel.h>
#include <rgn/planning/incremental/search_policy.h>

#include <cmath>
#include <concepts>
#include <cstddef>
#include <memory>
#include <span>

namespace rgn::guidance_detail {
/// Capability of this implementation, reused by composition and private admission.
[[nodiscard]] inline bool
supportsDeferredVisibility(const NavigationIncrementalSettings& settings) noexcept {
    const auto policy = incremental_detail::searchPolicy(settings.algorithm);
    return settings.computeBackend == NavigationComputeBackend::cpu && policy && !policy(0).batch;
}
/// Synchronous borrowed geometry/control port. chord certifies the WHOLE chord
/// against immutable body observations and terrain, debiting the owner's shared
/// quotas. check polls absolute controls. Exceptions propagate without publishing
/// output. No oracle is called from graph accessors or the common search kernel.
template <class Oracle>
concept DeferredVisibilityOracle = requires(Oracle& oracle, Vec3 from, Vec3 to) {
    { oracle.check() } -> std::same_as<void>;
    { oracle.chord(from, to) } -> std::same_as<bool>;
};
using DeferredVisibilityState = incremental_detail::RouteStateKernel<DeferredVisibilityGraph>;
struct DeferredCandidateResult {
    enum class State {
        certified,
        changed,
        invalid
    } state{State::invalid};
    std::size_t written{};
};
/// Certify one candidate of the shared repair state. A new rejection deletes both
/// directed arcs and updates both affected predecessors, between kernel repairs.
/// V nodes: O(V) traversal/ID writes plus at most O(V) row work per affected
/// endpoint, O(1) auxiliary storage. Geometry callbacks/allocations and caller
/// staging/retirement keep their costs; no live output is published or refunded.
template <DeferredVisibilityOracle Oracle>
DeferredCandidateResult inspectDeferredCandidate(std::span<const NavigationConnectivityNode> nodes,
                                                 std::span<NavigationTopologyNodeId> ids,
                                                 DeferredVisibilityState& state,
                                                 DeferredVisibilityGraph& graph,
                                                 Oracle& oracle) {
    std::size_t written{};
    for (std::size_t cursor = 0;;) {
        oracle.check();
        if (written >= nodes.size())
            return {};
        ids[written++] = nodes[cursor].id;
        if (cursor == state.goal)
            return {DeferredCandidateResult::State::certified, written};
        const auto selected = state.best[cursor];
        if (selected == incremental_detail::noSearchFocus)
            return {};
        const auto edge = graph.edge(selected);
        if (graph.visibility(edge.from, edge.to) == DeferredVisibilityGraph::Visibility::unknown) {
            const bool clear = oracle.chord(nodes[edge.from].bounds.min, nodes[edge.to].bounds.min);
            graph.resolve(edge.from, edge.to, clear);
            if (!clear) {
                state.update(edge.from);
                state.update(edge.to);
                return {DeferredCandidateResult::State::changed, 0};
            }
        }
        cursor = edge.to;
    }
}

/// Private route preparation only. Nodes have source first and goal second;
/// ids is disjoint staging with at least nodes.size() slots. The caller owns
/// final source/control guards and atomic output publication. Only CPU incremental
/// repair policies are compatible; batch/device representations remain distinct.
/// No fallback, new seeds or resource/expansion allowance is introduced here.
/// spent is disjoint caller-owned accounting: initialized to zero and updated
/// at complete repair checkpoints, also on exceptions. Completed work is never refunded.
template <DeferredVisibilityOracle Oracle>
NavigationStationaryGroundResult
solveDeferredVisibility(std::span<const NavigationConnectivityNode> nodes,
                        const NavigationIncrementalSettings& settings,
                        std::span<NavigationTopologyNodeId> ids,
                        Oracle& oracle,
                        std::size_t& spent) {
    spent = 0;
    const auto policy = incremental_detail::searchPolicy(settings.algorithm);
    if (!settings.valid() || !settings.memoryBudget || nodes.size() < 2
        || nodes.size() > settings.maximumNodes || ids.size() < nodes.size() || !policy
        || !supportsDeferredVisibility(settings))
        return {PathStatus::invalidRequest};
    const auto* ledger = settings.memoryBudget.get();
    auto graph = std::allocate_shared<DeferredVisibilityGraph>(
        foundation_detail::SharedBudgetAllocator<DeferredVisibilityGraph>(ledger),
        nodes,
        ledger,
        settings.maximumPortals,
        [&] { oracle.check(); });
    DeferredVisibilityState state(ledger);
    state.topology = graph;
    const auto n = nodes.size();
    state.g.resize(n);
    state.rhs.resize(n);
    state.keys.resize(n);
    state.best.resize(n, incremental_detail::noSearchFocus);
    state.positions.resize(n, incremental_detail::noSearchFocus);
    state.heap.reserve(n);
    state.goal = 1;
    state.focus = policy(0).focus;
    for (std::size_t node = 0; node < n; ++node) {
        oracle.check();
        state.update(node);
    }
    struct Execution {
        Oracle& oracle;
        std::size_t& spent;
        std::size_t base;
        void check(std::size_t completed = 0) const {
            spent = base + completed;
            oracle.check();
        }
    };
    for (;;) {
        // V vertices, U evaluated unordered edges, X cumulative expansions:
        // use the EXISTING repair kernel and debit every repair to one X cap.
        // Graph storage O(V^2) bytes, state/IDs O(V). A row traversal costs O(V),
        // even when many pairs are rejected. Initial updates O(V^2); later work
        // is the kernel's row/heap work plus O(V) per changed endpoint and O(V)
        // per candidate walk. At most V(V-1)/2 geometric evaluations occur here;
        // each new rejection permanently removes a pair before the next repair.
        // No O(V^2*B) eager geometry scan: only U chords visit B bodies, O(U*B)
        // plus terrain callbacks. This can trade more vertex work for fewer
        // expensive oracles; it is not a worst-case time improvement. Allocator,
        // callback/output/reclamation costs separate. Evidence:
        // ground-deferred-visibility-20261020.
        const auto base = spent;
        spent =
            base
            + state.repair(0, settings.maximumExpansions - base, Execution{oracle, spent, base});
        if (!state.ready(0))
            return {PathStatus::budgetExceeded, 0, spent};
        if (!std::isfinite(state.g[0].cost))
            return {PathStatus::noPath, 0, spent};
        const auto candidate = inspectDeferredCandidate(nodes, ids, state, *graph, oracle);
        if (candidate.state == DeferredCandidateResult::State::invalid)
            return {PathStatus::invalidRequest, 0, spent};
        if (candidate.state == DeferredCandidateResult::State::certified)
            return {PathStatus::success, candidate.written, spent};
    }
}
} // namespace rgn::guidance_detail

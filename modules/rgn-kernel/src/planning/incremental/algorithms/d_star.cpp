// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/session.h"

namespace rgn::incremental_detail {
namespace {
class DStar final : public RepairSession<DStar, Family::original> {
public:
    using RepairSession<DStar, Family::original>::RepairSession;
    static constexpr bool backward = true;
    double bound(SearchState state, View& view) {
        return heuristic(state, request_.terminal, view);
    }
    void initialize(View& view) {
        insertOriginal(*find(request_.terminal), {0, 0}, view);
    }
    bool step(View& view) {
        const auto goal = find(request_.initial);
        require(bool(goal), SearchStatus::invalidSource);

        const auto& start = nodes_[*goal];
        if (heap_.empty()
            || (start.discovered && !start.position && !(nodes_[heap_.front()].key < start.g))) {
            finish(*goal, view);
            return false;
        }
        charge(view);
        const auto current = heap_.front();
        const auto old = nodes_[current].key;
        remove(current, view);
        ++search_.statistics.expansions;
        processOriginal(current, old, view);

        return true;
    }
    void refresh(SearchState state, View& view, bool keep = false) {
        modifyOriginal(state, view, keep);
    }

private:
    std::size_t originalNode(SearchState state, View& view) {
        if (const auto old = find(state))
            return *old;
        charge(view);
        require(nodes_.size() < limits_.maximumStates, SearchStatus::stateLimit);
        // N retained IDs: expected amortized O(1), O(N) worst relocation/hash.
        // Indexes survive relocation; no maximal heuristic/rhs payload in this
        // family's records. Peak accounts for simultaneous old/new buffers.
        const auto index = nodes_.size();
        nodes_.push_back(Node{state, {}, {}, {}, 0, {}, false});
        indices_.emplace(state.value, index);
        return index;
    }
    std::pmr::vector<SearchArc>
    originalArcs(SearchState state, SearchAdjacency direction, View& view) {
        auto result = arcs(state, direction, view);
        for (const auto& edge : result)
            validate(edge, view);
        // D original directed actions: after the common O(D log D) sort, O(D)
        // in-place dominance reduction/O(1) extra memory. Complete endpoint
        // states make a more expensive parallel action dominated. Keep the
        // cheapest ORIGINAL action, priority then stable action ID on ties.
        // Provider validation/allocations are additional, never inverse physics.
        std::size_t kept{};
        for (std::size_t i = 0; i < result.size();) {
            auto best = result[i++];
            while (i < result.size() && result[i].from == best.from
                   && result[i].target == best.target) {
                charge(view);
                const auto& edge = result[i++];
                if (edge.cost < best.cost
                    || (edge.cost == best.cost
                        && (edge.priority > best.priority
                            || (edge.priority == best.priority
                                && edge.action.value < best.action.value))))
                    best = edge;
            }
            result[kept++] = best;
        }
        result.resize(kept);
        return result;
    }
    void insertOriginal(std::size_t index, Distance next, View& view) {
        charge(view);
        auto& node = nodes_[index];
        // INSERT of original D*: NEW -> next; OPEN -> min(old key,next);
        // CLOSED -> min(old h,next). Position encodes OPEN, discovered encodes
        // NEW/CLOSED. Q entries: O(log Q), O(1) metadata, one entry per state.
        node.key = !node.discovered ? next : std::min(node.position ? node.key : node.g, next);
        node.g = next;
        node.discovered = true;
        if (!node.position) {
            require(heap_.size() < limits_.maximumQueuedEntries, SearchStatus::frontierLimit);
            heap_.push_back(index);
            node.position = heap_.size() - 1;
        }
        fix(*node.position, view);
    }
    void attachOriginal(std::size_t state, std::size_t next, const SearchArc& edge, View& view) {
        auto& node = nodes_[state];
        const auto changed = node.priority != edge.priority;
        node.parent = Parent{next, edge.action, edge.cost};
        node.priority = edge.priority;
        // Equal-cost action replacement is still semantic data. Repair heap
        // priority when OPEN; never leave a removed parallel action published.
        if (changed && node.position)
            fix(*node.position, view);
    }
    void modifyOriginal(SearchState state, View& view, bool keep) {
        charge(view);
        auto existing = find(state);
        const auto live = present(state, view);
        if (!existing) {
            if (!keep)
                return;
            require(live, SearchStatus::invalidSource);
            existing = originalNode(state, view);
        }
        if (keep)
            return;
        const auto index = *existing;
        if (!nodes_[index].discovered)
            return;
        Distance next;
        if (live && state == request_.terminal)
            next = {0, 0};
        else if (live && nodes_[index].parent) {
            const auto target = nodes_[nodes_[index].parent->index].state;
            const auto outgoing = originalArcs(state, SearchAdjacency::outgoing, view);
            for (const auto& edge : outgoing)
                if (edge.target == target) {
                    const auto successor = nodes_[index].parent->index;
                    next = extend(nodes_[successor].g, edge.cost, memory_);
                    attachOriginal(index, successor, edge, view);
                    break;
                }
        }
        if (!next.cost.finite())
            nodes_[index].parent.reset();
        // Complete batches include both endpoints of removed arcs/states. Seed
        // their old descendant even when new adjacency no longer enumerates it.
        // Historical key retains the old lower bound for the ensuing RAISE.
        insertOriginal(index, next, view);
    }
    void processOriginal(std::size_t current, Distance old, View& view) {
        // Original PROCESS-STATE: k<h is RAISE, k==h is LOWER. Strictly
        // positive (exact cost,hops) edges preserve monotonic backpointer order
        // even with zero scalar prices. No rhs, km, heuristic key or restart.
        // D outgoing + I incoming actions: O(D log D + I log I) collection/
        // reduction, O(D log I) cross-direction checks plus O((D+I) log Q)
        // queue work, O(D+I) temporary arcs. Hash/PMR/provider costs additional.
        const auto state = nodes_[current].state;
        const auto outgoing = originalArcs(state, SearchAdjacency::outgoing, view);
        const auto incoming = originalArcs(state, SearchAdjacency::incoming, view);
        if (old < nodes_[current].g) {
            for (const auto& edge : outgoing) {
                charge(view);
                const auto next = find(edge.target);
                if (!next)
                    continue;
                const auto proposed = extend(nodes_[*next].g, edge.cost, memory_);
                if (!(old < nodes_[*next].g) && proposed < nodes_[current].g) {
                    attachOriginal(current, *next, edge, view);
                    nodes_[current].g = proposed;
                }
            }
        }
        const auto lower = old == nodes_[current].g;
        for (const auto& edge : incoming) {
            charge(view);
            const auto previous = originalNode(edge.from, view);
            const auto proposed = extend(nodes_[current].g, edge.cost, memory_);
            const auto child = nodes_[previous].parent && nodes_[previous].parent->index == current;
            if (!nodes_[previous].discovered || (child && nodes_[previous].g != proposed)
                || (lower && !child && proposed < nodes_[previous].g)) {
                attachOriginal(previous, current, edge, view);
                insertOriginal(previous, proposed, view);
            } else if (child) {
                attachOriginal(previous, current, edge, view);
            } else if (!lower && proposed < nodes_[previous].g)
                insertOriginal(current, nodes_[current].g, view);
        }
        if (!lower)
            for (const auto& edge : outgoing) {
                charge(view);
                const auto next = find(edge.target);
                if (!next)
                    continue;
                const auto& node = nodes_[*next];
                if ((node.parent && node.parent->index == current) || !node.discovered
                    || node.position || !(old < node.g))
                    continue;
                if (!(extend(node.g, edge.cost, memory_) < nodes_[current].g))
                    continue;
                // The L23 branch applies only when L15-L21 did not handle this
                // neighbor. Binary search the reduced ORIGINAL reverse incidence;
                // no O(N^2) reverse graph or synthesized movement is retained.
                const auto reverse =
                    std::lower_bound(incoming.begin(),
                                     incoming.end(),
                                     edge.target,
                                     [&](const SearchArc& arc, SearchState target) {
                                         charge(view);
                                         return arc.from.value < target.value;
                                     });
                if (reverse != incoming.end() && reverse->from == edge.target
                    && extend(nodes_[current].g, reverse->cost, memory_) < node.g)
                    continue;
                insertOriginal(*next, node.g, view);
            }
    }
};
static_assert(sizeof(DStar) == sizeof(RepairSession<DStar, Family::original>));
}
} // namespace rgn::incremental_detail

namespace rgn::search_detail {
std::unique_ptr<IncrementalSearchSession>
makeDStar(std::shared_ptr<const RevisableSearchGraph> graph,
          IncrementalSearchRequest request,
          IncrementalSearchLimits limits,
          WorkBudget& work,
          std::pmr::memory_resource& memory) {
    return std::make_unique<incremental_detail::DStar>(
        std::move(graph), request, limits, work, memory);
}
} // namespace rgn::search_detail

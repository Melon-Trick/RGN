// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "session.h"

namespace rgn::incremental_detail {
// The g/rhs recurrence is shared by forward LPA* and backward D* Lite.
// Final classes own direction and heuristic semantics, not copies of this core.
template <class Algorithm>
class ConsistentSession : public RepairSession<Algorithm, Family::consistent> {
protected:
    using Base = RepairSession<Algorithm, Family::consistent>;
    using typename Base::View;
    using typename Base::Node;
    using Base::algorithm;
    using Base::arcs;
    using Base::backward;
    using Base::charge;
    using Base::find;
    using Base::finish;
    using Base::fix;
    using Base::heap_;
    using Base::limits_;
    using Base::memory_;
    using Base::nodes_;
    using Base::present;
    using Base::remove;
    using Base::request_;
    using Base::search_;
    using Base::indices_;
    using Base::km_;
    using Base::validate;

public:
    using Base::Base;
    void initialize(View&) {}
    bool step(View& view) {
        const auto goal = find(backward() ? request_.initial : request_.terminal);
        require(bool(goal), SearchStatus::invalidSource);

        const auto& terminal = nodes_[*goal];
        if ((heap_.empty() || !(nodes_[heap_.front()].key < key(terminal, view)))
            && terminal.g == terminal.rhs) {
            finish(*goal, view);
            return false;
        }
        require(!heap_.empty(), SearchStatus::invalidSource);
        charge(view);
        const auto current = heap_.front();
        if (backward()) {
            const auto fresh = key(nodes_[current], view), old = nodes_[current].key;
            // Q entries: one O(log Q) indexed adjustment when an old
            // lower-bound key is popped. No O(N) rekey on start motion,
            // O(1) extra retained fields; bound/PMR costs additional.
            require(!(fresh < old), SearchStatus::invalidSource);
            if (old < fresh) {
                nodes_[current].key = fresh;
                fix(0, view);
                ++search_.statistics.staleEntries;
                return true;
            }
        }
        remove(current, view);
        ++search_.statistics.expansions;
        if (nodes_[current].rhs < nodes_[current].g)
            nodes_[current].g = nodes_[current].rhs;
        else {
            nodes_[current].g = {};
            refresh(nodes_[current].state, view);
        }
        const auto outgoing =
            arcs(nodes_[current].state,
                 backward() ? SearchAdjacency::incoming : SearchAdjacency::outgoing,
                 view);
        // For affected v, refresh rescans their opposite incident degree d(v)
        // (incoming in LPA*, outgoing in D* Lite):
        // sum O(d(v) log d(v) + d(v) + log Q), NOT O(outdegree).
        // O(outdegree + max d(v)) scratch; source/allocator costs extra.
        // Deliberately no retained reverse graph per session/agent.
        for (const auto& edge : outgoing) {
            validate(edge, view);
            refresh(backward() ? edge.from : edge.target, view);
        }

        return true;
    }
    void refresh(SearchState state, View& view, bool keep = false) {

        charge(view);
        auto existing = find(state);
        if (!present(state, view)) {
            if (existing) {
                auto& node = nodes_[*existing];
                node.rhs = {};
                node.parent.reset();
                node.priority = 0;
                queue(*existing, view);
            }
            return;
        }
        const auto estimate = algorithm().bound(state, view);
        Distance rhs;
        std::optional<Parent> parent;
        int priority{};
        if (state == (backward() ? request_.terminal : request_.initial))
            rhs = {0, 0};
        else {
            const auto incoming = arcs(
                state, backward() ? SearchAdjacency::outgoing : SearchAdjacency::incoming, view);
            for (const auto& edge : incoming) {
                validate(edge, view);
                if (const auto predecessor = find(backward() ? edge.target : edge.from)) {
                    const auto proposed = extend(nodes_[*predecessor].g, edge.cost, memory_);
                    if (proposed < rhs
                        || (proposed == rhs && proposed.cost.finite()
                            && edge.priority > priority)) {
                        rhs = proposed;
                        parent = Parent{*predecessor, edge.action, edge.cost};
                        priority = edge.priority;
                    }
                }
            }
        }
        if (!existing) {
            if (!keep && !rhs.cost.finite())
                return;
            require(nodes_.size() < limits_.maximumStates, SearchStatus::stateLimit);
            // N records: expected amortized O(1) vector/hash insertion, O(N)
            // worst-case relocation/rehash or hash lookup, not a CPU deadline.
            // Old/new buffers coexist under the retained quota during growth.
            // Stable indexes avoid pointers invalidated by vector relocation.
            const auto index = nodes_.size();
            nodes_.push_back(Node{state, estimate, {}, {}, {}, {}, 0, {}});
            indices_.emplace(state.value, index);
            existing = index;
        }
        auto& node = nodes_[*existing];
        node.rhs = rhs;
        node.parent = parent;
        node.priority = priority;
        queue(*existing, view);
    }

private:
    Key key(const Node& node, View& view) {
        const auto best = std::min(node.g, node.rhs);
        if (!best.cost.finite())
            return {};
        const auto estimated = detail::BinaryCost::sum(
            best.cost,
            detail::BinaryCost(backward() ? algorithm().bound(node.state, view) : node.bound),
            memory_);
        require(bool(estimated), SearchStatus::numericRange);
        const auto shifted =
            backward() ? detail::BinaryCost::sum(*estimated, km_, memory_) : estimated;
        require(bool(shifted), SearchStatus::numericRange);
        return {{*shifted, best.steps}, best};
    }
    void queue(std::size_t index, View& view) {
        charge(view);
        nodes_[index].key = key(nodes_[index], view);
        if (nodes_[index].g == nodes_[index].rhs) {
            remove(index, view);
            return;
        }
        if (!nodes_[index].position) {
            require(heap_.size() < limits_.maximumQueuedEntries, SearchStatus::frontierLimit);
            heap_.push_back(index);
            nodes_[index].position = heap_.size() - 1;
        }
        fix(*nodes_[index].position, view);
    }
};
} // namespace rgn::incremental_detail

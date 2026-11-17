// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/search_graph.h>

namespace rgn::search_detail {
// Goal-free view for traversal over either direction of the original arcs.
class GraphSpace final : public SearchSpace {
public:
    GraphSpace(const RevisableSearchGraph& graph, SearchAdjacency adjacency) noexcept
        : graph_(graph), adjacency_(adjacency) {}
    SourceRevision revision() const noexcept override {
        return graph_.revision();
    }
    SearchEvaluation evaluate(SearchState state, WorkContext& context) override {
        const auto presence = graph_.presence(state, context);
        return {presence.status == SearchSourceStatus::ready && !presence.present
                    ? SearchSourceStatus::invalid
                    : presence.status,
                false,
                0};
    }
    SearchSourceStatus
    expand(SearchState state, SearchTransitionSink& sink, WorkContext& context) override {
        ArcPort port(state, adjacency_, sink);
        const auto status = graph_.arcs(state, adjacency_, port, context);
        return port.invalid ? SearchSourceStatus::invalid : status;
    }
    SearchSourceStatus exhaustionStatus() const noexcept override {
        return graph_.exhaustionStatus();
    }

private:
    class ArcPort final : public SearchArcSink {
    public:
        ArcPort(SearchState state, SearchAdjacency adjacency, SearchTransitionSink& sink) noexcept
            : state_(state), adjacency_(adjacency), sink_(sink) {}
        bool offer(const SearchArc& arc) override {
            const bool outgoing = adjacency_ == SearchAdjacency::outgoing;
            if (stopped_ || (outgoing ? arc.from : arc.target) != state_) {
                invalid = true;
                stopped_ = true;
                return false;
            }
            stopped_ = !sink_.offer(
                {outgoing ? arc.target : arc.from, arc.action, arc.cost, arc.priority});
            return !stopped_;
        }
        bool invalid{};

    private:
        SearchState state_;
        SearchAdjacency adjacency_;
        SearchTransitionSink& sink_;
        bool stopped_{};
    };
    const RevisableSearchGraph& graph_;
    SearchAdjacency adjacency_;
};
} // namespace rgn::search_detail

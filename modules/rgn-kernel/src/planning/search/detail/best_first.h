// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/search.h>
#include <rgn/planning/search_shortcut.h>
#include <rgn/planning/destination_field.h>
#include <rgn/support/quota_resource.h>
#include "../../../support/binary_cost.h"
#include <memory>
#include <optional>
#include <vector>

namespace rgn::search_detail {
// Immutable native ranking, fixed through the query lifetime. The functions
// live in their strategy's translation unit; no captured state or allocation.
// One indirect call per relaxed state, in addition to exact arithmetic costs.
using SearchRanking = std::optional<detail::BinaryCost> (*)(const detail::BinaryCost&,
                                                            double heuristic,
                                                            std::pmr::memory_resource&);
struct ParentLabel {
    SearchState state;
    const detail::BinaryCost& cost;
};
struct Relaxation {
    detail::BinaryCost cost;
    SearchState parent;
    SearchAction action;
    int priority;
};
using ParentRelaxation = SearchSourceStatus (*)(
    SearchShortcutSource&, ParentLabel, SearchState target, WorkContext&, Relaxation&);
using ShortcutProposal = bool (*)(ParentLabel, SearchState, const detail::BinaryCost&) noexcept;
struct ShortcutPolicy {
    ParentRelaxation relax{};
    SearchShortcutSource* source{};
    // When present, the parent cost is a lower bound with no action yet.
    ShortcutProposal propose{};
};
SearchSourceStatus
confirmShortcut(SearchShortcutSource&, ParentLabel, SearchState target, WorkContext&, Relaxation&);
std::optional<detail::BinaryCost>
estimatedTotal(const detail::BinaryCost&, double heuristic, std::pmr::memory_resource&);
std::unique_ptr<SearchQuery> makeBestFirst(SearchRanking,
                                           SearchSpace&,
                                           SearchState,
                                           WorkBudget&,
                                           SearchLimits,
                                           std::pmr::memory_resource&,
                                           ShortcutPolicy = {});
struct DestinationEntry {
    SearchState state;
    DestinationStep step;
};
// Internal exhaustive mode uses a source with no goal predicate. Export
// parents only after successful exhaustion into builder-owned storage.
SearchReport exhaustBestFirst(SearchRanking,
                              SearchSpace&,
                              SearchState,
                              WorkBudget&,
                              SearchLimits,
                              std::pmr::memory_resource&,
                              std::pmr::vector<DestinationEntry>&);
SearchReport collectDijkstra(SearchSpace&,
                             SearchState,
                             WorkBudget&,
                             SearchLimits,
                             std::pmr::memory_resource&,
                             std::pmr::vector<DestinationEntry>&);

class DistanceVisitor {
public:
    virtual ~DistanceVisitor() = default;
    // The graph and visitor share the quota resource. A retained exact distance
    // may share coefficients with the traversal, so that resource must outlive
    // both. Return inProgress to continue or found to stop with no path copy.
    virtual SearchStatus settle(SearchState, const detail::BinaryCost&, WorkContext&) = 0;
};
SearchReport visitBestFirst(SearchRanking,
                            SearchSpace&,
                            SearchState,
                            WorkBudget&,
                            SearchLimits,
                            QuotaResource&,
                            DistanceVisitor&);
SearchReport visitDijkstra(
    SearchSpace&, SearchState, WorkBudget&, SearchLimits, QuotaResource&, DistanceVisitor&);
} // namespace rgn::search_detail

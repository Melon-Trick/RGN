// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/search.h>
#include <rgn/planning/destination_field.h>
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
std::unique_ptr<SearchQuery> makeBestFirst(SearchRanking,
                                           SearchSpace&,
                                           SearchState,
                                           WorkBudget&,
                                           SearchLimits,
                                           std::pmr::memory_resource&);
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
} // namespace rgn::search_detail

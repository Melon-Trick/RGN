// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/search_registry.h>
namespace rgn::search_detail {
std::unique_ptr<SearchQuery>
makeAStar(SearchSpace&, SearchState, WorkBudget&, SearchLimits, std::pmr::memory_resource&);
std::unique_ptr<SearchQuery>
makeDijkstra(SearchSpace&, SearchState, WorkBudget&, SearchLimits, std::pmr::memory_resource&);
std::unique_ptr<SearchQuery>
makeThetaStar(SearchSpace&, SearchState, WorkBudget&, SearchLimits, std::pmr::memory_resource&);
std::unique_ptr<SearchQuery>
makeLazyThetaStar(SearchSpace&, SearchState, WorkBudget&, SearchLimits, std::pmr::memory_resource&);
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/search_registry.h>
namespace rgn::search_detail {
std::unique_ptr<SearchQuery>
makeAStar(SearchSpace&, SearchState, WorkBudget&, SearchLimits, std::pmr::memory_resource&);
std::unique_ptr<SearchQuery>
makeDijkstra(SearchSpace&, SearchState, WorkBudget&, SearchLimits, std::pmr::memory_resource&);
}
namespace rgn {
class IncrementalSearchSession;
class RevisableSearchGraph;
struct IncrementalSearchRequest;
struct IncrementalSearchLimits;
namespace search_detail {
std::unique_ptr<IncrementalSearchSession> makeLpaStar(std::shared_ptr<const RevisableSearchGraph>,
                                                      IncrementalSearchRequest,
                                                      IncrementalSearchLimits,
                                                      WorkBudget&,
                                                      std::pmr::memory_resource&);
std::unique_ptr<IncrementalSearchSession> makeDStarLite(std::shared_ptr<const RevisableSearchGraph>,
                                                        IncrementalSearchRequest,
                                                        IncrementalSearchLimits,
                                                        WorkBudget&,
                                                        std::pmr::memory_resource&);
std::unique_ptr<IncrementalSearchSession> makeDStar(std::shared_ptr<const RevisableSearchGraph>,
                                                    IncrementalSearchRequest,
                                                    IncrementalSearchLimits,
                                                    WorkBudget&,
                                                    std::pmr::memory_resource&);
// Shared callback boundary semantics; unknown enum values remain invalid.
inline SearchStatus queryStatus(SearchSourceStatus status) noexcept {
    switch (status) {
        case SearchSourceStatus::missingData:
            return SearchStatus::missingData;
        case SearchSourceStatus::unsupported:
            return SearchStatus::unsupported;
        case SearchSourceStatus::workLimit:
            return SearchStatus::workLimit;
        case SearchSourceStatus::memoryLimit:
            return SearchStatus::memoryLimit;
        case SearchSourceStatus::stateLimit:
            return SearchStatus::stateLimit;
        case SearchSourceStatus::stale:
            return SearchStatus::stale;
        case SearchSourceStatus::allocationFailure:
            return SearchStatus::allocationFailure;
        case SearchSourceStatus::callbackFailure:
            return SearchStatus::callbackFailure;
        case SearchSourceStatus::numericRange:
            return SearchStatus::numericRange;
        default:
            return SearchStatus::invalidSource;
    }
}
}
}

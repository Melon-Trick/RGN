// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/incremental_search.h>

namespace rgn::search_detail {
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
} // namespace rgn::search_detail

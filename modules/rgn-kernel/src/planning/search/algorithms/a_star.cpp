// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/best_first.h"

namespace rgn::search_detail {
namespace {
std::optional<detail::BinaryCost> estimatedTotal(const detail::BinaryCost& cost,
                                                 double heuristic,
                                                 std::pmr::memory_resource& memory) {
    // A* ranks by exact g+h. Arithmetic is O(L) time, O(L) bounded result
    // storage, L<=33 words; small coefficients allocate nothing. Heap/hash,
    // graph callbacks, quota ownership and allocator costs belong to the common
    // backend. Admissibility is a graph contract; reopening stays shared.
    return detail::BinaryCost::sum(cost, detail::BinaryCost(heuristic), memory);
}
}
std::unique_ptr<SearchQuery> makeAStar(SearchSpace& source,
                                       SearchState start,
                                       WorkBudget& work,
                                       SearchLimits limits,
                                       std::pmr::memory_resource& upstream) {
    return makeBestFirst(estimatedTotal, source, start, work, limits, upstream);
}
} // namespace rgn::search_detail

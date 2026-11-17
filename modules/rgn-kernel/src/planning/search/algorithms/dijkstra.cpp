// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/best_first.h"

namespace rgn::search_detail {
namespace {
std::optional<detail::BinaryCost>
distanceOnly(const detail::BinaryCost& cost, double, std::pmr::memory_resource&) {
    // Dijkstra ranks solely by g: O(1) time/local storage, no arithmetic or
    // allocation. Wide costs share their existing immutable coefficient; this
    // does not copy its words. A large finite heuristic cannot overflow g+h
    // here. Source numeric checks, costs and owner protocol stay shared.
    return cost;
}
}
std::unique_ptr<SearchQuery> makeDijkstra(SearchSpace& source,
                                          SearchState start,
                                          WorkBudget& work,
                                          SearchLimits limits,
                                          std::pmr::memory_resource& upstream) {
    return makeBestFirst(distanceOnly, source, start, work, limits, upstream);
}
SearchReport collectDijkstra(SearchSpace& source,
                             SearchState root,
                             WorkBudget& work,
                             SearchLimits limits,
                             std::pmr::memory_resource& upstream,
                             std::pmr::vector<DestinationEntry>& output) {
    return exhaustBestFirst(distanceOnly, source, root, work, limits, upstream, output);
}
SearchReport visitDijkstra(SearchSpace& source,
                           SearchState start,
                           WorkBudget& work,
                           SearchLimits limits,
                           QuotaResource& memory,
                           DistanceVisitor& visitor) {
    return visitBestFirst(distanceOnly, source, start, work, limits, memory, visitor);
}
} // namespace rgn::search_detail

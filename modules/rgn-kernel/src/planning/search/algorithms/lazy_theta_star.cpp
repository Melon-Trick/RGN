// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/best_first.h"

namespace rgn::search_detail {
namespace {
bool proposeParent(ParentLabel parent,
                   SearchState target,
                   const detail::BinaryCost& confirmedCost) noexcept {
    // The directed motion cost can be zero, even for separated positions.
    // Use the settled prefix as the lower bound. No visibility or physical
    // callback runs here. One O(L) exact comparison and O(1) scratch for
    // L coefficient words. An equal bound cannot beat a confirmed arrival.
    return parent.state != target && parent.cost < confirmedCost;
}
}

std::unique_ptr<SearchQuery> makeLazyThetaStar(SearchSpace& source,
                                               SearchState start,
                                               WorkBudget& work,
                                               SearchLimits limits,
                                               std::pmr::memory_resource& upstream) {
    return makeBestFirst(
        estimatedTotal,
        source,
        start,
        work,
        limits,
        upstream,
        {confirmShortcut, dynamic_cast<SearchShortcutSource*>(&source), proposeParent});
}
} // namespace rgn::search_detail

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/best_first.h"

namespace rgn::search_detail {
namespace {
SearchSourceStatus relaxParent(SearchShortcutSource& source,
                               ParentLabel parent,
                               SearchState target,
                               WorkContext& context,
                               Relaxation& ordinary) {
    // A nonnegative shortcut cannot improve if its prefix already costs as
    // much as the ordinary edge. O(L) exact comparison for L coefficient
    // words, O(1) scratch. Otherwise one directed source call and O(L)
    // exact arithmetic; geometry and whole-body validation are source costs.
    if (parent.state == target || parent.cost >= ordinary.cost)
        return SearchSourceStatus::ready;
    return confirmShortcut(source, parent, target, context, ordinary);
}
}

std::unique_ptr<SearchQuery> makeThetaStar(SearchSpace& source,
                                           SearchState start,
                                           WorkBudget& work,
                                           SearchLimits limits,
                                           std::pmr::memory_resource& upstream) {
    return makeBestFirst(estimatedTotal,
                         source,
                         start,
                         work,
                         limits,
                         upstream,
                         {relaxParent, dynamic_cast<SearchShortcutSource*>(&source)});
}
} // namespace rgn::search_detail

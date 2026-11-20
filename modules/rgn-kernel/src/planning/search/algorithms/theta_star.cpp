// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/best_first.h"
#include <cmath>
#include <utility>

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
    const auto shortcut = source.shortcut(parent.state, target, context);
    if (shortcut.status != SearchSourceStatus::ready || !shortcut.transition)
        return shortcut.status;
    const auto& edge = *shortcut.transition;
    if (edge.target != target || !std::isfinite(edge.cost) || edge.cost < 0)
        return SearchSourceStatus::invalid;
    auto cost = detail::BinaryCost::sum(parent.cost, detail::BinaryCost(edge.cost), context.memory);
    if (!cost)
        return SearchSourceStatus::numericRange;
    // Both paths compete using their prepared costs. Directed models and
    // profile penalties need not satisfy the triangle inequality.
    if (*cost < ordinary.cost)
        ordinary = {std::move(*cost), parent.state, edge.action, edge.priority};
    return SearchSourceStatus::ready;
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

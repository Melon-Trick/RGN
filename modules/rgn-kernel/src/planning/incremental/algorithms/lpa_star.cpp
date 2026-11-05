// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/consistent.h"

namespace rgn::incremental_detail {
namespace {
class LpaStar final : public ConsistentSession<LpaStar> {
public:
    using ConsistentSession<LpaStar>::ConsistentSession;
    static constexpr bool backward = false;
    double bound(SearchState state, View& view) {
        const auto result = heuristic(state, request_.terminal, view);
        if (const auto old = find(state))
            require(nodes_[*old].bound == result, SearchStatus::invalidSource);
        return result;
    }
};
static_assert(sizeof(LpaStar) == sizeof(RepairSession<LpaStar, Family::consistent>));
}
} // namespace rgn::incremental_detail

namespace rgn::search_detail {
std::unique_ptr<IncrementalSearchSession>
makeLpaStar(std::shared_ptr<const RevisableSearchGraph> graph,
            IncrementalSearchRequest request,
            IncrementalSearchLimits limits,
            WorkBudget& work,
            std::pmr::memory_resource& memory) {
    return std::make_unique<incremental_detail::LpaStar>(
        std::move(graph), request, limits, work, memory);
}
} // namespace rgn::search_detail

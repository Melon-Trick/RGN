// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/consistent.h"

namespace rgn::incremental_detail {
namespace {
class DStarLite final : public ConsistentSession<DStarLite> {
public:
    using ConsistentSession<DStarLite>::ConsistentSession;
    static constexpr bool backward = true;
    double bound(SearchState state, View& view) {
        return heuristic(request_.initial, state, view);
    }
};
static_assert(sizeof(DStarLite) == sizeof(RepairSession<DStarLite, Family::consistent>));
}
} // namespace rgn::incremental_detail

namespace rgn::search_detail {
std::unique_ptr<IncrementalSearchSession>
makeDStarLite(std::shared_ptr<const RevisableSearchGraph> graph,
              IncrementalSearchRequest request,
              IncrementalSearchLimits limits,
              WorkBudget& work,
              std::pmr::memory_resource& memory) {
    return std::make_unique<incremental_detail::DStarLite>(
        std::move(graph), request, limits, work, memory);
}
} // namespace rgn::search_detail

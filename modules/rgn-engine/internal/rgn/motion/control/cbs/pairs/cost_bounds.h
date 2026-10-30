#pragma once
#include <rgn/motion/control/cbs/pairs/fixed_route_pair_cost_bound.h>
#include <rgn/motion/control/cbs/pairs/memoized_pair_cost_bound.h>
namespace rgn::coordination_detail {
// Relative-domain composition selects the canonical scalar relaxation. The
// reusable memoization owner depends only on its strategy contract.
template <CbsPairMinimumProbeStorage Storage>
using ReservationPairCostBoundStorage =
    CbsMemoizedPairCostBound<CbsFixedRoutePairCostBound<>, Storage>;
using ReservationPairCostBounds = ReservationPairCostBoundStorage<CbsPairEstimateSlots>;
} // namespace rgn::coordination_detail

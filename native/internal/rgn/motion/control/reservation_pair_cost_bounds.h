#pragma once
#include <rgn/motion/control/cbs/fixed_route_pair_cost_bound.h>
#include <rgn/motion/control/cbs/memoized_pair_cost_bound.h>
namespace rgn::coordination_detail {
// Relative-domain composition selects the canonical scalar relaxation. The
// reusable memoization owner depends only on its strategy contract.
using ReservationPairCostBounds = CbsMemoizedPairCostBound<CbsFixedRoutePairCostBound<>>;
} // namespace rgn::coordination_detail

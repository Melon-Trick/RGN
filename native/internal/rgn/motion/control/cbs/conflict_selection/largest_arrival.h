#pragma once
#include <rgn/motion/control/cbs/conflict_selection/rank_contract.h>
namespace rgn::coordination_detail {
// Implements CbsConflictRank with the canonical arrivals of both participants.
// Costs come from the same validated snapshot as the search objective. This
// preference changes only the next exhaustive partition, never its feasible set.
struct CbsLargestArrivalPairRank {
    template <class Context>
    double operator()(Context& context,
                      std::span<const motion_detail::ReservationDepartureOption> options,
                      std::size_t first,
                      std::size_t second) const {
        return context.cost(first, options[first]) + context.cost(second, options[second]);
    }
};
} // namespace rgn::coordination_detail

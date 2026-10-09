#pragma once

#include <rgn/motion/control/cbs/conflict_selection/ranked.h>
#include <rgn/motion/control/cbs/search/contract.h>

#include <cassert>

namespace rgn::coordination_detail {
// Preserve the historical participant order and stop at its first certified conflict.
// This built-in stateless policy borrows the search services and allocates no storage.
struct FirstReservationConflict {
    template <class Context>
    CbsConflictAssessment
    assess(Context& context,
           std::span<const motion_detail::ReservationDepartureOption> options) const {
        return CbsRankedConflictSelector<CbsCanonicalPairRank>{}.assess(context, options);
    }
    template <class Context>
    std::optional<CbsConflict>
    select(Context& context,
           std::span<const motion_detail::ReservationDepartureOption> options) const {
        assert(options.size() == context.count);
        for (std::size_t first = 0; first < context.count; ++first)
            for (std::size_t second = first + 1; second < context.count; ++second)
                if (context.conflict(first, options[first], second, options[second]))
                    return CbsConflict{first, second};
        return std::nullopt;
    }
};
} // namespace rgn::coordination_detail

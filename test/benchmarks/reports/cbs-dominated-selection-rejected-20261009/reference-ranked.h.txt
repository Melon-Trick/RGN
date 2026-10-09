#pragma once
#include <rgn/motion/control/cbs/conflict_selection/rank_contract.h>

#include <cassert>
namespace rgn::coordination_detail {
// Equal ranks retain the canonical first pair, while the shared assessment
// continues counting all paid conflicts for estimated search families.
struct CbsCanonicalPairRank {
    template <class Context>
    double operator()(Context&,
                      std::span<const motion_detail::ReservationDepartureOption>,
                      std::size_t,
                      std::size_t) const noexcept {
        return 0;
    }
};
// Implements ReservationCbsConflictSelector through the original charged and
// cancellable conflict service. Every pair is checked; absence means all pairs
// are clear. A selected pair is certified and ordered first < second. Ties retain
// the original participant order. No domain mutation, scratch or free geometry.
template <class Rank>
struct CbsRankedConflictSelector {
    template <class Context>
        requires CbsConflictRank<Rank, Context>
    std::optional<CbsConflict>
    select(Context& context,
           std::span<const motion_detail::ReservationDepartureOption> options) const {
        return assess(context, options).conflict;
    }
    template <class Context>
        requires CbsConflictRank<Rank, Context>
    CbsConflictAssessment
    assess(Context& context,
           std::span<const motion_detail::ReservationDepartureOption> options) const {
        assert(options.size() == context.count);
        CbsConflictAssessment result;
        double score{};
        for (std::size_t first = 0; first < context.count; ++first)
            for (std::size_t second = first + 1; second < context.count; ++second)
                if (context.conflict(first, options[first], second, options[second])) {
                    ++result.count;
                    const auto value = Rank{}(context, options, first, second);
                    if (!result.conflict || value > score) {
                        result.conflict = CbsConflict{first, second};
                        score = value;
                    }
                }
        return result;
    }
};
} // namespace rgn::coordination_detail

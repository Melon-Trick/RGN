#pragma once
#include <rgn/motion/control/cbs/pairs/earliest_fixed_pair_admission.h>
#include <rgn/motion/control/cbs/pairs/radial_pair_exclusion_bound.h>
namespace rgn::coordination_detail {
// Composition owns only its stateless exclusion strategy. All execution,
// routed departure, objective and initial-conflict ports are borrowed.
template <class Exclusion = CbsRadialPairExclusionBound>
struct CbsFixedRoutePairCostBound {
    Exclusion exclusion{};
    template <class Context>
    CbsPairEstimate operator()(Context& context,
                               std::size_t a,
                               std::size_t b,
                               motion_detail::ReservationDepartureOption minimumA,
                               motion_detail::ReservationDepartureOption minimumB,
                               std::size_t maximum,
                               double ceiling) const {
        static_assert(CbsPairExclusionBoundStrategy<Exclusion, Context>);
        static_assert(CbsFixedPairAdmissionStrategy<CbsEarliestFixedPairAdmission, Context>);
        const auto admitted =
            CbsEarliestFixedPairAdmission{}(context, a, b, minimumA, minimumB, ceiling);
        if (!admitted.conflicted)
            return admitted.scalar;
        return exclusion(
            context, a, b, admitted.options->first, admitted.options->second, maximum, ceiling);
    }
};
} // namespace rgn::coordination_detail

#pragma once
#include <rgn/motion/control/cbs/pairs/earliest_fixed_pair_admission.h>
#include <rgn/motion/control/cbs/pairs/nearest_radial_pair_escape.h>
namespace rgn::coordination_detail {
// Stateless composition of the same unary/initial-contact services and an
// explicit escape strategy. Exact exhaustion alone drops the unary envelope.
// Incomplete or componentless strategies retain only radius zero; a scalar
// value is never reverse-engineered into a departure or a whole-objective gain.
template <class Escape = CbsNearestRadialPairEscape>
struct CbsFixedRoutePairEnvelope {
    Escape escape{};
    template <class Context>
    CbsFixedPairEnvelopeEstimate operator()(Context& context,
                                            std::size_t a,
                                            std::size_t b,
                                            motion_detail::ReservationDepartureOption minimumA,
                                            motion_detail::ReservationDepartureOption minimumB,
                                            std::size_t maximum,
                                            double ceiling) const {
        static_assert(CbsPairEscapeStrategy<Escape, Context>);
        static_assert(CbsFixedPairAdmissionStrategy<CbsEarliestFixedPairAdmission, Context>);
        const auto admitted =
            CbsEarliestFixedPairAdmission{}(context, a, b, minimumA, minimumB, ceiling);
        if (!admitted.options)
            return {admitted.scalar, std::nullopt};
        const auto value = admitted.conflicted ? escape(context,
                                                        a,
                                                        b,
                                                        admitted.options->first,
                                                        admitted.options->second,
                                                        maximum,
                                                        ceiling)
                                               : CbsPairEscapeEstimate{admitted.scalar, 0};
        if (value.scalar.exact && !value.scalar.cost)
            return {value.scalar, std::nullopt};
        return {value.scalar,
                CbsPairDepartureEnvelope{*admitted.options, value.radius.value_or(0), maximum}};
    }
};
} // namespace rgn::coordination_detail

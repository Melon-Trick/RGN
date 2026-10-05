#pragma once
#include <rgn/motion/control/reservation_cbs_departure.h>
#include <rgn/motion/control/reservation_cbs_search_admission.h>
#include <rgn/motion/control/reservation_fixed_pair_envelope_contract.h>
namespace rgn::coordination_detail {
// Shared admission kernel: preserve both unary queries, their canonical order,
// scalar cutoff and initial contact before composing either result consumer.
// Borrow the existing ports; retain no state and spend no additional work.
struct CbsEarliestFixedPairAdmission {
    template <class Context>
    CbsFixedPairAdmission operator()(Context& context,
                                     std::size_t a,
                                     std::size_t b,
                                     motion_detail::ReservationDepartureOption minimumA,
                                     motion_detail::ReservationDepartureOption minimumB,
                                     double ceiling) const {
        static_assert(CbsRoutedDepartureOracle<decltype(context.earliest)>);
        static_assert(CbsArrivalObjective<decltype(context.cost)>);
        static_assert(CbsWorkAdmission<decltype(context.expand)>);
        static_assert(CbsPairConflictOracle<decltype(context.conflict)>);
        const auto first = context.earliest(
            a, std::nullopt, std::span<const CbsFixedOccupancy>{}, minimumA, minimumA.route);
        const auto second = context.earliest(
            b, std::nullopt, std::span<const CbsFixedOccupancy>{}, minimumB, minimumB.route);
        if (!first || !second)
            return {};
        const CbsPairDepartureCorner options{*first, *second};
        const auto base = context.cost(a, *first) + context.cost(b, *second);
        if (base >= ceiling)
            return {{ceiling, false}, options};
        return {{base}, options, static_cast<bool>(context.conflict(a, *first, b, *second))};
    }
};
} // namespace rgn::coordination_detail

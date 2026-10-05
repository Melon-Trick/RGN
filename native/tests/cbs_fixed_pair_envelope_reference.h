#pragma once
#include <rgn/motion/control/reservation_cbs_departure.h>
#include <rgn/motion/control/reservation_cbs_search_admission.h>

#include "cbs_pair_escape_reference.h"
namespace cbs_test::fixed_pair_envelope {
using namespace rgn;
using namespace rgn::coordination_detail;
// Composition owns only its stateless exclusion strategy. All execution,
// routed departure, objective and initial-conflict ports are borrowed.
template <class Exclusion = cbs_test::pair_escape::CbsLegacyRadialPairExclusionBound>
struct LegacyFixedRoutePairBound {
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
        const auto base = context.cost(a, *first) + context.cost(b, *second);
        if (base >= ceiling)
            return {ceiling, false};
        if (!context.conflict(a, *first, b, *second))
            return {base};
        return exclusion(context, a, b, *first, *second, maximum, ceiling);
    }
};
} // namespace cbs_test::fixed_pair_envelope

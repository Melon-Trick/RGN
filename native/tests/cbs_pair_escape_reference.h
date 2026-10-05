#pragma once
#include <rgn/motion/control/reservation_cbs_search_admission.h>
#include <rgn/motion/control/reservation_delay_bands.h>
#include <rgn/motion/control/reservation_pair_cost_bound_contract.h>

#include <algorithm>
#include <cmath>
#include <limits>
namespace cbs_test::pair_escape {
using namespace rgn;
using namespace rgn::coordination_detail;
// Canonical nearest escape from a continuous exclusion. The oracle and work
// admission remain shared; this implementation owns no cache or snapshot.
struct CbsLegacyRadialPairExclusionBound {
    template <class Context>
    CbsPairEstimate operator()(Context& context,
                               std::size_t a,
                               std::size_t b,
                               motion_detail::ReservationDepartureOption first,
                               motion_detail::ReservationDepartureOption second,
                               std::size_t maximum,
                               double ceiling) const {
        static_assert(CbsArrivalObjective<decltype(context.cost)>);
        static_assert(CbsWorkAdmission<decltype(context.expand)>);
        static_assert(CbsPairConflictOracle<decltype(context.conflict)>);
        using Bound = ReservationDelayBands::Bound;
        const auto routeA = first.route, routeB = second.route;
        std::optional<double> value;
        const auto conflict = [&](std::size_t x, std::size_t y, Bound relative) {
            return context.conflict(
                x,
                {routeA, static_cast<std::size_t>(std::max<Bound>(0, relative))},
                y,
                {routeB, static_cast<std::size_t>(std::max<Bound>(0, -relative))});
        };
        const auto relative = static_cast<Bound>(first.tick) - static_cast<Bound>(second.tick);
        // A lower bound needs only the nearest exit from this certified
        // exclusion, not the full far side of the maximal interval.
        for (std::size_t radius = 1; radius <= maximum; ++radius) {
            context.expand();
            const bool moveFirst = radius <= maximum - first.tick;
            const bool moveSecond = radius <= maximum - second.tick;
            const double firstCost =
                moveFirst ? context.cost(a, {routeA, first.tick + radius}) + context.cost(b, second)
                          : std::numeric_limits<double>::infinity();
            const double secondCost =
                moveSecond
                    ? context.cost(a, first) + context.cost(b, {routeB, second.tick + radius})
                    : std::numeric_limits<double>::infinity();
            // Every later departure costs at least this much. A bounded estimate
            // cannot improve the caller's existing minimum; do not cache this
            // partial result as an exact value for later, less restrictive calls.
            if (std::isfinite(ceiling) && std::min(firstCost, secondCost) >= ceiling) {
                return {ceiling, false};
            }
            if (moveFirst && !conflict(a, b, relative + static_cast<Bound>(radius))) {
                value = firstCost;
                break;
            }
            if (moveSecond && !conflict(a, b, relative - static_cast<Bound>(radius))) {
                value = secondCost;
                break;
            }
        }
        return {value};
    }
};
} // namespace cbs_test::pair_escape

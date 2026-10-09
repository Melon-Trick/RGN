#pragma once
#include <rgn/motion/control/cbs/fixed_pair_objective_floor.h>

#include <bit>
#include <limits>
namespace rgn::coordination_detail {
// Complete canonical traversal, independent of scalar minima/cache cutoffs.
// Stream certificates by value, retaining only a whole-objective minimum.
// Borrow synchronous ports; no storage, geometry, callback or allocation kept.
struct CbsRoutePairEnvelopeMinimum {
    template <CbsFixedPairEnvelopeOracle Oracle, CbsPairEnvelopeWholeObjective Objective>
    CbsRoutePairEnvelopeEstimate operator()(const CbsRoutePairQuery& query,
                                            const Oracle& oracle,
                                            const Objective& objective) const {
        CbsRoutePairEnvelopeEstimate result;
        for (auto first = query.firstRoutes; first; first &= first - 1)
            for (auto second = query.secondRoutes; second; second &= second - 1) {
                const auto routeA = static_cast<std::size_t>(std::countr_zero(first)),
                           routeB = static_cast<std::size_t>(std::countr_zero(second));
                const auto value = oracle({routeA, query.firstTick},
                                          {routeB, query.secondTick},
                                          std::numeric_limits<double>::infinity());
                const auto floor = CbsFixedPairObjectiveFloor{}(query.a, query.b, value, objective);
                result.complete &= floor.complete;
                if (floor.cost)
                    result.cost = result.cost ? std::min(*result.cost, *floor.cost) : *floor.cost;
            }
        if (!result.complete)
            result.cost.reset();
        return result;
    }
};
} // namespace rgn::coordination_detail

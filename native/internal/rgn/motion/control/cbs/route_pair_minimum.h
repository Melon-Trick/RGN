#pragma once
#include <rgn/motion/control/reservation_pair_estimate_contract.h>

#include <bit>
#include <limits>
namespace rgn::coordination_detail {
// Shared finite kernel: canonical route order, zero-delay pruning, existing pair oracle.
// An early cutoff is an upper certificate on the minimum of uncapped lower estimates;
// it certifies no positive matching impact only at current>=cost. No extra geometry.
struct CbsRoutePairMinimum {
    template <class Context, CbsPairEstimateOracle Oracle>
    CbsPairEstimate operator()(Context& context,
                               const CbsRoutePairQuery& query,
                               double current,
                               const Oracle& oracle) const {
        std::optional<double> best;
        for (auto first = query.firstRoutes; first; first &= first - 1)
            for (auto second = query.secondRoutes; second; second &= second - 1) {
                const auto routeA = static_cast<std::size_t>(std::countr_zero(first)),
                           routeB = static_cast<std::size_t>(std::countr_zero(second));
                const double unconstrained =
                    context.cost(query.a, {routeA, 0}) + context.cost(query.b, {routeB, 0});
                if (best && unconstrained >= *best) {
                    context.expand();
                    continue;
                }
                const auto value = oracle({routeA, query.firstTick},
                                          {routeB, query.secondTick},
                                          best.value_or(std::numeric_limits<double>::infinity()));
                if (value && (!best || *value < *best))
                    best = value;
                if (best && *best <= current)
                    return {best, false};
            }
        return {best};
    }
};
} // namespace rgn::coordination_detail

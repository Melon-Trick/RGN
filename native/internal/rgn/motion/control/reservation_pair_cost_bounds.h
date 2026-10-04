#pragma once
#include <rgn/motion/control/cbs/pair_estimate_slots.h>
#include <rgn/motion/control/cbs/pair_query_identity.h>
#include <rgn/motion/control/reservation_cbs_search.h>
#include <rgn/motion/control/reservation_delay_bands.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <memory_resource>
#include <optional>
#include <vector>
namespace rgn::coordination_detail {
// Lower bounds only: unary feasible minima, then the nearest escape from their
// exclusion. Ignoring later unary holes and other bands can only underestimate
// pair travel cost.
class ReservationPairCostBounds {
    using Estimate = CbsPairEstimate;

public:
    ReservationPairCostBounds(std::size_t maximum, std::pmr::memory_resource* memory)
        : maximum_(maximum), costs_(memory) {}
    template <class Context>
    std::optional<double> estimate(Context& context,
                                   std::size_t a,
                                   std::size_t b,
                                   CbsOption minimumA,
                                   CbsOption minimumB,
                                   double ceiling = std::numeric_limits<double>::infinity()) {
        return certificate(context, a, b, minimumA, minimumB, ceiling).cost;
    }
    template <class Context>
    CbsPairEstimate certificate(Context& context,
                                std::size_t a,
                                std::size_t b,
                                CbsOption minimumA,
                                CbsOption minimumB,
                                double ceiling) {
        const auto key = CbsPairQueryIdentity::scalar(a, b, minimumA, minimumB);
        const auto hash = CbsPairQueryIdentity::slot(key);
        const auto cached = costs_.lookup(
            key, CbsPairEstimateKind::route, hash, context.maximumNodes, context.expand);
        return estimateAfterProbe(context, a, b, minimumA, minimumB, ceiling, cached);
    }
    // Synchronous same-key probe result. The caller has charged and read this
    // slot once; calculate on a miss without another lookup, then publish the
    // scalar certificate.
    template <class Context>
    CbsPairEstimate estimateAfterProbe(Context& context,
                                       std::size_t a,
                                       std::size_t b,
                                       CbsOption minimumA,
                                       CbsOption minimumB,
                                       double ceiling,
                                       std::optional<CbsPairEstimate> cached) {
        if (cached && (cached->exact || (cached->cost && *cached->cost >= ceiling)))
            return *cached;
        const auto result = calculate(context, a, b, minimumA, minimumB, ceiling);
        const auto key = CbsPairQueryIdentity::scalar(a, b, minimumA, minimumB);
        costs_.remember(key, CbsPairEstimateKind::route, CbsPairQueryIdentity::slot(key), result);
        return result;
    }

    CbsPairEstimateSlots& cacheSlots() {
        return costs_;
    }

private:
    template <class Context>
    Estimate calculate(Context& context,
                       std::size_t a,
                       std::size_t b,
                       CbsOption minimumA,
                       CbsOption minimumB,
                       double ceiling) const {
        const auto routeA = minimumA.route, routeB = minimumB.route;
        const auto first = context.earliest(
            a, std::nullopt, std::span<const CbsFixedOccupancy>{}, minimumA, routeA);
        const auto second = context.earliest(
            b, std::nullopt, std::span<const CbsFixedOccupancy>{}, minimumB, routeB);
        std::optional<double> value;
        if (first && second) {
            using Bound = ReservationDelayBands::Bound;
            const double base = context.cost(a, *first) + context.cost(b, *second);
            if (base >= ceiling) {
                return {ceiling, false};
            }
            if (!context.conflict(a, *first, b, *second))
                value = base;
            else {
                const auto conflict = [&](std::size_t x, std::size_t y, Bound relative) {
                    return context.conflict(
                        x,
                        {routeA, static_cast<std::size_t>(std::max<Bound>(0, relative))},
                        y,
                        {routeB, static_cast<std::size_t>(std::max<Bound>(0, -relative))});
                };
                const auto relative =
                    static_cast<Bound>(first->tick) - static_cast<Bound>(second->tick);
                // A lower bound needs only the nearest exit from this certified
                // exclusion, not the full far side of the maximal interval.
                for (std::size_t radius = 1; radius <= maximum_; ++radius) {
                    context.expand();
                    const bool moveFirst = radius <= maximum_ - first->tick;
                    const bool moveSecond = radius <= maximum_ - second->tick;
                    const double firstCost = moveFirst
                                                 ? context.cost(a, {routeA, first->tick + radius})
                                                       + context.cost(b, *second)
                                                 : std::numeric_limits<double>::infinity();
                    const double secondCost =
                        moveSecond ? context.cost(a, *first)
                                         + context.cost(b, {routeB, second->tick + radius})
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
            }
        }
        return {value};
    }

    std::size_t maximum_;
    CbsPairEstimateSlots costs_;
};
} // namespace rgn::coordination_detail

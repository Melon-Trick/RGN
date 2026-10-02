#pragma once
#include <beyond_the_stars/motion/control/reservation_cbs_search.h>
#include <beyond_the_stars/motion/control/reservation_delay_bands.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <memory_resource>
#include <optional>
#include <vector>
namespace beyond_the_stars::coordination_detail {
// Lower bounds only: unary feasible minima, then the nearest escape from their exclusion.
// Ignoring later unary holes and other bands can only underestimate pair travel cost.
class ReservationPairCostBounds {
    struct Estimate {
        std::optional<double> cost;
        bool exact{true};
    };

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
        context.expand();
        if (context.maximumNodes == 0)
            throw query_detail::QueryFailure(PathStatus::budgetExceeded);
        if (costs_.empty())
            costs_.resize(std::min<std::size_t>(4096, context.maximumNodes));
        const auto hash =
            ((((a * 131 + b) * 67 + minimumA.route) * 67 + minimumB.route) * 131 + minimumA.tick)
                * 131
            + minimumB.tick;
        auto& cached = costs_[hash % costs_.size()];
        if (cached.valid && cached.a == a && cached.b == b && cached.minimumA == minimumA
            && cached.minimumB == minimumB
            && (cached.exact || (cached.cost && *cached.cost >= ceiling)))
            return cached.cost;
        const auto result = calculate(context, a, b, minimumA, minimumB, ceiling);
        cached = {a, b, minimumA, minimumB, result.cost, true, result.exact};
        return result.cost;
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
                // A lower bound needs only the nearest exit from this certified exclusion,
                // not the full far side of the maximal interval.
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

    struct PairCost {
        std::size_t a, b;
        CbsOption minimumA, minimumB;
        std::optional<double> cost;
        bool valid{};
        bool exact{true};
    };
    std::size_t maximum_;
    std::pmr::vector<PairCost> costs_;
};
} // namespace beyond_the_stars::coordination_detail

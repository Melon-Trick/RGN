#pragma once
#include <beyond_the_stars/motion/control/reservation_cbs_search.h>
#include <beyond_the_stars/motion/control/reservation_delay_bands.h>

#include <algorithm>
#include <cstddef>
#include <memory_resource>
#include <optional>
#include <vector>
namespace beyond_the_stars::coordination_detail {
// Lower bounds only: unary feasible minima, then the nearest escape from their exclusion.
// Ignoring later unary holes and other bands can only underestimate pair travel cost.
class ReservationPairCostBounds {
public:
    ReservationPairCostBounds(std::size_t maximum, std::pmr::memory_resource* memory)
        : maximum_(maximum), costs_(memory) {}
    template <class Context>
    std::optional<double> estimate(
        Context& context, std::size_t a, std::size_t b, std::size_t routeA, std::size_t routeB) {
        context.expand();
        if (context.maximumNodes == 0)
            throw query_detail::QueryFailure(PathStatus::budgetExceeded);
        if (costs_.empty())
            costs_.resize(std::min<std::size_t>(4096, context.maximumNodes));
        const auto hash = ((a * 131 + b) * 67 + routeA) * 67 + routeB;
        auto& cached = costs_[hash % costs_.size()];
        if (cached.valid && cached.a == a && cached.b == b && cached.routeA == routeA
            && cached.routeB == routeB)
            return cached.cost;
        const auto first = context.earliest(
            a, std::nullopt, std::span<const CbsFixedOccupancy>{}, std::nullopt, routeA);
        const auto second = context.earliest(
            b, std::nullopt, std::span<const CbsFixedOccupancy>{}, std::nullopt, routeB);
        std::optional<double> value;
        if (first && second) {
            using Bound = ReservationDelayBands::Bound;
            const double base = context.cost(a, *first) + context.cost(b, *second);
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
                    if (radius <= maximum_ - first->tick
                        && !conflict(a, b, relative + static_cast<Bound>(radius))) {
                        value = context.cost(a, {routeA, first->tick + radius})
                                + context.cost(b, *second);
                        break;
                    }
                    if (radius <= maximum_ - second->tick
                        && !conflict(a, b, relative - static_cast<Bound>(radius))) {
                        value = context.cost(a, *first)
                                + context.cost(b, {routeB, second->tick + radius});
                        break;
                    }
                }
            }
        }
        cached = {a, b, routeA, routeB, value, true};
        return value;
    }

private:
    struct PairCost {
        std::size_t a, b, routeA, routeB;
        std::optional<double> cost;
        bool valid{};
    };
    std::size_t maximum_;
    std::pmr::vector<PairCost> costs_;
};
} // namespace beyond_the_stars::coordination_detail

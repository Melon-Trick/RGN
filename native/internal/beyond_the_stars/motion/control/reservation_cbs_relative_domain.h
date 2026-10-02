#pragma once
#include <beyond_the_stars/motion/control/reservation_cbs_search.h>
#include <beyond_the_stars/motion/control/reservation_delay_bands.h>
#include <beyond_the_stars/motion/control/reservation_forecast_identity.h>
#include <beyond_the_stars/motion/control/reservation_pair_cost_bounds.h>

#include <algorithm>
#include <bit>
#include <compare>
#include <cstdint>
#include <limits>
#include <memory>

namespace beyond_the_stars::coordination_detail {
// Route partitions are disjoint. Difference constraints are introduced only after both
// participating route identities are fixed, so their physical trajectories never change.
class ReservationCbsRelativeDomain {
public:
    struct State {
        using Bounds = std::pmr::vector<ReservationDelayBands::Bound>;
        explicit State(std::pmr::memory_resource* memory) : routes(memory) {}
        std::pmr::vector<std::uint64_t> routes;
        // Route partitions share their unchanged matrix. A temporal branch publishes
        // a new immutable matrix only after constraint closure has succeeded.
        std::shared_ptr<const Bounds> bounds;
        auto operator<=>(const State& other) const {
            if (const auto order = routes <=> other.routes; order != 0)
                return order;
            if (bounds == other.bounds)
                return std::strong_ordering::equal;
            return *bounds <=> *other.bounds;
        }
        bool operator==(const State& other) const {
            return (*this <=> other) == 0;
        }
    };
    using Node = CbsSearchNode<State>;
    ReservationCbsRelativeDomain(motion_detail::ReservationCandidateView agents,
                                 std::size_t maximum,
                                 std::pmr::memory_resource* memory)
        : agents_(agents), bands_(agents.size(), maximum, memory), pairCosts_(maximum, memory) {}
    template <class Context>
    std::optional<double> lowerBound(Context& context, const Node& node) {
        // Stronger pair estimates can change a greedy matching and weaken its sum.
        // Keep the original matching bound as a floor, then refine propagated departures.
        const auto original = matchingBound(context, node, false);
        if (!original)
            return std::nullopt;
        if (std::ranges::none_of(node.options, [](const auto& option) { return option.tick != 0; }))
            return original;
        const auto refined = matchingBound(context, node, true);
        return refined ? std::optional<double>{std::max(*original, *refined)} : std::nullopt;
    }
    template <class Context>
    void initialize(Context& context, Node& node) const {
        auto bounds = std::allocate_shared<State::Bounds>(
            std::pmr::polymorphic_allocator<State::Bounds>(context.memory));
        bands_.initialize(*bounds);
        node.constraints.bounds = std::move(bounds);
        for (std::size_t a = 0; a < context.count; ++a) {
            const auto count = agents_.routes(a).size();
            std::uint64_t mask{};
            const auto routes = agents_.routes(a);
            for (std::size_t route = 0; route < count; ++route) {
                bool duplicate = false;
                for (std::size_t previous = 0; previous < route && !duplicate; ++previous) {
                    duplicate = identicalReservationForecast(
                        routes[route], routes[previous], context.expand);
                }
                if (!duplicate)
                    mask |= std::uint64_t{1} << route;
            }
            node.constraints.routes.push_back(mask);
        }
    }
    template <class Context>
    CbsBranches<Node> split(Context& context, const Node& node, std::size_t a, std::size_t b) {
        if (!std::has_single_bit(node.constraints.routes[a]))
            return partition(context, node, a);
        if (!std::has_single_bit(node.constraints.routes[b]))
            return partition(context, node, b);
        using Bound = ReservationDelayBands::Bound;
        CbsBranches<Node> result;
        const auto conflict = [&](std::size_t first, std::size_t second, Bound relative) {
            return context.conflict(
                first,
                {node.options[first].route, static_cast<std::size_t>(std::max<Bound>(0, relative))},
                second,
                {node.options[second].route,
                 static_cast<std::size_t>(std::max<Bound>(0, -relative))});
        };
        const auto band = bands_.certify(a,
                                         b,
                                         static_cast<Bound>(node.options[a].tick)
                                             - static_cast<Bound>(node.options[b].tick),
                                         conflict,
                                         context.expand,
                                         node.options[a].route,
                                         node.options[b].route);
        if (!band) {
            result.status = CbsBranchStatus::restartGeneral;
            return result;
        }
        for (bool lower : {false, true}) {
            auto child = context.clone(node);
            auto bounds = std::allocate_shared<State::Bounds>(
                std::pmr::polymorphic_allocator<State::Bounds>(context.memory),
                *node.constraints.bounds);
            if (!bands_.constrain(*bounds, *band, lower, context.expand))
                continue;
            const auto tick = [&](std::size_t agent) { return child->options[agent].tick; };
            const auto raise = [&](std::size_t agent, std::size_t minimum) {
                const auto option =
                    context.earliest(agent,
                                     std::nullopt,
                                     std::span<const CbsFixedOccupancy>{},
                                     CbsOption{child->options[agent].route, minimum},
                                     child->options[agent].route);
                if (!option)
                    return false;
                child->options[agent] = *option;
                return true;
            };
            if (bands_.propagate(*bounds, tick, raise, context.expand)) {
                child->constraints.bounds = std::move(bounds);
                context.assignCost(*child);
                result.add(std::move(child));
            }
        }
        return result;
    }

private:
    template <class Context>
    std::optional<double> matchingBound(Context& context, const Node& node, bool propagated) {
        std::pmr::vector<bool> used(context.count, false, context.memory);
        double bound = node.cost;
        for (std::size_t a = 0; a < context.count; ++a) {
            if (used[a])
                continue;
            for (std::size_t b = a + 1; b < context.count; ++b) {
                context.expand();
                if (used[b] || !context.conflict(a, node.options[a], b, node.options[b]))
                    continue;
                const double current =
                    context.cost(a, node.options[a]) + context.cost(b, node.options[b]);
                const auto pair = minimumPairCost(context, node, a, b, current, propagated);
                if (!pair)
                    return std::nullopt;
                if (*pair > current) {
                    bound += *pair - current;
                    if (!std::isfinite(bound))
                        throw query_detail::QueryFailure(PathStatus::budgetExceeded);
                    used[a] = true;
                    used[b] = true;
                    break;
                }
            }
        }
        return bound;
    }
    template <class Context>
    std::optional<double> minimumPairCost(Context& context,
                                          const Node& node,
                                          std::size_t a,
                                          std::size_t b,
                                          double current,
                                          bool propagated) {
        std::optional<double> best;
        for (auto first = node.constraints.routes[a]; first; first &= first - 1)
            for (auto second = node.constraints.routes[b]; second; second &= second - 1) {
                const auto routeA = static_cast<std::size_t>(std::countr_zero(first));
                const auto routeB = static_cast<std::size_t>(std::countr_zero(second));
                // Waiting and unary restrictions cannot reduce the zero-delay arrival sum.
                // Skip only estimates that cannot improve the best bound already certified.
                const double unconstrained =
                    context.cost(a, {routeA, 0}) + context.cost(b, {routeB, 0});
                if (best && unconstrained >= *best) {
                    context.expand();
                    continue;
                }
                const auto value = pairCosts_.estimate(
                    context,
                    a,
                    b,
                    {routeA,
                     propagated && std::has_single_bit(node.constraints.routes[a])
                         ? node.options[a].tick
                         : 0},
                    {routeB,
                     propagated && std::has_single_bit(node.constraints.routes[b])
                         ? node.options[b].tick
                         : 0},
                    best.value_or(std::numeric_limits<double>::infinity()));
                if (value && (!best || *value < *best))
                    best = value;
                // The outer bound adds only a positive difference from the current sum.
                if (best && *best <= current)
                    return best;
            }
        return best;
    }
    template <class Context>
    CbsBranches<Node> partition(Context& context, const Node& node, std::size_t agent) const {
        CbsBranches<Node> result;
        const auto chosen = std::uint64_t{1} << node.options[agent].route;
        // Fixing the already minimal route preserves the parent's lower bound exactly.
        auto fixed = context.clone(node);
        fixed->constraints.routes[agent] = chosen;
        context.assignCost(*fixed);
        result.add(std::move(fixed));
        auto alternative = context.clone(node);
        auto& mask = alternative->constraints.routes[agent];
        mask &= ~chosen;
        std::optional<CbsOption> best;
        double bestCost{};
        for (auto remaining = mask; remaining; remaining &= remaining - 1) {
            context.expand();
            const auto route = static_cast<std::size_t>(std::countr_zero(remaining));
            const auto option = context.earliest(
                agent, std::nullopt, std::span<const CbsFixedOccupancy>{}, std::nullopt, route);
            if (!option)
                continue;
            const double cost = context.cost(agent, *option);
            if (!best || cost < bestCost || (cost == bestCost && *option < *best)) {
                best = option;
                bestCost = cost;
            }
        }
        if (best) {
            alternative->options[agent] = *best;
            context.assignCost(*alternative);
            result.add(std::move(alternative));
        }
        return result;
    }
    motion_detail::ReservationCandidateView agents_;
    ReservationDelayBands bands_;
    ReservationPairCostBounds pairCosts_;
};
} // namespace beyond_the_stars::coordination_detail

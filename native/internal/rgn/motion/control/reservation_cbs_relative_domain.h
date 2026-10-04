#pragma once
#include <rgn/motion/control/cbs/complete_route_support.h>
#include <rgn/motion/control/cbs/difference_bounds_layout.h>
#include <rgn/motion/control/cbs/route_support_normalization.h>
#include <rgn/motion/control/cbs/shared_probe_route_pair_minimum.h>
#include <rgn/motion/control/reservation_cbs_search.h>
#include <rgn/motion/control/reservation_delay_bands.h>
#include <rgn/motion/control/reservation_forecast_identity.h>
#include <rgn/motion/control/reservation_pair_cost_bounds.h>

#include <algorithm>
#include <bit>
#include <compare>
#include <cstdint>
#include <limits>
#include <memory>

namespace rgn::coordination_detail {
// Route partitions are disjoint. Difference constraints are introduced only
// after both participating route identities are fixed, so their physical
// trajectories never change.
class ReservationCbsRelativeDomain {
public:
    struct State {
        using Bounds = std::pmr::vector<ReservationDelayBands::Bound>;
        explicit State(std::pmr::memory_resource* memory) : routes(memory) {}
        std::pmr::vector<std::uint64_t> routes;
        // Route partitions share their unchanged matrix. A temporal branch
        // publishes a new immutable matrix only after constraint closure has
        // succeeded.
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
    // Only unadmitted mutable nodes are normalized. Each pass strictly removes
    // routes; recompute the matching from the new unary objective before reuse.
    template <class Context>
    std::optional<double> prepare(Context& context, Node& node) {
        for (;;) {
            bool changed = false;
            const auto original = matchingBound(context, node, false, changed);
            if (!original)
                return std::nullopt;
            if (changed)
                continue;
            if (std::ranges::none_of(node.options,
                                     [](const auto& option) { return option.tick != 0; }))
                return original;
            const auto refined = matchingBound(context, node, true, changed);
            return refined ? std::optional<double>{std::max(*original, *refined)} : std::nullopt;
        }
    }
    template <class Context>
    void initialize(Context& context, Node& node) const {
        static_assert(CbsRoutedDepartureOracle<decltype(context.earliest)>);
        auto bounds = std::allocate_shared<State::Bounds>(
            std::pmr::polymorphic_allocator<State::Bounds>(context.memory));
        bands_.initialize(*bounds, CbsDefaultDifferenceBoundsLayout{});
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
            if (!bands_.constrain(CbsDefaultDifferenceBoundsLayout{}.view(*bounds, agents_.size()),
                                  *band,
                                  lower,
                                  context.expand))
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
            if (bands_.propagate(CbsDefaultDifferenceBoundsLayout{}.view(*bounds, agents_.size()),
                                 tick,
                                 raise,
                                 context.expand)) {
                child->constraints.bounds = std::move(bounds);
                context.assignCost(*child);
                result.add(std::move(child));
            }
        }
        return result;
    }

private:
    template <class Context>
    std::optional<double>
    matchingBound(Context& context, Node& node, bool propagated, bool& changed) {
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
                const auto pair =
                    minimumPairCost(context, node, a, b, current, propagated, changed);
                if (!pair)
                    return std::nullopt;
                if (changed)
                    return node.cost;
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
                                          Node& node,
                                          std::size_t a,
                                          std::size_t b,
                                          double current,
                                          bool propagated,
                                          bool& changed) {
        const CbsRoutePairQuery query{
            a,
            b,
            node.constraints.routes[a],
            node.constraints.routes[b],
            propagated && std::has_single_bit(node.constraints.routes[a]) ? node.options[a].tick
                                                                          : 0,
            propagated && std::has_single_bit(node.constraints.routes[b]) ? node.options[b].tick
                                                                          : 0};
        CbsCompleteRouteSupport support;
        static_assert(CbsCompleteRouteSupportStrategy<decltype(support)>);
        const auto oracle = [&](CbsOption first, CbsOption second, double ceiling) {
            const auto value = pairCosts_.certificate(context, a, b, first, second, ceiling);
            if (!propagated)
                support.record(first, second, value);
            return value.cost;
        };
        const auto firstOracle = [&](CbsOption first,
                                     CbsOption second,
                                     double ceiling,
                                     std::optional<CbsPairEstimate> cached) {
            const auto value =
                pairCosts_.estimateAfterProbe(context, a, b, first, second, ceiling, cached);
            if (!propagated)
                support.record(first, second, value);
            return value;
        };
        const CbsSharedProbeRoutePairMinimum strategy;
        static_assert(CbsRoutePairMinimumStrategy<decltype(strategy),
                                                  Context,
                                                  CbsPairEstimateSlots,
                                                  decltype(oracle),
                                                  decltype(firstOracle)>);
        const auto value =
            strategy(context, query, current, pairCosts_.cacheSlots(), oracle, firstOracle);
        if (!value || propagated)
            return value;
        const auto reduced = support.reduce(query.firstRoutes, query.secondRoutes);
        const CbsRouteSupportNormalization normalize;
        static_assert(CbsRouteSupportNormalizer<decltype(normalize), Context, Node>);
        const auto status = normalize(context, node, a, b, reduced);
        if (status == CbsRouteNormalizationStatus::infeasible)
            return std::nullopt;
        changed = status == CbsRouteNormalizationStatus::changed;
        return value;
    }
    template <class Context>
    CbsBranches<Node> partition(Context& context, const Node& node, std::size_t agent) const {
        CbsBranches<Node> result;
        const auto chosen = std::uint64_t{1} << node.options[agent].route;
        // Fixing the already minimal route preserves the parent's lower bound
        // exactly.
        auto fixed = context.clone(node);
        fixed->constraints.routes[agent] = chosen;
        context.assignCost(*fixed);
        result.add(std::move(fixed));
        auto alternative = context.clone(node);
        auto& mask = alternative->constraints.routes[agent];
        mask &= ~chosen;
        const auto best = cbsRouteMaskDeparture(context, agent, mask);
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
} // namespace rgn::coordination_detail

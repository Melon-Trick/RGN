#pragma once
#include <rgn/framework/ordering/integral_sequence.h>
#include <rgn/motion/control/cbs/difference_bounds/affected_edge_closure.h>
#include <rgn/motion/control/cbs/difference_bounds/constraint_contract.h>
#include <rgn/motion/control/cbs/difference_bounds_layout.h>
#include <rgn/motion/control/cbs/matching_refinement.h>
#include <rgn/motion/control/cbs/pair_matching/matching_objective_proof_contract.h>
#include <rgn/motion/control/cbs/pair_matching/snapshot_physical_pair_work.h>
#include <rgn/motion/control/cbs/pairs/cost_bounds.h>
#include <rgn/motion/control/cbs/pairs/pair_history_storage.h>
#include <rgn/motion/control/cbs/pairs/pair_matching.h>
#include <rgn/motion/control/cbs/pairs/retained_complete_pair_minimum.h>
#include <rgn/motion/control/cbs/pairs/shared_probe_route_pair_minimum.h>
#include <rgn/motion/control/cbs/relative_bands/delay_bands.h>
#include <rgn/motion/control/cbs/route_mask_storage.h>
#include <rgn/motion/control/cbs/route_masks/storage_contract.h>
#include <rgn/motion/control/cbs/routes/complete_route_support.h>
#include <rgn/motion/control/cbs/routes/route_support_normalization.h>
#include <rgn/motion/control/cbs/search/contract.h>
#include <rgn/motion/control/reservation/forecast_identity.h>

#include <algorithm>
#include <bit>
#include <compare>
#include <cstdint>
#include <limits>
#include <memory>
#include <utility>

namespace rgn::coordination_detail {
// Route partitions are disjoint. Difference constraints are introduced only
// after both participating route identities are fixed, so their physical
// trajectories never change.
template <ReservationDifferenceBoundsReadableLayout Layout = CbsDefaultDifferenceBoundsLayout,
          class Matching = CbsDefaultPairMatching,
          ReservationRouteMaskStorage RouteMasks = CbsDefaultRouteMaskStorage,
          CbsPairMetadataOwner CacheStorage = CbsPairEstimateSlots,
          class HintFactory = CbsWordPairHistoryFactory,
          class Refinement = CbsDefaultMatchingRefinement,
          class RefinementEligibility = CbsDefaultMatchingRefinementEligibility,
          class PairMinimum = CbsSharedProbeRoutePairMinimum<>,
          class Closure = ReservationAffectedEdgeClosure,
          class PassWork = CbsSnapshotPhysicalPairWork>
class ReservationCbsRelativeStorageDomain {
    static_assert(CbsPairHistoryFactory<HintFactory, CacheStorage>);
    using Hints = decltype(HintFactory{}(std::declval<CacheStorage&>()));

public:
    struct State {
        using Bounds = std::pmr::vector<typename Layout::Storage>;
        explicit State(std::pmr::memory_resource* memory) : routes(memory) {}
        std::pmr::vector<typename RouteMasks::Storage> routes;
        // Route partitions share their unchanged matrix. A temporal branch
        // publishes a new immutable matrix only after constraint closure has
        // succeeded.
        std::shared_ptr<const Bounds> bounds;
        auto operator<=>(const State& other) const noexcept {
            if (const auto order =
                    foundation_detail::compareIntegralSequences<typename RouteMasks::Storage>(
                        routes, other.routes);
                order != 0)
                return order;
            if (bounds == other.bounds)
                return std::strong_ordering::equal;
            return foundation_detail::compareIntegralSequences<typename Layout::Storage>(
                *bounds, *other.bounds);
        }
        bool operator==(const State& other) const noexcept {
            return (*this <=> other) == 0;
        }
    };
    using Node = CbsSearchNode<State>;
    ReservationCbsRelativeStorageDomain(motion_detail::ReservationCandidateView agents,
                                        std::size_t maximum,
                                        std::pmr::memory_resource* memory,
                                        Matching matching = {},
                                        Refinement refinement = {},
                                        RefinementEligibility eligibility = {},
                                        PairMinimum pairMinimum = {},
                                        Closure closure = {})
        : agents_(agents), bands_(agents.size(), maximum, memory), pairCosts_(maximum, memory),
          matching_(matching), hints_(HintFactory{}(pairCosts_.cacheSlots())),
          refinement_(std::move(refinement)), refinementEligibility_(std::move(eligibility)),
          pairMinimum_(std::move(pairMinimum)), closure_(std::move(closure)) {}
    // Only unadmitted mutable nodes are normalized. Each pass strictly removes
    // routes; recompute the matching from the new unary objective before reuse.
    template <class Context>
    std::optional<double> prepare(Context& context, Node& node) {
        static_assert(CbsMatchingPassWorkEligibility<PassWork, Context, Node>);
        for (;;) {
            PassWork eligibility(node.options);
            bool changed = false;
            const auto original = matchingBound(context, node, false, changed, eligibility);
            if (!original)
                return std::nullopt;
            if (changed)
                continue;
            if (std::ranges::none_of(node.options,
                                     [](const auto& option) { return option.tick != 0; }))
                return original;
            eligibility.reuseClearPairs();
            const auto refined = matchingBound(context, node, true, changed, eligibility);
            return refined ? std::optional<double>{std::max(*original, *refined)} : std::nullopt;
        }
    }
    template <class Context>
    void initialize(Context& context, Node& node) const {
        static_assert(CbsRoutedDepartureOracle<decltype(context.earliest)>);
        auto bounds = std::allocate_shared<typename State::Bounds>(
            std::pmr::polymorphic_allocator<typename State::Bounds>(context.memory));
        bands_.initialize(*bounds, Layout{});
        node.constraints.bounds = std::move(bounds);
        for (std::size_t a = 0; a < context.count; ++a) {
            const auto count = agents_.routes(a).size();
            if (!RouteMasks{}.supports(count))
                throw query_detail::QueryFailure(PathStatus::invalidRequest);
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
            node.constraints.routes.push_back(RouteMasks{}.store(mask));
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
            const auto prepared =
                bands_.admitConstraint(Layout{}.readView(*node.constraints.bounds, agents_.size()),
                                       *band,
                                       lower,
                                       context.expand);
            if (prepared.status == ReservationDifferenceConstraintStatus::contradiction)
                continue;
            auto child = context.clone(node);
            auto bounds = std::allocate_shared<typename State::Bounds>(
                std::pmr::polymorphic_allocator<typename State::Bounds>(context.memory),
                *node.constraints.bounds);
            if (!bands_.constrainAdmitted(
                    Layout{}.view(*bounds, agents_.size()), prepared, context.expand, closure_))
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
            if (bands_.propagateAfterConstraint(Layout{}.view(*bounds, agents_.size()),
                                                prepared,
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
    template <class Context, class Eligibility>
    std::optional<double> matchingBound(Context& context,
                                        Node& node,
                                        bool propagated,
                                        bool& changed,
                                        const Eligibility& eligibility) {
        const auto certificate = [&](std::size_t first, std::size_t second, double current) {
            bool normalized = false;
            const auto value =
                minimumPairCost(context, node, first, second, current, propagated, normalized);
            if (value && !normalized && *value > current)
                hints_.record(pairQuery(node, first, second, propagated));
            return CbsMatchingPairCertificate{value, normalized};
        };
        const auto retained = [&](std::size_t first, std::size_t second, double) {
            return CbsRetainedCompletePairMinimum{}(
                context, pairQuery(node, first, second, propagated), pairCosts_.cacheSlots());
        };
        const auto hint = [&](std::size_t first, std::size_t second) {
            return propagated ? std::uint64_t{0}
                              : hints_.candidates(pairQuery(node, first, second, propagated),
                                                  [&](std::size_t a, std::size_t b) noexcept {
                                                      return pairQuery(node, a, b, propagated);
                                                  });
        };
        const CbsRetainedMatchingPairAdapter adapter(certificate, retained, hint);
        static_assert(CbsPairMatchingPolicy<Matching, Context, Node, decltype(adapter)>);
        const auto query = [&](std::size_t a, std::size_t b) noexcept {
            return pairQuery(node, a, b, false);
        };
        bool opportunity = false;
        if (!propagated) {
            const CbsPairMetadataSource source(pairCosts_.cacheSlots());
            if constexpr (CbsPairCachedHistorySource<decltype(source)>
                          && CbsMatchingObjectiveProofProvider<Matching>) {
                static_assert(CbsMatchingRefinementEligibility<RefinementEligibility,
                                                               decltype(source),
                                                               decltype(hints_),
                                                               decltype(query)>);
                opportunity = refinementEligibility_(source, hints_, query, context.count);
            }
        }
        auto result = [&] {
            if constexpr (CbsPairMatchingEligibilityPolicy<Matching,
                                                           Context,
                                                           Node,
                                                           decltype(adapter),
                                                           Eligibility>)
                return matching_(context, node, adapter, eligibility);
            else
                return matching_(context, node, adapter);
        }();
        if (!propagated) {
            static_assert(
                CbsMatchingRefinement<Refinement,
                                      Matching,
                                      Context,
                                      Node,
                                      std::remove_reference_t<decltype(pairCosts_.cacheSlots())>,
                                      decltype(query),
                                      decltype(retained)>);
            result = refinement_(matching_,
                                 opportunity,
                                 result,
                                 context,
                                 node,
                                 pairCosts_.cacheSlots(),
                                 query,
                                 retained);
        }
        changed = result.normalized;
        return result.lowerBound;
    }

    static CbsRoutePairQuery
    pairQuery(const Node& node, std::size_t a, std::size_t b, bool propagated) noexcept {
        return {a,
                b,
                node.constraints.routes[a],
                node.constraints.routes[b],
                propagated && std::has_single_bit(node.constraints.routes[a]) ? node.options[a].tick
                                                                              : 0,
                propagated && std::has_single_bit(node.constraints.routes[b]) ? node.options[b].tick
                                                                              : 0};
    }
    template <class Context>
    std::optional<double> minimumPairCost(Context& context,
                                          Node& node,
                                          std::size_t a,
                                          std::size_t b,
                                          double current,
                                          bool propagated,
                                          bool& changed) {
        const auto query = pairQuery(node, a, b, propagated);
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
        static_assert(CbsRoutePairMinimumStrategy<PairMinimum,
                                                  Context,
                                                  CacheStorage,
                                                  decltype(oracle),
                                                  decltype(firstOracle)>);
        const auto value = std::as_const(pairMinimum_)(
            context, query, current, pairCosts_.cacheSlots(), oracle, firstOracle);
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
        assignReservationRouteMask(fixed->constraints.routes[agent], chosen);
        context.assignCost(*fixed);
        result.add(std::move(fixed));
        auto alternative = context.clone(node);
        auto& mask = alternative->constraints.routes[agent];
        assignReservationRouteMask(mask, static_cast<std::uint64_t>(mask) & ~chosen);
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
    ReservationPairCostBoundStorage<CacheStorage> pairCosts_;
    [[no_unique_address]] Matching matching_;
    Hints hints_;
    [[no_unique_address]] Refinement refinement_;
    [[no_unique_address]] RefinementEligibility refinementEligibility_;
    [[no_unique_address]] PairMinimum pairMinimum_;
    [[no_unique_address]] Closure closure_;
};
using ReservationCbsRelativeDomain = ReservationCbsRelativeStorageDomain<>;
} // namespace rgn::coordination_detail

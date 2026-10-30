#pragma once
#include <rgn/framework/assignment/linear_assignment_workspace.h>
#include <rgn/framework/math/exact_dyadic_sum.h>
#include <rgn/motion/control/cbs/coupling_bounds/exact_unary_arrival_units.h>
#include <rgn/motion/control/cbs/coupling_bounds/integer_weight_assignment_bound.h>
#include <rgn/motion/control/cbs/coupling_bounds/retained_graph_bound_contract.h>
#include <rgn/planning/core/query_failure.h>

#include <cstddef>
#include <cstdint>
#include <memory_resource>
#include <optional>
#include <utility>
#include <vector>
namespace rgn::coordination_detail {
template <class Assignment,
          class Unary = CbsExactUnaryArrivalUnits,
          class Graph = CbsIntegerWeightAssignmentBound<Assignment>>
class CbsRetainedAssignmentBound {
    framework_detail::ExactDyadicSumCertificate proof_;
    [[no_unique_address]] Unary unary_;
    [[no_unique_address]] Graph bound_;
    template <class Context, class Source, class Query, class Retained>
    std::optional<CbsPairMatchingResult> pair(Context& context,
                                              const Source& source,
                                              const Query& query,
                                              const Retained& retained,
                                              std::pmr::vector<std::uint64_t>& weights,
                                              const std::pmr::vector<std::uint64_t>& costs,
                                              std::size_t a,
                                              std::size_t b) const {
        context.expand();
        if (!source.retained(query(a, b)))
            return CbsPairMatchingResult{0., false};
        const auto current = proof_.valueForUnits(costs[a] + costs[b]);
        if (!current)
            return std::nullopt;
        const auto value = retained(a, b, *current);
        if (!value)
            return CbsPairMatchingResult{0., false};
        if (value->normalized)
            throw query_detail::QueryFailure(PathStatus::invalidRequest);
        if (!value->lowerBound)
            return CbsPairMatchingResult{std::nullopt, false};
        const auto lower = proof_.integerUnits(*value->lowerBound);
        if (!lower)
            return std::nullopt;
        const auto base = costs[a] + costs[b], gain = *lower > base ? *lower - base : 0;
        weights[a * context.count + b] = weights[b * context.count + a] = gain;
        return CbsPairMatchingResult{0., false};
    }
    template <class Context, class Source, class Query, class Retained>
    std::optional<CbsPairMatchingResult>
    collect(Context& context,
            const Source& source,
            const Query& query,
            const Retained& retained,
            std::pmr::vector<std::uint64_t>& weights,
            const std::pmr::vector<std::uint64_t>& costs) const {
        for (std::size_t a = 0; a < context.count; ++a)
            for (std::size_t b = a + 1; b < context.count; ++b) {
                const auto state = pair(context, source, query, retained, weights, costs, a, b);
                if (!state || !state->lowerBound)
                    return state;
            }
        return CbsPairMatchingResult{0., false};
    }

public:
    CbsRetainedAssignmentBound(framework_detail::ExactDyadicSumCertificate proof,
                               const Assignment& assignment) noexcept
        : proof_(proof), unary_(proof), bound_(proof, assignment) {}
    CbsRetainedAssignmentBound(framework_detail::ExactDyadicSumCertificate proof,
                               Unary unary,
                               Graph bound)
        : proof_(proof), unary_(std::move(unary)), bound_(std::move(bound)) {}
    template <class Context,
              class Node,
              CbsPairCachedHistorySource Source,
              CbsPairHistoryIdentityQuery Query,
              CbsRetainedGraphPairObservation Retained>
    std::optional<CbsPairMatchingResult> operator()(Context& context,
                                                    const Node& node,
                                                    const Source& source,
                                                    const Query& query,
                                                    const Retained& retained) const {
        const auto base = proof_.integerUnits(node.cost);
        const auto extent =
            framework_detail::LinearAssignmentExtent::admit(context.count, context.count);
        if (!base || !extent || context.count > 64)
            return std::nullopt;
        static_assert(CbsExactUnaryUnits<Unary, Context, Node>);
        const auto costs = unary_(context, node);
        if (!costs)
            return std::nullopt;
        std::pmr::vector<std::uint64_t> weights(context.count * context.count, 0, context.memory);
        const auto state = collect(context, source, query, retained, weights, *costs);
        if (!state || !state->lowerBound)
            return state;
        static_assert(CbsIntegerWeightGraphBound<Graph, Context>);
        return bound_(context, node.cost, weights);
    }
};
} // namespace rgn::coordination_detail

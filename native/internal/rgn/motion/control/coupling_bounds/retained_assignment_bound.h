#pragma once
#include <rgn/framework/assignment/linear_assignment_contract.h>
#include <rgn/framework/assignment/linear_assignment_workspace.h>
#include <rgn/framework/math/exact_dyadic_sum.h>
#include <rgn/framework/math/integral_permutation_cycle_floor.h>
#include <rgn/motion/control/coupling_bounds/integer_weight_assignment_domain.h>
#include <rgn/motion/control/reservation_retained_graph_bound_contract.h>
#include <rgn/planning/core/query_failure.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory_resource>
#include <optional>
#include <span>
#include <vector>
namespace rgn::coordination_detail {
template <class Assignment>
class CbsRetainedAssignmentBound {
    framework_detail::ExactDyadicSumCertificate proof_;
    const Assignment& assignment_;
    template <class Context, class Node>
    std::optional<std::pmr::vector<std::uint64_t>> unary(Context& context, const Node& node) const {
        std::pmr::vector<std::uint64_t> values(context.memory);
        values.reserve(context.count);
        for (std::size_t a = 0; a < context.count; ++a) {
            const auto value = proof_.integerUnits(context.cost(a, node.options[a]));
            if (!value)
                return std::nullopt;
            values.push_back(*value);
        }
        return values;
    }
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
    template <class Context>
    std::optional<CbsPairMatchingResult> assign(Context& context,
                                                std::span<const std::uint64_t> weights,
                                                framework_detail::LinearAssignmentExtent extent,
                                                std::uint64_t maximum,
                                                std::uint64_t base) const {
        framework_detail::LinearAssignmentWorkspace<std::pmr::polymorphic_allocator<std::byte>>
            storage(extent, std::pmr::polymorphic_allocator<std::byte>(context.memory));
        CbsIntegerWeightAssignmentDomain domain(context, weights, context.count, maximum);
        static_assert(
            framework_detail::LinearAssignmentPolicy<Assignment,
                                                     decltype(domain),
                                                     std::pmr::polymorphic_allocator<std::byte>>);
        if (assignment_(domain, storage) != framework_detail::LinearAssignmentStatus::complete)
            return std::nullopt;
        const auto successor = [&](std::size_t i) noexcept { return storage.owner[i + 1] - 1; };
        const auto weight = [&](std::size_t a, std::size_t b) noexcept {
            return weights[a * context.count + b];
        };
        const auto floor =
            framework_detail::integralPermutationCycleFloor(context.count, successor, weight);
        if (!floor || *floor > std::numeric_limits<std::uint64_t>::max() - base)
            return std::nullopt;
        const auto result = proof_.valueForUnits(base + *floor);
        return result ? std::optional<CbsPairMatchingResult>{{result, false}} : std::nullopt;
    }

public:
    CbsRetainedAssignmentBound(framework_detail::ExactDyadicSumCertificate proof,
                               const Assignment& assignment) noexcept
        : proof_(proof), assignment_(assignment) {}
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
        const auto costs = unary(context, node);
        if (!costs)
            return std::nullopt;
        std::pmr::vector<std::uint64_t> weights(context.count * context.count, 0, context.memory);
        const auto state = collect(context, source, query, retained, weights, *costs);
        if (!state || !state->lowerBound)
            return state;
        const auto maximum =
            weights.empty() ? 0 : *std::max_element(weights.begin(), weights.end());
        return maximum ? assign(context, weights, *extent, maximum, *base)
                       : std::optional<CbsPairMatchingResult>{{node.cost, false}};
    }
};
} // namespace rgn::coordination_detail

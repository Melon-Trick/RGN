#pragma once
#include <rgn/framework/assignment/linear_assignment_contract.h>
#include <rgn/framework/assignment/linear_assignment_workspace.h>
#include <rgn/framework/math/exact_dyadic_sum.h>
#include <rgn/framework/math/integral_permutation_cycle_floor.h>
#include <rgn/motion/control/cbs/coupling_bounds/integer_weight_assignment_domain.h>
#include <rgn/motion/control/cbs/coupling_bounds/integer_weight_graph_bound_contract.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory_resource>
#include <optional>
#include <span>
namespace rgn::coordination_detail {
template <class Assignment>
class CbsIntegerWeightAssignmentBound {
    framework_detail::ExactDyadicSumCertificate proof_;
    const Assignment& assignment_;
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
    CbsIntegerWeightAssignmentBound(framework_detail::ExactDyadicSumCertificate proof,
                                    const Assignment& assignment) noexcept
        : proof_(proof), assignment_(assignment) {}
    template <class Context>
    std::optional<CbsPairMatchingResult>
    operator()(Context& context, double baseCost, std::span<const std::uint64_t> weights) const {
        const auto base = proof_.integerUnits(baseCost);
        const auto extent =
            framework_detail::LinearAssignmentExtent::admit(context.count, context.count);
        if (!base || !extent || context.count > 64
            || weights.size() != context.count * context.count)
            return std::nullopt;
        const auto maximum =
            weights.empty() ? 0 : *std::max_element(weights.begin(), weights.end());
        if (maximum >= (std::uint64_t{1} << 53))
            return std::nullopt;
        return maximum ? assign(context, weights, *extent, maximum, *base)
                       : std::optional<CbsPairMatchingResult>{{baseCost, false}};
    }
};
} // namespace rgn::coordination_detail

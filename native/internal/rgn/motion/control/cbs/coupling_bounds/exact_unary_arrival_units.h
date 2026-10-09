#pragma once
#include <rgn/framework/math/exact_dyadic_sum.h>
#include <rgn/motion/control/cbs/coupling_bounds/exact_unary_units_contract.h>

#include <cstddef>
namespace rgn::coordination_detail {
class CbsExactUnaryArrivalUnits {
    framework_detail::ExactDyadicSumCertificate proof_;

public:
    explicit CbsExactUnaryArrivalUnits(framework_detail::ExactDyadicSumCertificate proof) noexcept
        : proof_(proof) {}
    template <class Context, class Node>
    std::optional<std::pmr::vector<std::uint64_t>> operator()(Context& context,
                                                              const Node& node) const {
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
};
} // namespace rgn::coordination_detail

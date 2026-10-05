#pragma once
#include <concepts>
#include <optional>
namespace rgn::coordination_detail {
// Pure real-sum improvement from finite nonnegative unary minima and an absolute
// canonical two-term floating pair lower bound. Requires strict binary64 nearest
// and gradual subnormals. Unknown numeric capability/data never means noPath.
// No allocation, callbacks, geometry, credits, mode mutation or retained state.
// The consumer encloses the whole canonical objective before using the gain.
template <class Strategy>
concept CbsPairCouplingCostGain =
    requires(const Strategy& strategy, double first, double second, double lower) {
        { strategy(first, second, lower) } -> std::same_as<std::optional<double>>;
    };
} // namespace rgn::coordination_detail

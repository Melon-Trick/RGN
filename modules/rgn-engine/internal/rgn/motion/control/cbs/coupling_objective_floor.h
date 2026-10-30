#pragma once
#include <rgn/framework/math/nonnegative_float_bounds.h>

#include <algorithm>
#include <cstddef>
#include <optional>
namespace rgn::coordination_detail {
// nodeCost is already an admissible canonical n-term nonnegative objective;
// every feasible component is >= its current unary cost. gain is a real-sum
// lower bound for improvements on disjoint groups, rounded down on accumulation.
// Correct both the current objective's upward error and a future objective's
// downward error using gamma_(n-1), before comparing to the original safe floor.
// This does not prove the gain's domain validity or justify overlapping groups.
inline std::optional<double>
cbsCouplingObjectiveFloor(std::size_t terms, double nodeCost, double gain) noexcept {
    using Round = framework_detail::NonnegativeFloatBounds;
    if (!Round::valid(nodeCost) || !Round::valid(gain))
        return std::nullopt;
    const auto gamma = Round::sumRelativeError(terms);
    if (!gamma)
        return std::nullopt;
    const auto base = Round::down(nodeCost / Round::addUp(1, *gamma));
    const auto factor = Round::subtractDown(1, *gamma);
    const auto bound = Round::down(Round::addDown(base, gain) * factor);
    return std::max(nodeCost, bound);
}
} // namespace rgn::coordination_detail

#pragma once
#include <rgn/framework/math/nonnegative_float_bounds.h>
#include <rgn/motion/control/cbs/coupling_bounds/coupling_cost_contract.h>

#include <optional>
namespace rgn::coordination_detail {
struct CbsPairRealCostGain {
    std::optional<double> operator()(double first, double second, double lower) const noexcept {
        using Round = framework_detail::NonnegativeFloatBounds;
        if (!Round::supported() || !Round::valid(first) || !Round::valid(second)
            || !Round::valid(lower))
            return std::nullopt;
        return Round::subtractDown(Round::down(lower), Round::addUp(first, second));
    }
};
static_assert(CbsPairCouplingCostGain<CbsPairRealCostGain>);
} // namespace rgn::coordination_detail

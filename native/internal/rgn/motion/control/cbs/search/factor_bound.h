#pragma once
#include <rgn/framework/numeric/conservative_factor_ceiling.h>
#include <rgn/planning/core/query_failure.h>

#include <cmath>

namespace rgn::coordination_detail {
class CbsFocalFactorBound final {
public:
    explicit CbsFocalFactorBound(double factor) : factor_(factor) {
        if (!std::isfinite(factor) || factor < 1.
            || !framework_detail::NonnegativeFloatBounds::supported())
            throw query_detail::QueryFailure(PathStatus::invalidRequest);
    }
    double operator()(double minimum) const noexcept {
        return numeric_detail::conservativeFactorCeiling(minimum, factor_);
    }
    double factor() const noexcept {
        return factor_;
    }

private:
    double factor_;
};
} // namespace rgn::coordination_detail

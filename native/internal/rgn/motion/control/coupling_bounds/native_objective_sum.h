#pragma once
#include <rgn/motion/control/reservation_disjoint_group_contract.h>
#include <rgn/planning/core/query_failure.h>

#include <cmath>
namespace rgn::coordination_detail {
// Preserves the existing pair strategy's native-double sum and overflow refusal.
class CbsNativeGroupObjectiveSum {
public:
    explicit CbsNativeGroupObjectiveSum(double cost) : bound_(cost) {}
    void add(CbsDisjointGroup group) {
        bound_ += group.gain;
        if (!std::isfinite(bound_))
            throw query_detail::QueryFailure(PathStatus::budgetExceeded);
    }
    double value() const {
        return bound_;
    }

private:
    double bound_;
};
static_assert(CbsDisjointGroupObjective<CbsNativeGroupObjectiveSum>);
} // namespace rgn::coordination_detail

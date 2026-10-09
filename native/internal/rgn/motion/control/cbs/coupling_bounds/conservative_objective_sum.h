#pragma once
#include <rgn/framework/math/nonnegative_float_bounds.h>
#include <rgn/motion/control/cbs/coupling_objective_floor.h>
#include <rgn/motion/control/cbs/coupling_bounds/native_objective_sum.h>
#include <rgn/motion/control/cbs/coupling_bounds/disjoint_group_contract.h>
#include <rgn/planning/core/query_failure.h>

#include <algorithm>
#include <cstddef>
namespace rgn::coordination_detail {
// Enclose the whole canonical objective; raw pair addition is not a safe floor
// for arbitrary heterogeneous floating magnitudes. Keep its overflow refusal only.
class CbsConservativeGroupObjectiveSum {
public:
    CbsConservativeGroupObjectiveSum(double cost, std::size_t count)
        : legacy_(cost), base_(cost), count_(count) {}
    void add(CbsDisjointGroup group) {
        using Round = framework_detail::NonnegativeFloatBounds;
        legacy_.add(group);
        if (!group.realGain || !Round::valid(*group.realGain))
            throw query_detail::QueryFailure(PathStatus::budgetExceeded);
        gain_ = Round::addDown(gain_, *group.realGain);
        if (count_ == 2) {
            if (!group.pairFloor || !Round::valid(*group.pairFloor))
                throw query_detail::QueryFailure(PathStatus::budgetExceeded);
            pairFloor_ = *group.pairFloor;
        }
    }
    double value() const {
        // The canonical fold of two nonnegative terms IS the pair certificate;
        // no regrouping/error enclosure or reconstruction from a gain is needed.
        if (count_ == 2)
            return std::max(base_, pairFloor_);
        const auto floor = cbsCouplingObjectiveFloor(count_, base_, gain_);
        if (!floor)
            throw query_detail::QueryFailure(PathStatus::budgetExceeded);
        return *floor;
    }

private:
    CbsNativeGroupObjectiveSum legacy_;
    double base_, gain_{}, pairFloor_{};
    std::size_t count_;
};
static_assert(CbsDisjointGroupObjective<CbsConservativeGroupObjectiveSum>);
} // namespace rgn::coordination_detail

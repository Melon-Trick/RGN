#pragma once
#include <rgn/motion/control/cbs/difference_bounds/bounds_contract.h>
#include <rgn/motion/control/cbs/difference_bounds/constraint_contract.h>
#include <rgn/motion/control/cbs/difference_bounds/edge_closure_contract.h>

#include <algorithm>
#include <cstddef>
namespace rgn::coordination_detail {
struct ReservationDenseEdgeClosure {
    template <ReservationDifferenceBoundsView View, class Expand>
    bool operator()(View bounds,
                    std::size_t count,
                    ReservationDifferenceBound maximum,
                    ReservationPreparedDifferenceConstraint prepared,
                    const Expand& expand) const {
        using Status = ReservationDifferenceConstraintStatus;
        if (prepared.status == Status::redundant)
            return true;
        if (prepared.status == Status::contradiction)
            return false;
        const auto [from, to, gap] = prepared.edge;
        for (std::size_t first = 0; first < count; ++first)
            for (std::size_t last = 0; last < count; ++last) {
                expand();
                const auto value = bounds.get(first, from) + gap + bounds.get(to, last);
                if (value > maximum)
                    return false;
                bounds.set(first, last, std::max(bounds.get(first, last), value));
            }
        return true;
    }
};
} // namespace rgn::coordination_detail

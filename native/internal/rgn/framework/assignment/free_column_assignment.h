#pragma once
#include <rgn/framework/assignment/primal_dual_kernel.h>

namespace rgn::framework_detail {
/// End an equal-cost augmenting path at a free column before traversing another
/// matched column. Ascending order remains stable within each occupancy class.
struct FreeAssignmentColumnPreference {
    bool operator()(std::size_t candidate,
                    std::size_t current,
                    std::span<const std::size_t> owner) const noexcept {
        return current != 0 && owner[candidate] == 0 && owner[current] != 0;
    }
};
using FreeColumnAssignment = PrimalDualAssignmentKernel<FreeAssignmentColumnPreference>;
} // namespace rgn::framework_detail

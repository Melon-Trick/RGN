#pragma once
#include <rgn/framework/assignment/linear_assignment_contract.h>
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
// Column no-ops do not add work to the free-column policy. The shared kernel
// retains one cancellation checkpoint per zero-delta step; the default ascending
// policy keeps the historical per-column work and partial refusal trace.
using FreeColumnAssignment =
    PrimalDualAssignmentKernel<FreeAssignmentColumnPreference, AssignmentPotentialWork::omitZero>;
} // namespace rgn::framework_detail

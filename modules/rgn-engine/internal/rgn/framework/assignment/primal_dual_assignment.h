#pragma once
#include <rgn/framework/assignment/primal_dual_kernel.h>

namespace rgn::framework_detail {
/// Retain the first ascending column at an equal reduced cost. This preserves
/// the historical assignment, partial workspace and host callback trace.
struct AscendingAssignmentColumnPreference {
    bool operator()(std::size_t, std::size_t, std::span<const std::size_t>) const noexcept {
        return false;
    }
};
using PrimalDualAssignment = PrimalDualAssignmentKernel<AscendingAssignmentColumnPreference>;
} // namespace rgn::framework_detail

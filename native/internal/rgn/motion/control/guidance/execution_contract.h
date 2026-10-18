#pragma once
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/incremental/navigation_incremental_routes.h>

#include <memory>

namespace rgn::guidance_detail {
/// Shared admission/capability preflight, before transport staging or geometry.
/// O(1) metadata/identity checks, no allocation, callback or ownership transfer.
/// A distinct execution ledger cannot be bypassed by temporary transport buffers.
[[nodiscard]] inline bool validExecution(const NavigationIncrementalSettings& routing,
                                         const QueryControl& execution) {
    return routing.valid() && routing.memoryBudget && !routing.useFineGraph && !execution.observer
           && (!execution.memoryBudget || execution.memoryBudget == routing.memoryBudget);
}
} // namespace rgn::guidance_detail

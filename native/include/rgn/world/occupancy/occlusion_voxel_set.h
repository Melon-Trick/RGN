#pragma once

#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <functional>
#include <unordered_set>

namespace rgn {
/// Owned occupied coordinates. Allocation admission follows the set across moves and swaps,
/// including copies retained after Engine destruction. A default allocator is unbudgeted.
using OcclusionVoxelSet = std::
    unordered_set<Int3, Int3Hash, std::equal_to<>, foundation_detail::SharedBudgetAllocator<Int3>>;
} // namespace rgn

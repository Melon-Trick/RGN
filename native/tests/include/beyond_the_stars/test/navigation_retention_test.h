#pragma once
#include <beyond_the_stars/engine/agents/destination_queue.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/foundation/memory/shared_budget_allocator.h>

#include <atomic>
#include <cstddef>
#include <memory>
namespace beyond_the_stars::test {
// Live request staging measured by the actual allocator, independent of STL object sizes.
inline std::size_t requestStagingBytes() {
    using namespace beyond_the_stars;
    RetainedMemoryBudget ledger(1'048'576);
    runtime_detail::DestinationQueue queue(&ledger);
    static_cast<void>(queue.reset({1, 0, 0}));
    const auto token = std::allocate_shared<std::atomic_bool>(
        foundation_detail::SharedBudgetAllocator<std::atomic_bool>(&ledger), false);
    return ledger.used();
}
} // namespace beyond_the_stars::test

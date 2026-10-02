#pragma once
#include <rgn/engine/agents/destination_queue.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/framework/memory/shared_budget_allocator.h>

#include <atomic>
#include <cstddef>
#include <memory>
namespace rgn::test {
// Live request staging measured by the actual allocator, independent of STL object sizes.
inline std::size_t requestStagingBytes() {
    using namespace rgn;
    RetainedMemoryBudget ledger(1'048'576);
    runtime_detail::DestinationQueue queue(&ledger);
    static_cast<void>(queue.reset({1, 0, 0}));
    const auto token = std::allocate_shared<std::atomic_bool>(
        foundation_detail::SharedBudgetAllocator<std::atomic_bool>(&ledger), false);
    return ledger.used();
}
} // namespace rgn::test

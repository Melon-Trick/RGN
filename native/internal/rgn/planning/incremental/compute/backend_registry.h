#pragma once
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/planning/incremental/compute/batch_backend.h>

#include <memory>
namespace rgn::compute_detail {
struct BatchBackendRegistration {
    std::unique_ptr<IBatchBackend> (*create)(std::shared_ptr<RetainedMemoryBudget>);
    NavigationComputeCapabilities (*capabilities)();
};
/// Immutable composition table. Unknown identities are refused, never substituted.
[[nodiscard]] const BatchBackendRegistration*
    batchBackendRegistration(NavigationComputeBackend) noexcept;
[[nodiscard]] std::unique_ptr<IBatchBackend>
    makeCpuBatchBackend(std::shared_ptr<RetainedMemoryBudget>);
[[nodiscard]] NavigationComputeCapabilities cpuBatchCapabilities();
} // namespace rgn::compute_detail

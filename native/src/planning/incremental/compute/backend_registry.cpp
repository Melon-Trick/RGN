#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/foundation/static_algorithm_table.h>
#include <beyond_the_stars/planning/incremental/compute/backend_registry.h>
#include <beyond_the_stars/planning/incremental/compute/batch_backend.h>
#include <beyond_the_stars/planning/incremental/compute/vulkan_field.h>
#include <beyond_the_stars/planning/incremental/navigation_compute_backend.h>

#include <array>
#include <memory>
#include <utility>
namespace beyond_the_stars::compute_detail {
namespace {
std::unique_ptr<IBatchBackend>
makeVulkanBatchBackend(std::shared_ptr<RetainedMemoryBudget> budget) {
    return std::make_unique<VulkanField>(std::move(budget));
}
NavigationComputeCapabilities vulkanBatchCapabilities() {
    return VulkanField({}).capabilities();
}
constexpr foundation_detail::StaticAlgorithmTable backends{std::array{
    std::pair{NavigationComputeBackend::cpu,
              BatchBackendRegistration{&makeCpuBatchBackend, &cpuBatchCapabilities}},
    std::pair{NavigationComputeBackend::vulkan,
              BatchBackendRegistration{&makeVulkanBatchBackend, &vulkanBatchCapabilities}}}};
} // namespace
const BatchBackendRegistration*
batchBackendRegistration(NavigationComputeBackend backend) noexcept {
    return backends.find(backend);
}
} // namespace beyond_the_stars::compute_detail

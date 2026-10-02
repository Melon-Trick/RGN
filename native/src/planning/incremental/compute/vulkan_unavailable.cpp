#if !defined(RGN_NATIVE_ENABLE_VULKAN) || !RGN_NATIVE_ENABLE_VULKAN
    #include <rgn/planning/incremental/compute/vulkan_field.h>
    #include <rgn/planning/incremental/navigation_compute_backend.h>

    #include <cstddef>
    #include <memory>
    #include <span>

namespace rgn::compute_detail {
struct VulkanField::Impl {};
VulkanField::VulkanField(std::shared_ptr<RetainedMemoryBudget>) {
    throw NavigationComputeNotSupported("Vulkan backend is not compiled");
}
VulkanField::~VulkanField() = default;
BatchResult VulkanField::solve(
    std::span<const Edge>, std::size_t, std::span<Score>, std::span<std::size_t>, std::size_t) {
    throw NavigationComputeNotSupported("Vulkan backend is not compiled");
}
NavigationComputeCapabilities VulkanField::capabilities() const {
    return {NavigationComputeSupport::notSupported,
            false,
            false,
            false,
            0,
            {},
            "Vulkan backend is not compiled"};
}
} // namespace rgn::compute_detail
#endif

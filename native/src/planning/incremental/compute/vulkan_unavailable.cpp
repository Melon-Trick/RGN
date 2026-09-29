#if !defined(BEYONDTHESTARS_NATIVE_ENABLE_VULKAN) || !BEYONDTHESTARS_NATIVE_ENABLE_VULKAN
    #include <beyond_the_stars/planning/incremental/compute/vulkan_field.h>
    #include <beyond_the_stars/planning/incremental/navigation_compute_backend.h>

    #include <cstddef>
    #include <memory>
    #include <span>

namespace beyond_the_stars::compute_detail {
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
} // namespace beyond_the_stars::compute_detail
#endif

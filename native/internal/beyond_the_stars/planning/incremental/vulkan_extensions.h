#pragma once

#include <beyond_the_stars/planning/incremental/navigation_compute_backend.h>

#include <algorithm>
#include <cstring>
#include <vector>

#include <vulkan/vulkan.h>

namespace beyond_the_stars::compute_detail {
// Extension admission is separate from queue, buffer and dispatch ownership.
// Portability devices must opt in at both instance and device creation.
inline bool extensionPresent(const std::vector<VkExtensionProperties>& available,
                             const char* name) {
    return std::any_of(available.begin(), available.end(), [name](const auto& extension) {
        return std::strcmp(extension.extensionName, name) == 0;
    });
}

inline std::vector<const char*> instanceExtensions(PFN_vkGetInstanceProcAddr getProc,
                                                   VkInstanceCreateFlags& flags) {
    std::vector<const char*> result;
#ifdef VK_KHR_portability_enumeration
    const auto enumerate = reinterpret_cast<PFN_vkEnumerateInstanceExtensionProperties>(
        getProc(nullptr, "vkEnumerateInstanceExtensionProperties"));
    if (!enumerate)
        throw NavigationComputeNotSupported("Vulkan instance extension enumeration unavailable");
    std::uint32_t count{};
    if (enumerate(nullptr, &count, nullptr) != VK_SUCCESS)
        throw NavigationComputeNotSupported("Vulkan instance extension enumeration failed");
    std::vector<VkExtensionProperties> available(count);
    if (enumerate(nullptr, &count, available.data()) != VK_SUCCESS)
        throw NavigationComputeNotSupported("Vulkan instance extension snapshot changed");
    if (extensionPresent(available, VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME)
        && extensionPresent(available, VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME)) {
        result.push_back(VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME);
        result.push_back(VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME);
        flags |= VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
    }
#else
    (void)getProc;
    (void)flags;
#endif
    return result;
}

inline std::vector<const char*> deviceExtensions(PFN_vkGetInstanceProcAddr getProc,
                                                 VkInstance instance,
                                                 VkPhysicalDevice physical) {
    const auto enumerate = reinterpret_cast<PFN_vkEnumerateDeviceExtensionProperties>(
        getProc(instance, "vkEnumerateDeviceExtensionProperties"));
    if (!enumerate)
        throw NavigationComputeNotSupported("Vulkan device extension enumeration unavailable");
    std::uint32_t count{};
    if (enumerate(physical, nullptr, &count, nullptr) != VK_SUCCESS)
        throw NavigationComputeNotSupported("Vulkan device extension enumeration failed");
    std::vector<VkExtensionProperties> available(count);
    if (enumerate(physical, nullptr, &count, available.data()) != VK_SUCCESS)
        throw NavigationComputeNotSupported("Vulkan device extension snapshot changed");
    // This name is standardized; its feature structures remain in beta headers.
    constexpr auto portability = "VK_KHR_portability_subset";
    return extensionPresent(available, portability) ? std::vector<const char*>{portability}
                                                    : std::vector<const char*>{};
}
} // namespace beyond_the_stars::compute_detail

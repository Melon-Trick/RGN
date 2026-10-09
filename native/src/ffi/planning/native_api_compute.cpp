#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/native_api.h>
#include <rgn/planning/incremental/navigation_compute_backend.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
using namespace rgn;
using namespace rgn::ffi_detail;
extern "C" RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_compute_capabilities(
    uint32_t backend, uint32_t algorithm, RgnComputeCapabilities* output) {
    if (!validStructure(output, sizeof(*output)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid compute capability output");
    return protect([&] {
        const auto capabilities =
            navigationComputeCapabilities(static_cast<NavigationComputeBackend>(backend),
                                          static_cast<IncrementalAlgorithm>(algorithm));
        RgnComputeCapabilities result = RGN_COMPUTE_CAPABILITIES_INIT;
        result.backend = backend;
        result.status = capabilities.support == NavigationComputeSupport::supported
                            ? RGN_NAVIGATION_SUCCESS
                            : RGN_NAVIGATION_NOT_SUPPORTED;
        result.flags = (capabilities.hardware ? static_cast<uint32_t>(RGN_COMPUTE_HARDWARE) : 0U)
                       | (capabilities.binary64Costs
                              ? static_cast<uint32_t>(RGN_COMPUTE_BINARY64_COSTS)
                              : 0U)
                       | (capabilities.timestamps
                              ? static_cast<uint32_t>(RGN_COMPUTE_TIMESTAMPS)
                              : 0U);
        result.algorithm = algorithm;
        result.maximum_storage_bytes = capabilities.maximumStorageBytes;
        std::copy_n(capabilities.device.data(),
                    std::min(capabilities.device.size(), sizeof(result.device) - 1),
                    result.device);
        std::copy_n(capabilities.message.data(),
                    std::min(capabilities.message.size(), sizeof(result.message) - 1),
                    result.message);
        *output = result;
        return RGN_NAVIGATION_SUCCESS;
    });
}

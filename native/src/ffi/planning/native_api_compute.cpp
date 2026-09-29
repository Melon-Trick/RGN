#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/planning/incremental/navigation_compute_backend.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;
extern "C" BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_compute_capabilities(
    uint32_t backend, uint32_t algorithm, BtsComputeCapabilities* output) {
    if (!validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid compute capability output");
    return protect([&] {
        const auto capabilities =
            navigationComputeCapabilities(static_cast<NavigationComputeBackend>(backend),
                                          static_cast<IncrementalAlgorithm>(algorithm));
        BtsComputeCapabilities result = BTS_COMPUTE_CAPABILITIES_INIT;
        result.backend = backend;
        result.status = capabilities.support == NavigationComputeSupport::supported
                            ? BTS_NAVIGATION_SUCCESS
                            : BTS_NAVIGATION_NOT_SUPPORTED;
        result.flags = (capabilities.hardware ? BTS_COMPUTE_HARDWARE : 0U)
                       | (capabilities.binary64Costs ? BTS_COMPUTE_BINARY64_COSTS : 0U)
                       | (capabilities.timestamps ? BTS_COMPUTE_TIMESTAMPS : 0U);
        result.algorithm = algorithm;
        result.maximum_storage_bytes = capabilities.maximumStorageBytes;
        std::copy_n(capabilities.device.data(),
                    std::min(capabilities.device.size(), sizeof(result.device) - 1),
                    result.device);
        std::copy_n(capabilities.message.data(),
                    std::min(capabilities.message.size(), sizeof(result.message) - 1),
                    result.message);
        *output = result;
        return BTS_NAVIGATION_SUCCESS;
    });
}

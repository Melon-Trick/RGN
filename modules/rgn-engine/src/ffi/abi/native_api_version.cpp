#include <rgn/ffi/abi/structure_sizes.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/native_api.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string_view>

extern "C" {
uint32_t RGN_NATIVE_CALL rgn_native_api_version() {
    return RGN_NATIVE_ABI_VERSION_MAJOR;
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_native_get_version(RgnNativeVersionInfo* versionInfo) {
    using namespace rgn::ffi_detail;
    if (!validStructure(versionInfo, legacyVersionInfoSize))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid version info structure");
    versionInfo->api_major = RGN_NATIVE_ABI_VERSION_MAJOR;
    versionInfo->api_minor = RGN_NATIVE_ABI_VERSION_MINOR;
    versionInfo->api_patch = RGN_NATIVE_ABI_VERSION_PATCH;
    versionInfo->capabilities =
        RgnNativeCapabilityFlags{RGN_NATIVE_CAPABILITY_VOLUME_QUERY}
        | RGN_NATIVE_CAPABILITY_CLEARANCE | RGN_NATIVE_CAPABILITY_KINEMATIC_QUERY
        | RGN_NATIVE_CAPABILITY_SNAPSHOTS | RGN_NATIVE_CAPABILITY_ASYNC_QUERIES
        | RGN_NATIVE_CAPABILITY_TRAJECTORIES | RGN_NATIVE_CAPABILITY_MOVEMENT
        | RGN_NATIVE_CAPABILITY_DIAGNOSTICS | RGN_NATIVE_CAPABILITY_VERSIONED_DISPATCH
        | RGN_NATIVE_CAPABILITY_ENGINE;
#if defined(RGN_HAS_AVOIDANCE)
    versionInfo->capabilities |= RGN_NATIVE_CAPABILITY_AVOIDANCE;
#endif
#if defined(RGN_HAS_GROUND)
    versionInfo->capabilities |= RgnNativeCapabilityFlags{RGN_NATIVE_CAPABILITY_GROUND_NAVIGATION}
                                 | RGN_NATIVE_CAPABILITY_GROUND_DEBUG
                                 | RGN_NATIVE_CAPABILITY_GROUND_STREAMING;
#endif
    if (hasField(versionInfo,
                 offsetof(RgnNativeVersionInfo, product_major),
                 sizeof(versionInfo->product_major)))
        versionInfo->product_major = RGN_PRODUCT_VERSION_MAJOR;
    if (hasField(versionInfo,
                 offsetof(RgnNativeVersionInfo, product_minor),
                 sizeof(versionInfo->product_minor)))
        versionInfo->product_minor = RGN_PRODUCT_VERSION_MINOR;
    if (hasField(versionInfo,
                 offsetof(RgnNativeVersionInfo, product_patch),
                 sizeof(versionInfo->product_patch)))
        versionInfo->product_patch = RGN_PRODUCT_VERSION_PATCH;
    return RGN_NAVIGATION_SUCCESS;
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_native_get_last_error(RgnErrorInfo* error) {
    return rgn::ffi_detail::copyLastError(error);
}
} // extern "C"

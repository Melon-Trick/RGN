#include <beyond_the_stars/ffi/abi/structure_sizes.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/native_api.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string_view>

extern "C" {
uint32_t BTS_NATIVE_CALL bts_native_api_version() {
    return BTS_NATIVE_ABI_VERSION_MAJOR;
}

BtsNavigationStatus BTS_NATIVE_CALL bts_native_get_version(BtsNativeVersionInfo* versionInfo) {
    using namespace beyond_the_stars::ffi_detail;
    if (!validStructure(versionInfo, legacyVersionInfoSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid version info structure");
    versionInfo->api_major = BTS_NATIVE_ABI_VERSION_MAJOR;
    versionInfo->api_minor = BTS_NATIVE_ABI_VERSION_MINOR;
    versionInfo->api_patch = BTS_NATIVE_ABI_VERSION_PATCH;
    versionInfo->capabilities =
        BtsNativeCapabilityFlags{BTS_NATIVE_CAPABILITY_VOLUME_QUERY}
        | BTS_NATIVE_CAPABILITY_CLEARANCE | BTS_NATIVE_CAPABILITY_KINEMATIC_QUERY
        | BTS_NATIVE_CAPABILITY_SNAPSHOTS | BTS_NATIVE_CAPABILITY_ASYNC_QUERIES
        | BTS_NATIVE_CAPABILITY_TRAJECTORIES | BTS_NATIVE_CAPABILITY_MOVEMENT
        | BTS_NATIVE_CAPABILITY_DIAGNOSTICS | BTS_NATIVE_CAPABILITY_VERSIONED_DISPATCH
        | BTS_NATIVE_CAPABILITY_ENGINE;
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    versionInfo->capabilities |= BTS_NATIVE_CAPABILITY_AVOIDANCE;
#endif
#if defined(BEYONDTHESTARS_HAS_GROUND)
    versionInfo->capabilities |= BtsNativeCapabilityFlags{BTS_NATIVE_CAPABILITY_GROUND_NAVIGATION}
                                 | BTS_NATIVE_CAPABILITY_GROUND_DEBUG
                                 | BTS_NATIVE_CAPABILITY_GROUND_STREAMING;
#endif
    if (hasField(versionInfo,
                 offsetof(BtsNativeVersionInfo, product_major),
                 sizeof(versionInfo->product_major)))
        versionInfo->product_major = BTS_PRODUCT_VERSION_MAJOR;
    if (hasField(versionInfo,
                 offsetof(BtsNativeVersionInfo, product_minor),
                 sizeof(versionInfo->product_minor)))
        versionInfo->product_minor = BTS_PRODUCT_VERSION_MINOR;
    if (hasField(versionInfo,
                 offsetof(BtsNativeVersionInfo, product_patch),
                 sizeof(versionInfo->product_patch)))
        versionInfo->product_patch = BTS_PRODUCT_VERSION_PATCH;
    return BTS_NAVIGATION_SUCCESS;
}

BtsNavigationStatus BTS_NATIVE_CALL bts_native_get_last_error(BtsErrorInfo* error) {
    return beyond_the_stars::ffi_detail::copyLastError(error);
}
} // extern "C"

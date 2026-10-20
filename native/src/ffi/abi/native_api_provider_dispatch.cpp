#include <rgn/ffi/abi/provider_dispatch.h>
#include <rgn/native_api.h>
namespace rgn::ffi_detail {
void bindProviderServices(RgnNativeApi& api) noexcept {
    api.provider_info = &rgn_navigation_provider_info;
    api.provider_query_capabilities = &rgn_navigation_provider_query_capabilities;
    api.provider_inspect = &rgn_navigation_provider_inspect;
    api.provider_capture_constraint = &rgn_navigation_provider_capture_constraint;
    api.constraint_destroy = &rgn_navigation_constraint_destroy;
    api.constraint_stamp = &rgn_navigation_constraint_stamp;
    api.constraint_contains = &rgn_navigation_constraint_contains;
    api.constraint_permits_segment = &rgn_navigation_constraint_permits_segment;
    api.constraint_preferred_room = &rgn_navigation_constraint_preferred_room;
    api.provider_estimate = &rgn_navigation_provider_estimate;
    api.estimate_destroy = &rgn_navigation_estimate_destroy;
    api.estimate_info = &rgn_navigation_estimate_info;
    api.estimate_path = &rgn_navigation_estimate_path;
    api.estimate_message = &rgn_navigation_estimate_message;
    api.constraint_callbacks = &rgn_navigation_constraint_callbacks;
    api.constraint_create = &rgn_navigation_constraint_create;
    api.constraint_retain = &rgn_navigation_constraint_retain;
    api.constraint_classify_segment = &rgn_navigation_constraint_classify_segment;
}
} // namespace rgn::ffi_detail

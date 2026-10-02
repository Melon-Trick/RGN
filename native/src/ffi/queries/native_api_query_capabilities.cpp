#include <rgn/engine/navigation_engine.h>
#include <rgn/ffi/engine/engine_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/engine/native_api_engine_shared.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/queries/provider_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/planning/core/query_capabilities.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>

namespace {
void writeCapabilities(const rgn::QueryCapabilities& value, RgnQueryCapabilities& output) {
    output.native_algorithms = value.nativeAlgorithms;
    output.adapted_algorithms = value.adaptedAlgorithms;
    output.supported_features = value.supported;
    output.adapted_features = value.adapted;
    output.unavailable_features = value.unavailable;
}
} // namespace

extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_provider_query_capabilities(
    const RgnNavigationProvider* provider, RgnQueryCapabilities* output) {
    using namespace rgn::ffi_detail;
    if (!provider || !provider->value || !validStructure(output, sizeof(*output)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid provider capabilities");
    return protect([&] {
        const auto owner = provider->value;
        writeCapabilities(owner->queryCapabilities(), *output);
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_query_capabilities(uint64_t domain, RgnQueryCapabilities* output) {
    using namespace rgn;
    if (!ffi_detail::validStructure(output, sizeof(RgnQueryCapabilities)))
        return ffi_detail::fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid capability output");
    const auto value = NavigationEngine::builtinQueryCapabilities(NavDomain::fromValue(domain));
    if (!value)
        return ffi_detail::fail(RGN_NAVIGATION_NOT_SUPPORTED,
                                "no built-in query profile for domain");
    writeCapabilities(*value, *output);
    return RGN_NAVIGATION_SUCCESS;
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_query_capabilities(const RgnNavigationEngine* engine,
                                         const RgnNavigationEngineHandle* region,
                                         RgnQueryCapabilities* output) {
    using namespace rgn;
    if (!engine || !engine->value || !region
        || !ffi_detail::validStructure(output, sizeof(RgnQueryCapabilities)))
        return ffi_detail::fail(RGN_NAVIGATION_INVALID_ARGUMENT,
                                "invalid provider capability request");
    return ffi_detail::protect([&]() -> RgnNavigationStatus {
        const auto value = engine->value->queryCapabilities(ffi_detail::regionHandle(*region));
        if (!value)
            return ffi_detail::fail(RGN_NAVIGATION_INVALID_ARGUMENT, "stale provider handle");
        writeCapabilities(*value, *output);
        return RGN_NAVIGATION_SUCCESS;
    });
}
} // extern "C"

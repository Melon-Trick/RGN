#include <beyond_the_stars/ffi/engine/native_api_engine_shared.h>
#include <beyond_the_stars/ffi/abi/native_api_internal.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/planning/core/query_capabilities.h>

namespace {
void writeCapabilities(const beyond_the_stars::QueryCapabilities& value,
                       BtsQueryCapabilities& output) {
    output.native_algorithms = value.nativeAlgorithms;
    output.adapted_algorithms = value.adaptedAlgorithms;
    output.supported_features = value.supported;
    output.adapted_features = value.adapted;
    output.unavailable_features = value.unavailable;
}
} // namespace

extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_provider_query_capabilities(
    const BtsNavigationProvider* provider, BtsQueryCapabilities* output) {
    using namespace beyond_the_stars::ffi_detail;
    if (!provider || !provider->value || !validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid provider capabilities");
    return protect([&] {
        const auto owner = provider->value;
        writeCapabilities(owner->queryCapabilities(), *output);
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_query_capabilities(uint64_t domain, BtsQueryCapabilities* output) {
    using namespace beyond_the_stars;
    if (!ffi_detail::validStructure(output, sizeof(BtsQueryCapabilities)))
        return ffi_detail::fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid capability output");
    const auto value = NavigationEngine::builtinQueryCapabilities(NavDomain::fromValue(domain));
    if (!value)
        return ffi_detail::fail(BTS_NAVIGATION_NOT_SUPPORTED,
                                "no built-in query profile for domain");
    writeCapabilities(*value, *output);
    return BTS_NAVIGATION_SUCCESS;
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_query_capabilities(const BtsNavigationEngine* engine,
                                         const BtsNavigationEngineHandle* region,
                                         BtsQueryCapabilities* output) {
    using namespace beyond_the_stars;
    if (!engine || !engine->value || !region
        || !ffi_detail::validStructure(output, sizeof(BtsQueryCapabilities)))
        return ffi_detail::fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                                "invalid provider capability request");
    return ffi_detail::protect([&]() -> BtsNavigationStatus {
        const auto value = engine->value->queryCapabilities(ffi_detail::regionHandle(*region));
        if (!value)
            return ffi_detail::fail(BTS_NAVIGATION_INVALID_ARGUMENT, "stale provider handle");
        writeCapabilities(*value, *output);
        return BTS_NAVIGATION_SUCCESS;
    });
}
} // extern "C"

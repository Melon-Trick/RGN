#include <beyond_the_stars/ffi/framework/ownership/owned_operation.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/planning/native_incremental.h>
#include <beyond_the_stars/ffi/queries/path_conversion.h>
#include <beyond_the_stars/ffi/queries/path_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/queries/provider_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/planning/core/query_capabilities.h>
#include <beyond_the_stars/planning/incremental/navigation_provider_routes.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>

using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;
struct BtsProviderRoutes {
    std::shared_ptr<RetainedValue<NavigationProviderRoutes>> value;
};
extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_provider_routes_copy(const BtsProviderRoutes* routes, BtsProviderRoutes** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null fine routes copy output");
    *output = nullptr;
    return ownedOperation(routes, [&](auto& value) {
        auto copy = std::make_unique<BtsProviderRoutes>();
        copy->value = std::make_shared<RetainedValue<NavigationProviderRoutes>>(value);
        *output = copy.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_provider_routes_source(
    BtsProviderRoutes* routes, const BtsNavigationProvider* provider) {
    if (!provider || !provider->value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null fine provider replacement");
    const auto source = provider->value;
    return ownedOperation(routes, [&](auto& value) -> BtsNavigationStatus {
        return value.source(source)
                   ? BTS_NAVIGATION_SUCCESS
                   : fail(BTS_NAVIGATION_NOT_SUPPORTED, "incompatible fine provider replacement");
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_provider_routes_create(const BtsNavigationProvider* provider,
                                      const BtsIncrementalSettings* settings,
                                      uint32_t flow,
                                      BtsProviderRoutes** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null fine routes output");
    *output = nullptr;
    const auto config = incrementalSettings(settings);
    if (!provider || !provider->value || !config || flow > 1)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid fine routing configuration");
    return protect([&]() -> BtsNavigationStatus {
        const auto source = provider->value;
        if (source->queryCapabilities().support(QueryFeature::retainedFineRouting)
            != QueryFeatureSupport::supported)
            return fail(BTS_NAVIGATION_NOT_SUPPORTED, "provider has no fine routing graph");
        auto owner = std::make_unique<BtsProviderRoutes>();
        owner->value =
            std::make_shared<RetainedValue<NavigationProviderRoutes>>(source, *config, flow != 0);
        *output = owner.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_provider_routes_destroy(BtsProviderRoutes* routes) {
    delete routes;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_provider_routes_find(
    BtsProviderRoutes* routes, const BtsNavigationPathQuery* query, BtsNavigationPath** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null fine path output");
    *output = nullptr;
    return ownedOperation(routes, [&](auto& value) -> BtsNavigationStatus {
        const auto options = convertQuery(query);
        if (!options)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid fine path query");
        return createPath(value.find(convert(query->start), convert(query->goal), *options),
                          output);
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_provider_routes_field(BtsProviderRoutes* routes,
                                     const BtsNavigationPathQuery* query,
                                     BtsNavigationFlowField** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null fine field output");
    *output = nullptr;
    return ownedOperation(routes, [&](auto& value) -> BtsNavigationStatus {
        const auto options = convertQuery(query);
        if (!options)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid fine field query");
        auto owner = std::make_unique<BtsNavigationFlowField>();
        owner->value = value.field(convert(query->goal), *options);
        *output = owner.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_provider_routes_info(const BtsProviderRoutes* routes, BtsIncrementalInfo* info) {
    if (!validStructure(info, sizeof(*info)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid fine routing info");
    return ownedOperation(routes, [&](auto& value) -> BtsNavigationStatus {
        *info = incrementalInfo(value.info());
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_provider_routes_clear(BtsProviderRoutes* routes) {
    return ownedOperation(routes, [](auto& value) {
        value.clear();
        return BTS_NAVIGATION_SUCCESS;
    });
}
}

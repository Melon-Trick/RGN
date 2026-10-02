#include <rgn/ffi/framework/ownership/owned_operation.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/planning/native_incremental.h>
#include <rgn/ffi/queries/path_conversion.h>
#include <rgn/ffi/queries/path_handle.h>     // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/queries/provider_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/native_api.h>
#include <rgn/planning/core/query_capabilities.h>
#include <rgn/planning/incremental/navigation_provider_routes.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>

using namespace rgn;
using namespace rgn::ffi_detail;
struct RgnProviderRoutes {
    std::shared_ptr<RetainedValue<NavigationProviderRoutes>> value;
};
extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_provider_routes_copy(const RgnProviderRoutes* routes, RgnProviderRoutes** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null fine routes copy output");
    *output = nullptr;
    return ownedOperation(routes, [&](auto& value) {
        auto copy = std::make_unique<RgnProviderRoutes>();
        copy->value = std::make_shared<RetainedValue<NavigationProviderRoutes>>(value);
        *output = copy.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_provider_routes_source(
    RgnProviderRoutes* routes, const RgnNavigationProvider* provider) {
    if (!provider || !provider->value)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null fine provider replacement");
    const auto source = provider->value;
    return ownedOperation(routes, [&](auto& value) -> RgnNavigationStatus {
        return value.source(source)
                   ? RGN_NAVIGATION_SUCCESS
                   : fail(RGN_NAVIGATION_NOT_SUPPORTED, "incompatible fine provider replacement");
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_provider_routes_create(const RgnNavigationProvider* provider,
                                      const RgnIncrementalSettings* settings,
                                      uint32_t flow,
                                      RgnProviderRoutes** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null fine routes output");
    *output = nullptr;
    const auto config = incrementalSettings(settings);
    if (!provider || !provider->value || !config || flow > 1)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid fine routing configuration");
    return protect([&]() -> RgnNavigationStatus {
        const auto source = provider->value;
        if (source->queryCapabilities().support(QueryFeature::retainedFineRouting)
            != QueryFeatureSupport::supported)
            return fail(RGN_NAVIGATION_NOT_SUPPORTED, "provider has no fine routing graph");
        auto owner = std::make_unique<RgnProviderRoutes>();
        owner->value =
            std::make_shared<RetainedValue<NavigationProviderRoutes>>(source, *config, flow != 0);
        *output = owner.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_navigation_provider_routes_destroy(RgnProviderRoutes* routes) {
    delete routes;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_provider_routes_find(
    RgnProviderRoutes* routes, const RgnNavigationPathQuery* query, RgnNavigationPath** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null fine path output");
    *output = nullptr;
    return ownedOperation(routes, [&](auto& value) -> RgnNavigationStatus {
        const auto options = convertQuery(query);
        if (!options)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid fine path query");
        return createPath(value.find(convert(query->start), convert(query->goal), *options),
                          output);
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_provider_routes_field(RgnProviderRoutes* routes,
                                     const RgnNavigationPathQuery* query,
                                     RgnNavigationFlowField** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null fine field output");
    *output = nullptr;
    return ownedOperation(routes, [&](auto& value) -> RgnNavigationStatus {
        const auto options = convertQuery(query);
        if (!options)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid fine field query");
        auto owner = std::make_unique<RgnNavigationFlowField>();
        owner->value = value.field(convert(query->goal), *options);
        *output = owner.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_provider_routes_info(const RgnProviderRoutes* routes, RgnIncrementalInfo* info) {
    if (!validStructure(info, sizeof(*info)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid fine routing info");
    return ownedOperation(routes, [&](auto& value) -> RgnNavigationStatus {
        *info = incrementalInfo(value.info());
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_provider_routes_clear(RgnProviderRoutes* routes) {
    return ownedOperation(routes, [](auto& value) {
        value.clear();
        return RGN_NAVIGATION_SUCCESS;
    });
}
}

#include <rgn/engine/navigation_engine.h>
#include <rgn/ffi/engine/engine_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/engine/native_api_engine_shared.h>
#include <rgn/ffi/framework/ownership/owned_operation.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/planning/native_incremental.h>
#include <rgn/native_api.h>
#include <rgn/planning/incremental/navigation_domain_routes.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>

using namespace rgn;
using namespace rgn::ffi_detail;
struct RgnDomainRoutes {
    std::shared_ptr<RetainedValue<NavigationDomainRoutes>> value;
};
extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_domain_routes_provider_info(
    const RgnDomainRoutes* routes, uint64_t provider, RgnIncrementalInfo* info) {
    if (!validStructure(info, sizeof(*info)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid fine domain info");
    return ownedOperation(routes, [&](auto& value) {
        *info = incrementalInfo(value.providerInfo(provider));
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_domain_routes_create(
    const RgnIncrementalSettings* settings, uint32_t flow, RgnDomainRoutes** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null retained domain output");
    *output = nullptr;
    const auto config = incrementalSettings(settings);
    if (!config || flow > 1)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid retained domain settings");
    return protect([&] {
        auto result = std::make_unique<RgnDomainRoutes>();
        result->value = std::make_shared<RetainedValue<NavigationDomainRoutes>>(*config, flow != 0);
        *output = result.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_navigation_domain_routes_destroy(RgnDomainRoutes* routes) {
    delete routes;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_domain_routes_clear(RgnDomainRoutes* routes) {
    return ownedOperation(routes, [](auto& value) {
        value.clear();
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_domain_routes_info(const RgnDomainRoutes* routes,
                                                                      RgnIncrementalInfo* info) {
    if (!validStructure(info, sizeof(*info)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid retained domain info");
    return ownedOperation(routes, [&](auto& value) {
        *info = incrementalInfo(value.info());
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_set_domain_routes(RgnNavigationEngine* engine,
                                        const RgnNavigationEngineHandle* agent,
                                        const RgnDomainRoutes* routes) {
    if (!engine || !engine->value || !agent || !agentHandle(*agent).valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid retained routing agent");
    const auto attach = [&](std::shared_ptr<NavigationDomainRoutes> value) {
        return engine->value->setRetainedRouting(agentHandle(*agent), std::move(value))
                   ? RGN_NAVIGATION_SUCCESS
                   : fail(RGN_NAVIGATION_INVALID_ARGUMENT, "unknown retained routing agent");
    };
    if (!routes)
        return protect([&] { return attach({}); });
    return ownedOperation(routes, [&](auto& value) {
        return attach(std::shared_ptr<NavigationDomainRoutes>(routes->value, &value));
    });
}
}

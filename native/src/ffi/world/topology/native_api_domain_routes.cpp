#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/ffi/engine/engine_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/engine/native_api_engine_shared.h>
#include <beyond_the_stars/ffi/framework/ownership/owned_operation.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/planning/native_incremental.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/planning/incremental/navigation_domain_routes.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>

using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;
struct BtsDomainRoutes {
    std::shared_ptr<RetainedValue<NavigationDomainRoutes>> value;
};
extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_domain_routes_provider_info(
    const BtsDomainRoutes* routes, uint64_t provider, BtsIncrementalInfo* info) {
    if (!validStructure(info, sizeof(*info)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid fine domain info");
    return ownedOperation(routes, [&](auto& value) {
        *info = incrementalInfo(value.providerInfo(provider));
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_domain_routes_create(
    const BtsIncrementalSettings* settings, uint32_t flow, BtsDomainRoutes** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null retained domain output");
    *output = nullptr;
    const auto config = incrementalSettings(settings);
    if (!config || flow > 1)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid retained domain settings");
    return protect([&] {
        auto result = std::make_unique<BtsDomainRoutes>();
        result->value = std::make_shared<RetainedValue<NavigationDomainRoutes>>(*config, flow != 0);
        *output = result.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_domain_routes_destroy(BtsDomainRoutes* routes) {
    delete routes;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_domain_routes_clear(BtsDomainRoutes* routes) {
    return ownedOperation(routes, [](auto& value) {
        value.clear();
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_domain_routes_info(const BtsDomainRoutes* routes,
                                                                      BtsIncrementalInfo* info) {
    if (!validStructure(info, sizeof(*info)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid retained domain info");
    return ownedOperation(routes, [&](auto& value) {
        *info = incrementalInfo(value.info());
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_set_domain_routes(BtsNavigationEngine* engine,
                                        const BtsNavigationEngineHandle* agent,
                                        const BtsDomainRoutes* routes) {
    if (!engine || !engine->value || !agent || !agentHandle(*agent).valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid retained routing agent");
    const auto attach = [&](std::shared_ptr<NavigationDomainRoutes> value) {
        return engine->value->setRetainedRouting(agentHandle(*agent), std::move(value))
                   ? BTS_NAVIGATION_SUCCESS
                   : fail(BTS_NAVIGATION_INVALID_ARGUMENT, "unknown retained routing agent");
    };
    if (!routes)
        return protect([&] { return attach({}); });
    return ownedOperation(routes, [&](auto& value) {
        return attach(std::shared_ptr<NavigationDomainRoutes>(routes->value, &value));
    });
}
}

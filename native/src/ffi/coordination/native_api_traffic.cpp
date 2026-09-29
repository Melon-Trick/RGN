#include <beyond_the_stars/ffi/engine/native_api_engine_shared.h>
#include <beyond_the_stars/ffi/coordination/native_api_traffic_shared.h>

#include <cstddef>

#include "beyond_the_stars/ffi/abi/native_api_internal.h"
#include "beyond_the_stars/native_api.h"

extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_set_braking(
    BtsNavigationEngine* engine, const BtsNavigationEngineHandle* handle, uint32_t braking) {
    using namespace beyond_the_stars::ffi_detail;
    if (!engine || !engine->value || !handle || braking > 1)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid braking request");
    return protect([&]() -> BtsNavigationStatus {
        return engine->value->setBraking(agentHandle(*handle), braking != 0)
                   ? BTS_NAVIGATION_SUCCESS
                   : fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                          "braking requires an unreserved live route");
    });
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_set_traffic(BtsNavigationEngine* engine,
                                  const BtsNavigationEngineHandle* handle,
                                  const BtsTrafficSettings* config) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    const auto settings = trafficSettings(config);
    if (!engine || !engine->value || !handle || !settings)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid traffic configuration");
    return protect([&]() -> BtsNavigationStatus {
        return engine->value->setTrafficSettings(agentHandle(*handle), *settings)
                   ? BTS_NAVIGATION_SUCCESS
                   : fail(BTS_NAVIGATION_INVALID_ARGUMENT, "traffic configuration refused");
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_get_traffic(const BtsNavigationEngine* engine,
                                  const BtsNavigationEngineHandle* handle,
                                  BtsTrafficInfo* output) {
    using namespace beyond_the_stars::ffi_detail;
    if (!engine || !engine->value || !handle || !validStructure(output, sizeof(BtsTrafficInfo)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid traffic result storage");
    return protect([&]() -> BtsNavigationStatus {
        const auto result = engine->value->trafficStatus(agentHandle(*handle));
        if (!result)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "unknown traffic agent");
        copyTraffic(*result, *output);
        return BTS_NAVIGATION_SUCCESS;
    });
}
}

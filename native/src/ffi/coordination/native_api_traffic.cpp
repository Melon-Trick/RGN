#include <rgn/engine/navigation_engine.h>
#include <rgn/ffi/coordination/native_api_traffic_shared.h>
#include <rgn/ffi/engine/engine_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/engine/native_api_engine_shared.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/native_api.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>

extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_engine_set_braking(
    RgnNavigationEngine* engine, const RgnNavigationEngineHandle* handle, uint32_t braking) {
    using namespace rgn::ffi_detail;
    if (!engine || !engine->value || !handle || braking > 1)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid braking request");
    return protect([&]() -> RgnNavigationStatus {
        return engine->value->setBraking(agentHandle(*handle), braking != 0)
                   ? RGN_NAVIGATION_SUCCESS
                   : fail(RGN_NAVIGATION_INVALID_ARGUMENT,
                          "braking requires an unreserved live route");
    });
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_set_traffic(RgnNavigationEngine* engine,
                                  const RgnNavigationEngineHandle* handle,
                                  const RgnTrafficSettings* config) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
    const auto settings = trafficSettings(config);
    if (!engine || !engine->value || !handle || !settings)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid traffic configuration");
    return protect([&]() -> RgnNavigationStatus {
        return engine->value->setTrafficSettings(agentHandle(*handle), *settings)
                   ? RGN_NAVIGATION_SUCCESS
                   : fail(RGN_NAVIGATION_INVALID_ARGUMENT, "traffic configuration refused");
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_get_traffic(const RgnNavigationEngine* engine,
                                  const RgnNavigationEngineHandle* handle,
                                  RgnTrafficInfo* output) {
    using namespace rgn::ffi_detail;
    if (!engine || !engine->value || !handle || !validStructure(output, sizeof(RgnTrafficInfo)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid traffic result storage");
    return protect([&]() -> RgnNavigationStatus {
        const auto result = engine->value->trafficStatus(agentHandle(*handle));
        if (!result)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "unknown traffic agent");
        copyTraffic(*result, *output);
        return RGN_NAVIGATION_SUCCESS;
    });
}
}

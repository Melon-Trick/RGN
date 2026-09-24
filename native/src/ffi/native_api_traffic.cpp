#include <beyond_the_stars/ffi/native_api_engine_shared.h>

#include <cstddef>
#include <cstdint>
#include <limits>

#include "beyond_the_stars/ffi/native_api_internal.h"
#include "beyond_the_stars/native_api.h"

extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_set_traffic(BtsNavigationEngine* engine,
                                  const BtsNavigationEngineHandle* handle,
                                  const BtsTrafficSettings* config) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!engine || !engine->value || !handle || !validStructure(config, sizeof(BtsTrafficSettings))
        || config->enabled > 1 || config->reserved || config->reserved2
        || config->maximum_forecast_steps > std::numeric_limits<std::size_t>::max())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid traffic configuration");
    return protect([&]() -> BtsNavigationStatus {
        const auto settings =
            NavigationTrafficSettings{}
                .automatic(config->enabled != 0)
                .interval(config->interval_seconds)
                .cooldown(config->cooldown_seconds)
                .gain(config->minimum_gain_seconds, config->minimum_gain_ratio)
                .prediction(config->forecast_time_step,
                            static_cast<std::size_t>(config->maximum_forecast_steps));
        return engine->value->setTrafficSettings(agentHandle(*handle), settings)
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
        output->decision = static_cast<std::uint32_t>(result->decision);
        output->status = static_cast<std::uint32_t>(result->status);
        output->current_seconds = result->currentSeconds;
        output->candidate_seconds = result->candidateSeconds;
        output->forecast_steps = result->forecastSteps;
        return BTS_NAVIGATION_SUCCESS;
    });
}
}

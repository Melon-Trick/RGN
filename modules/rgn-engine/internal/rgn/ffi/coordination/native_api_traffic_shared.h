#pragma once
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/motion/control/navigation_traffic_arbitration.h>
#include <rgn/native_api.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>

namespace rgn::ffi_detail {
inline std::optional<NavigationTrafficSettings>
trafficSettings(const RgnTrafficSettings* config) noexcept {
    if (!validStructure(config, sizeof(RgnTrafficSettings)) || config->enabled > 1
        || config->reserved || config->reserved2
        || config->maximum_forecast_steps > std::numeric_limits<std::size_t>::max())
        return std::nullopt;
    const auto settings = NavigationTrafficSettings{}
                              .automatic(config->enabled != 0)
                              .interval(config->interval_seconds)
                              .cooldown(config->cooldown_seconds)
                              .gain(config->minimum_gain_seconds, config->minimum_gain_ratio)
                              .prediction(config->forecast_time_step,
                                          static_cast<std::size_t>(config->maximum_forecast_steps));
    return settings.valid() ? std::optional{settings} : std::nullopt;
}
inline void copyTraffic(const NavigationTrafficResult& result, RgnTrafficInfo& output) noexcept {
    output.decision = static_cast<std::uint32_t>(result.decision);
    output.status = static_cast<std::uint32_t>(result.status);
    output.current_seconds = result.currentSeconds;
    output.candidate_seconds = result.candidateSeconds;
    output.forecast_steps = result.forecastSteps;
}
} // namespace rgn::ffi_detail

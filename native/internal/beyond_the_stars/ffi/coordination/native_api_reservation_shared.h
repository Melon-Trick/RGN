#pragma once
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/ffi/agents/native_api_driven_shared.h>
#include <beyond_the_stars/ffi/coordination/native_api_cbs_shared.h>
#include <beyond_the_stars/ffi/engine/native_api_engine_shared.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/motion/motion_conversion.h>
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_reservation_cbs_settings.h>
#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>
#include <beyond_the_stars/native_api.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>

namespace beyond_the_stars::ffi_detail {
inline std::optional<NavigationReservationRecoverySettings>
recoverySettings(const BtsReservationRecoverySettings* settings) noexcept {
    if (!validStructure(settings, offsetof(BtsReservationRecoverySettings, braking))
        || settings->maximum_steps > std::numeric_limits<std::size_t>::max()
        || settings->maximum_agents > std::numeric_limits<std::size_t>::max()
        || settings->maximum_points > std::numeric_limits<std::size_t>::max())
        return std::nullopt;
    constexpr auto brakingSize = offsetof(BtsReservationRecoverySettings, delay_departure);
    constexpr auto delaySize = offsetof(BtsReservationRecoverySettings, maximum_priority_orders);
    const bool hasBraking = settings->struct_size >= brakingSize;
    const bool hasDelay = settings->struct_size >= delaySize;
    constexpr auto ordersSize = offsetof(BtsReservationRecoverySettings, algorithm);
    const bool hasOrders = settings->struct_size >= ordersSize;
    const bool hasCbs = settings->struct_size >= sizeof(*settings);
    if ((settings->struct_size != offsetof(BtsReservationRecoverySettings, braking)
         && settings->struct_size != brakingSize && settings->struct_size != delaySize
         && settings->struct_size != ordersSize && !hasCbs)
        || (hasBraking && (settings->braking > 1 || settings->reserved3 != 0))
        || (hasDelay && (settings->delay_departure > 1 || settings->reserved4 != 0))
        || (hasOrders
            && settings->maximum_priority_orders > std::numeric_limits<std::size_t>::max()))
        return std::nullopt;
    auto config =
        NavigationReservationRecoverySettings{}
            .step(settings->time_step)
            .margin(settings->tracking_margin)
            .steps(static_cast<std::size_t>(settings->maximum_steps))
            .hold(settings->goal_hold_seconds)
            .agents(static_cast<std::size_t>(settings->maximum_agents))
            .points(static_cast<std::size_t>(settings->maximum_points))
            .brake(hasBraking && settings->braking != 0)
            .delay(hasDelay && settings->delay_departure != 0)
            .orders(hasOrders ? static_cast<std::size_t>(settings->maximum_priority_orders) : 1);
    if (hasCbs) {
        if (settings->reserved5 != 0)
            return std::nullopt;
        const auto cbs = cbsSettings(settings->cbs_settings);
        if (!cbs)
            return std::nullopt;
        config.cbsSettings = *cbs;
        config.strategy(static_cast<NavigationReservationAlgorithm>(settings->algorithm));
    }
    return config.valid() ? std::optional{config} : std::nullopt;
}
inline BtsNavigationStatus recoveryBufferStatus(const BtsReservationRecoveryBuffer* buffer,
                                                std::uint64_t count,
                                                std::uint64_t maximumPoints) {
    if (!validStructure(buffer, sizeof(BtsReservationRecoveryBuffer))
        || !validStructure(buffer->info, sizeof(BtsReservationRecoveryInfo)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid recovery result storage");
    if (!buffer->schedules || !buffer->points || buffer->schedule_capacity < count
        || buffer->point_capacity < maximumPoints)
        return fail(BTS_NAVIGATION_BUDGET_EXCEEDED, "reservation recovery output capacity");
    return BTS_NAVIGATION_SUCCESS;
}
inline std::optional<std::vector<NavigationReservationObservation<NavigationEngineAgentHandle>>>
recoveryObservations(const BtsReservationRecoveryObservation* observations, std::size_t count) {
    if (!observations || !count)
        return std::nullopt;
    std::vector<NavigationReservationObservation<NavigationEngineAgentHandle>> result;
    result.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        if (!validStructure(&observations[i].observed, sizeof(BtsMovementState)))
            return std::nullopt;
        result.push_back(
            {agentHandle(observations[i].agent), convertMovementState(observations[i].observed)});
    }
    return result;
}
inline std::optional<std::vector<NavigationReservationObservation<NavigationEngineAgentHandle>>>
recoveryObservations(const BtsReservationModelObservation* observations, std::size_t count) {
    if (!observations || !count)
        return std::nullopt;
    std::vector<NavigationReservationObservation<NavigationEngineAgentHandle>> result;
    result.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        const auto& item = observations[i];
        if (!validStructure(&item.base.observed, sizeof(BtsMovementState)))
            return std::nullopt;
        NavigationReservationObservation<NavigationEngineAgentHandle> converted{
            agentHandle(item.base.agent), convertMovementState(item.base.observed)};
        if (item.dynamics) {
            if (!validStructure(item.dynamics, sizeof(*item.dynamics)) || item.dynamics->controller)
                return std::nullopt;
            converted.dynamics = drivenForecast(item.dynamics, false);
            if (!converted.dynamics)
                return std::nullopt;
        }
        if (!converted.valid())
            return std::nullopt;
        result.push_back(std::move(converted));
    }
    return result;
}
inline void copyRecovery(const NavigationReservationRecovery& result,
                         const BtsReservationRecoveryBuffer& buffer) noexcept {
    auto& info = *buffer.info;
    info.path_status = static_cast<std::uint32_t>(result.status);
    info.reservation_status = static_cast<std::uint32_t>(result.conflict.status);
    info.failed_agent = result.failedAgent == std::numeric_limits<std::size_t>::max()
                            ? UINT64_MAX
                            : static_cast<std::uint64_t>(result.failedAgent);
    info.other_agent = result.conflict.otherAgent;
    info.conflict_seconds = result.conflict.seconds;
    info.schedule_count = result.schedules.size();
    info.point_count = 0;
    for (std::size_t i = 0; i < result.schedules.size(); ++i) {
        const auto& schedule = result.schedules[i];
        auto& output = buffer.schedules[i];
        output.point_offset = info.point_count;
        output.point_count = schedule.points.size();
        output.steps = schedule.steps;
        output.terminal = BTS_MOVEMENT_STATE_INIT;
        copyMovementState(schedule.terminal, output.terminal);
        for (const auto& point : schedule.points)
            buffer.points[info.point_count++] = {convert(point.position), 0, point.seconds};
    }
}
} // namespace beyond_the_stars::ffi_detail

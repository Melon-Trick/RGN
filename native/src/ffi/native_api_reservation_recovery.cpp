#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/ffi/native_api_coordination_internal.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/native_api_engine_shared.h>
#include <beyond_the_stars/ffi/native_api_internal.h>
#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <limits>
#include <vector>

using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;

namespace {
BtsNavigationStatus reconcileReservations(bool replan,
                                          BtsNavigationEngine* engine,
                                          BtsReservations* table,
                                          const BtsReservationRecoveryObservation* observations,
                                          uint64_t count,
                                          const BtsReservationRecoverySettings* settings,
                                          BtsReservationRecoverySchedule* schedules,
                                          uint64_t scheduleCapacity,
                                          BtsTimedPoint* points,
                                          uint64_t pointCapacity,
                                          BtsReservationRecoveryInfo* info,
                                          const BtsVec3* destinations = nullptr) {
    if (!engine || !engine->value || !table || !table->value || !observations || count == 0
        || !validStructure(settings, offsetof(BtsReservationRecoverySettings, braking))
        || !validStructure(info, sizeof(*info))
        || settings->maximum_steps > std::numeric_limits<std::size_t>::max()
        || settings->maximum_agents > std::numeric_limits<std::size_t>::max()
        || settings->maximum_points > std::numeric_limits<std::size_t>::max()
        || count > settings->maximum_agents)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid reservation recovery input");
    // No two-pass retry: storage admission precedes this operation's atomic publication.
    if (!schedules || !points || scheduleCapacity < count
        || pointCapacity < settings->maximum_points)
        return fail(BTS_NAVIGATION_BUDGET_EXCEEDED, "reservation recovery output capacity");
    constexpr auto brakingSize = offsetof(BtsReservationRecoverySettings, delay_departure);
    const bool hasBraking = settings->struct_size >= brakingSize;
    constexpr auto delaySize = offsetof(BtsReservationRecoverySettings, maximum_priority_orders);
    const bool hasDelay = settings->struct_size >= delaySize;
    const bool hasOrders = settings->struct_size >= sizeof(*settings);
    if ((settings->struct_size != offsetof(BtsReservationRecoverySettings, braking)
         && settings->struct_size != brakingSize && settings->struct_size != delaySize
         && !hasOrders)
        || (hasBraking && (settings->braking > 1 || settings->reserved3 != 0))
        || (hasDelay && (settings->delay_departure > 1 || settings->reserved4 != 0))
        || (hasOrders
            && settings->maximum_priority_orders > std::numeric_limits<std::size_t>::max()))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid recovery settings extension");
    return protect([&]() -> BtsNavigationStatus {
        const auto config =
            NavigationReservationRecoverySettings{}
                .step(settings->time_step)
                .margin(settings->tracking_margin)
                .steps(static_cast<std::size_t>(settings->maximum_steps))
                .hold(settings->goal_hold_seconds)
                .agents(static_cast<std::size_t>(settings->maximum_agents))
                .points(static_cast<std::size_t>(settings->maximum_points))
                .brake(hasBraking && settings->braking != 0)
                .delay(hasDelay && settings->delay_departure != 0)
                .orders(hasOrders ? static_cast<std::size_t>(settings->maximum_priority_orders)
                                  : 1);
        if (!config.valid())
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid reservation recovery settings");
        std::vector<NavigationReservationObservation<NavigationEngineAgentHandle>> converted;
        converted.reserve(static_cast<std::size_t>(count));
        std::vector<Vec3> goals;
        if (destinations)
            goals.reserve(static_cast<std::size_t>(count));
        for (std::size_t i = 0; i < count; ++i) {
            if (!validStructure(&observations[i].observed, sizeof(BtsMovementState)))
                return fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                            "invalid recovery movement observation");
            converted.push_back({agentHandle(observations[i].agent),
                                 convertMovementState(observations[i].observed)});
            if (destinations)
                goals.push_back(convert(destinations[i]));
        }
        const auto result =
            destinations
                ? engine->value->navigateReservations(*table->value, converted, goals, config)
            : replan ? engine->value->replanReservations(*table->value, converted, config)
                     : engine->value->recoverReservations(*table->value, converted, config);
        info->path_status = static_cast<uint32_t>(result.status);
        info->reservation_status = static_cast<uint32_t>(result.conflict.status);
        info->failed_agent = result.failedAgent == std::numeric_limits<std::size_t>::max()
                                 ? UINT64_MAX
                                 : static_cast<uint64_t>(result.failedAgent);
        info->other_agent = result.conflict.otherAgent;
        info->conflict_seconds = result.conflict.seconds;
        info->schedule_count = result.schedules.size();
        info->point_count = 0;
        for (std::size_t i = 0; i < result.schedules.size(); ++i) {
            const auto& schedule = result.schedules[i];
            auto& output = schedules[i];
            output.point_offset = info->point_count;
            output.point_count = schedule.points.size();
            output.steps = schedule.steps;
            output.terminal = BTS_MOVEMENT_STATE_INIT;
            copyMovementState(schedule.terminal, output.terminal);
            for (const auto& point : schedule.points)
                points[info->point_count++] = {convert(point.position), 0, point.seconds};
        }
        return BTS_NAVIGATION_SUCCESS;
    });
}

} // namespace
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_recover_reservations(BtsNavigationEngine* engine,
                                           BtsReservations* table,
                                           const BtsReservationRecoveryObservation* observations,
                                           uint64_t count,
                                           const BtsReservationRecoverySettings* settings,
                                           BtsReservationRecoverySchedule* schedules,
                                           uint64_t scheduleCapacity,
                                           BtsTimedPoint* points,
                                           uint64_t pointCapacity,
                                           BtsReservationRecoveryInfo* info) {
    return reconcileReservations(false,
                                 engine,
                                 table,
                                 observations,
                                 count,
                                 settings,
                                 schedules,
                                 scheduleCapacity,
                                 points,
                                 pointCapacity,
                                 info);
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_replan_reservations(BtsNavigationEngine* engine,
                                          BtsReservations* table,
                                          const BtsReservationRecoveryObservation* observations,
                                          uint64_t count,
                                          const BtsReservationRecoverySettings* settings,
                                          BtsReservationRecoverySchedule* schedules,
                                          uint64_t scheduleCapacity,
                                          BtsTimedPoint* points,
                                          uint64_t pointCapacity,
                                          BtsReservationRecoveryInfo* info) {
    return reconcileReservations(true,
                                 engine,
                                 table,
                                 observations,
                                 count,
                                 settings,
                                 schedules,
                                 scheduleCapacity,
                                 points,
                                 pointCapacity,
                                 info);
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_navigate_reservations(BtsNavigationEngine* engine,
                                            BtsReservations* table,
                                            const BtsReservationRecoveryObservation* observations,
                                            uint64_t count,
                                            const BtsVec3* destinations,
                                            const BtsReservationRecoverySettings* settings,
                                            BtsReservationRecoverySchedule* schedules,
                                            uint64_t scheduleCapacity,
                                            BtsTimedPoint* points,
                                            uint64_t pointCapacity,
                                            BtsReservationRecoveryInfo* info) {
    if (!destinations)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "group destinations are required");
    return reconcileReservations(true,
                                 engine,
                                 table,
                                 observations,
                                 count,
                                 settings,
                                 schedules,
                                 scheduleCapacity,
                                 points,
                                 pointCapacity,
                                 info,
                                 destinations);
}

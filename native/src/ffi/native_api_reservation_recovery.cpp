#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/ffi/copy_range.h>
#include <beyond_the_stars/ffi/native_api_coordination_internal.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/native_api_engine_shared.h>
#include <beyond_the_stars/ffi/native_api_formation_shared.h>
#include <beyond_the_stars/ffi/native_api_internal.h>
#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <limits>
#include <utility>
#include <vector>

#include "beyond_the_stars/navigation/foundation/navigation_transform.h"
#include "beyond_the_stars/planning/coordination/navigation_formation.h"

using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;

namespace {
struct FormationInput {
    NavigationTransform frame;
    NavigationFormationSettings settings;
    const BtsFormationSlot* slots{};
    std::size_t slotCount{};
    BtsFormationInfo* info{};
    BtsFormationAssignment* assignments{};
};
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
                                          const BtsVec3* destinations = nullptr,
                                          const FormationInput* formation = nullptr) {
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
        auto result =
            formation ? NavigationReservationRecovery{}
            : destinations
                ? engine->value->navigateReservations(*table->value, converted, goals, config)
            : replan ? engine->value->replanReservations(*table->value, converted, config)
                     : engine->value->recoverReservations(*table->value, converted, config);
        if (formation) {
            const auto slots = formationSlots(formation->slots, formation->slotCount);
            auto executed = engine->value->navigateFormation(
                *table->value, converted, formation->frame, formation->settings, config, slots);
            *formation->info = formationInfo(executed.placement);
            for (std::size_t i = 0; i < executed.placement.assignments.size(); ++i)
                formation->assignments[i] = formationAssignment(executed.placement.assignments[i]);
            result = std::move(executed.admission);
        }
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

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_navigate_formation(BtsNavigationEngine* engine,
                                         BtsReservations* table,
                                         const BtsReservationRecoveryObservation* observations,
                                         uint64_t count,
                                         const BtsPluginTransform* frame,
                                         const BtsFormationSettings* formation,
                                         const BtsFormationSlot* slots,
                                         uint64_t slotCount,
                                         const BtsReservationRecoverySettings* recovery,
                                         BtsFormationInfo* placement,
                                         BtsFormationAssignment* assignments,
                                         uint64_t assignmentCapacity,
                                         BtsReservationRecoverySchedule* schedules,
                                         uint64_t scheduleCapacity,
                                         BtsTimedPoint* points,
                                         uint64_t pointCapacity,
                                         BtsReservationRecoveryInfo* info) {
    if (!frame || !validStructure(formation, sizeof(*formation))
        || !validStructure(placement, sizeof(*placement)) || !validBuffer(slots, slotCount))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid formation navigation input");
    const auto config = formationSettings(*formation);
    if (!config || count > config->maximumAgents || slotCount > config->maximumSlots)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid formation navigation limits");
    if (!assignments || assignmentCapacity < count)
        return fail(BTS_NAVIGATION_BUDGET_EXCEEDED, "formation assignment output capacity");
    const FormationInput input{
        {convert(frame->translation), convert(frame->forward), convert(frame->up)},
        *config,
        slots,
        static_cast<std::size_t>(slotCount),
        placement,
        assignments};
    return reconcileReservations(true,
                                 engine,
                                 table,
                                 observations,
                                 count,
                                 recovery,
                                 schedules,
                                 scheduleCapacity,
                                 points,
                                 pointCapacity,
                                 info,
                                 nullptr,
                                 &input);
}

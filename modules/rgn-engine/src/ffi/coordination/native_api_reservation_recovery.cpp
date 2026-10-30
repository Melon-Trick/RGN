#include <rgn/engine/navigation_engine.h>
#include <rgn/ffi/coordination/formations/native_api_formation_shared.h>
#include <rgn/ffi/coordination/native_api_coordination_internal.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/coordination/native_api_reservation_shared.h>
#include <rgn/ffi/engine/engine_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/framework/transport/copy_range.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/motion/actions/native_action_prediction.h>
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/motion/control/navigation_reservation_recovery.h>
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_transform.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_formation.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>

using namespace rgn;
using namespace rgn::ffi_detail;

namespace {
struct FormationInput {
    NavigationTransform frame;
    NavigationFormationSettings settings;
    const RgnFormationSlot* slots{};
    std::size_t slotCount{};
    RgnFormationInfo* info{};
    RgnFormationAssignment* assignments{};
};
template <class Observation>
RgnNavigationStatus reconcileReservations(bool replan,
                                          RgnNavigationEngine* engine,
                                          RgnReservations* table,
                                          const Observation* observations,
                                          uint64_t count,
                                          const RgnReservationRecoverySettings* settings,
                                          RgnReservationRecoverySchedule* schedules,
                                          uint64_t scheduleCapacity,
                                          RgnTimedPoint* points,
                                          uint64_t pointCapacity,
                                          RgnReservationRecoveryInfo* info,
                                          const RgnVec3* destinations = nullptr,
                                          const FormationInput* formation = nullptr,
                                          const RgnActionPredictionCallback* predictors = nullptr,
                                          void* const* contexts = nullptr) {
    const auto configuration = recoverySettings(settings);
    if (!engine || !engine->value || !table || !table->value || !observations || !count
        || !configuration || count > configuration->maximumAgents
        || ((predictors == nullptr) != (contexts == nullptr)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid reservation recovery input");
    RgnReservationRecoveryBuffer buffer = RGN_RESERVATION_RECOVERY_BUFFER_INIT;
    buffer.schedules = schedules;
    buffer.schedule_capacity = scheduleCapacity;
    buffer.points = points;
    buffer.point_capacity = pointCapacity;
    buffer.info = info;
    const auto storage = recoveryBufferStatus(&buffer, count, configuration->maximumPoints);
    if (storage != RGN_NAVIGATION_SUCCESS)
        return storage;
    return protect([&]() -> RgnNavigationStatus {
        const auto& config = *configuration;
        auto group = recoveryObservations(observations, static_cast<std::size_t>(count));
        if (!group)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid recovery movement observation");
        if (predictors)
            for (std::size_t i = 0; i < count; ++i)
                (*group)[i].actionPrediction = actionPredictor(predictors[i], contexts[i]);
        const auto& converted = *group;
        std::vector<Vec3> goals;
        if (destinations) {
            goals.reserve(static_cast<std::size_t>(count));
            for (std::size_t i = 0; i < count; ++i)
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
        copyRecovery(result, buffer);
        return RGN_NAVIGATION_SUCCESS;
    });
}

} // namespace

namespace {
template <class Observation>
RgnNavigationStatus RGN_NATIVE_CALL
modelAdapter_recover_reservations(RgnNavigationEngine* engine,
                                  RgnReservations* table,
                                  const Observation* observations,
                                  uint64_t count,
                                  const RgnReservationRecoverySettings* settings,
                                  RgnReservationRecoverySchedule* schedules,
                                  uint64_t scheduleCapacity,
                                  RgnTimedPoint* points,
                                  uint64_t pointCapacity,
                                  RgnReservationRecoveryInfo* info) {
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
template <class Observation>
RgnNavigationStatus RGN_NATIVE_CALL
modelAdapter_replan_reservations(RgnNavigationEngine* engine,
                                 RgnReservations* table,
                                 const Observation* observations,
                                 uint64_t count,
                                 const RgnReservationRecoverySettings* settings,
                                 RgnReservationRecoverySchedule* schedules,
                                 uint64_t scheduleCapacity,
                                 RgnTimedPoint* points,
                                 uint64_t pointCapacity,
                                 RgnReservationRecoveryInfo* info) {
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
template <class Observation>
RgnNavigationStatus RGN_NATIVE_CALL
modelAdapter_navigate_reservations(RgnNavigationEngine* engine,
                                   RgnReservations* table,
                                   const Observation* observations,
                                   uint64_t count,
                                   const RgnVec3* destinations,
                                   const RgnReservationRecoverySettings* settings,
                                   RgnReservationRecoverySchedule* schedules,
                                   uint64_t scheduleCapacity,
                                   RgnTimedPoint* points,
                                   uint64_t pointCapacity,
                                   RgnReservationRecoveryInfo* info) {
    if (!destinations)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "group destinations are required");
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
template <class Observation>
RgnNavigationStatus RGN_NATIVE_CALL
modelAdapter_navigate_formation(RgnNavigationEngine* engine,
                                RgnReservations* table,
                                const Observation* observations,
                                uint64_t count,
                                const RgnPluginTransform* frame,
                                const RgnFormationSettings* formation,
                                const RgnFormationSlot* slots,
                                uint64_t slotCount,
                                const RgnReservationRecoverySettings* recovery,
                                RgnFormationInfo* placement,
                                RgnFormationAssignment* assignments,
                                uint64_t assignmentCapacity,
                                RgnReservationRecoverySchedule* schedules,
                                uint64_t scheduleCapacity,
                                RgnTimedPoint* points,
                                uint64_t pointCapacity,
                                RgnReservationRecoveryInfo* info,
                                const RgnActionPredictionCallback* predictors = nullptr,
                                void* const* contexts = nullptr) {
    if (!frame || !validFormationSettings(formation)
        || !validStructure(placement, sizeof(*placement)) || !validBuffer(slots, slotCount))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid formation navigation input");
    const auto config = formationSettings(*formation);
    if (!config || count > config->maximumAgents || slotCount > config->maximumSlots)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid formation navigation limits");
    if (!assignments || assignmentCapacity < count)
        return fail(RGN_NAVIGATION_BUDGET_EXCEEDED, "formation assignment output capacity");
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
                                 &input,
                                 predictors,
                                 contexts);
}
} // namespace
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_recover_reservations(RgnNavigationEngine* engine,
                                           RgnReservations* table,
                                           const RgnReservationRecoveryObservation* observations,
                                           uint64_t count,
                                           const RgnReservationRecoverySettings* settings,
                                           RgnReservationRecoverySchedule* schedules,
                                           uint64_t scheduleCapacity,
                                           RgnTimedPoint* points,
                                           uint64_t pointCapacity,
                                           RgnReservationRecoveryInfo* info) {
    return modelAdapter_recover_reservations(engine,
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

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_replan_reservations(RgnNavigationEngine* engine,
                                          RgnReservations* table,
                                          const RgnReservationRecoveryObservation* observations,
                                          uint64_t count,
                                          const RgnReservationRecoverySettings* settings,
                                          RgnReservationRecoverySchedule* schedules,
                                          uint64_t scheduleCapacity,
                                          RgnTimedPoint* points,
                                          uint64_t pointCapacity,
                                          RgnReservationRecoveryInfo* info) {
    return modelAdapter_replan_reservations(engine,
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

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_navigate_reservations(RgnNavigationEngine* engine,
                                            RgnReservations* table,
                                            const RgnReservationRecoveryObservation* observations,
                                            uint64_t count,
                                            const RgnVec3* destinations,
                                            const RgnReservationRecoverySettings* settings,
                                            RgnReservationRecoverySchedule* schedules,
                                            uint64_t scheduleCapacity,
                                            RgnTimedPoint* points,
                                            uint64_t pointCapacity,
                                            RgnReservationRecoveryInfo* info) {
    return modelAdapter_navigate_reservations(engine,
                                              table,
                                              observations,
                                              count,
                                              destinations,
                                              settings,
                                              schedules,
                                              scheduleCapacity,
                                              points,
                                              pointCapacity,
                                              info);
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_navigate_formation(RgnNavigationEngine* engine,
                                         RgnReservations* table,
                                         const RgnReservationRecoveryObservation* observations,
                                         uint64_t count,
                                         const RgnPluginTransform* frame,
                                         const RgnFormationSettings* formation,
                                         const RgnFormationSlot* slots,
                                         uint64_t slotCount,
                                         const RgnReservationRecoverySettings* recovery,
                                         RgnFormationInfo* placement,
                                         RgnFormationAssignment* assignments,
                                         uint64_t assignmentCapacity,
                                         RgnReservationRecoverySchedule* schedules,
                                         uint64_t scheduleCapacity,
                                         RgnTimedPoint* points,
                                         uint64_t pointCapacity,
                                         RgnReservationRecoveryInfo* info) {
    return modelAdapter_navigate_formation(engine,
                                           table,
                                           observations,
                                           count,
                                           frame,
                                           formation,
                                           slots,
                                           slotCount,
                                           recovery,
                                           placement,
                                           assignments,
                                           assignmentCapacity,
                                           schedules,
                                           scheduleCapacity,
                                           points,
                                           pointCapacity,
                                           info);
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_model_recover_reservations(RgnNavigationEngine* engine,
                                                 RgnReservations* table,
                                                 const RgnReservationModelObservation* observations,
                                                 uint64_t count,
                                                 const RgnReservationRecoverySettings* settings,
                                                 RgnReservationRecoverySchedule* schedules,
                                                 uint64_t scheduleCapacity,
                                                 RgnTimedPoint* points,
                                                 uint64_t pointCapacity,
                                                 RgnReservationRecoveryInfo* info) {
    return modelAdapter_recover_reservations(engine,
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

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_model_replan_reservations(RgnNavigationEngine* engine,
                                                RgnReservations* table,
                                                const RgnReservationModelObservation* observations,
                                                uint64_t count,
                                                const RgnReservationRecoverySettings* settings,
                                                RgnReservationRecoverySchedule* schedules,
                                                uint64_t scheduleCapacity,
                                                RgnTimedPoint* points,
                                                uint64_t pointCapacity,
                                                RgnReservationRecoveryInfo* info) {
    return modelAdapter_replan_reservations(engine,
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

RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_engine_model_navigate_reservations(
    RgnNavigationEngine* engine,
    RgnReservations* table,
    const RgnReservationModelObservation* observations,
    uint64_t count,
    const RgnVec3* destinations,
    const RgnReservationRecoverySettings* settings,
    RgnReservationRecoverySchedule* schedules,
    uint64_t scheduleCapacity,
    RgnTimedPoint* points,
    uint64_t pointCapacity,
    RgnReservationRecoveryInfo* info) {
    return modelAdapter_navigate_reservations(engine,
                                              table,
                                              observations,
                                              count,
                                              destinations,
                                              settings,
                                              schedules,
                                              scheduleCapacity,
                                              points,
                                              pointCapacity,
                                              info);
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_model_navigate_formation(RgnNavigationEngine* engine,
                                               RgnReservations* table,
                                               const RgnReservationModelObservation* observations,
                                               uint64_t count,
                                               const RgnPluginTransform* frame,
                                               const RgnFormationSettings* formation,
                                               const RgnFormationSlot* slots,
                                               uint64_t slotCount,
                                               const RgnReservationRecoverySettings* recovery,
                                               RgnFormationInfo* placement,
                                               RgnFormationAssignment* assignments,
                                               uint64_t assignmentCapacity,
                                               RgnReservationRecoverySchedule* schedules,
                                               uint64_t scheduleCapacity,
                                               RgnTimedPoint* points,
                                               uint64_t pointCapacity,
                                               RgnReservationRecoveryInfo* info) {
    return modelAdapter_navigate_formation(engine,
                                           table,
                                           observations,
                                           count,
                                           frame,
                                           formation,
                                           slots,
                                           slotCount,
                                           recovery,
                                           placement,
                                           assignments,
                                           assignmentCapacity,
                                           schedules,
                                           scheduleCapacity,
                                           points,
                                           pointCapacity,
                                           info);
}

namespace {
RgnNavigationStatus playbackReservations(bool replan,
                                         RgnNavigationEngine* engine,
                                         RgnReservations* table,
                                         const RgnReservationModelObservation* observations,
                                         uint64_t count,
                                         const RgnActionPredictionCallback* predictors,
                                         void* const* contexts,
                                         const RgnVec3* goals,
                                         const RgnReservationRecoverySettings* settings,
                                         RgnReservationRecoveryBuffer* output) {
    if (!validStructure(output, sizeof(RgnReservationRecoveryBuffer)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid playback recovery output");
    return reconcileReservations(replan,
                                 engine,
                                 table,
                                 observations,
                                 count,
                                 settings,
                                 output->schedules,
                                 output->schedule_capacity,
                                 output->points,
                                 output->point_capacity,
                                 output->info,
                                 goals,
                                 nullptr,
                                 predictors,
                                 contexts);
}
} // namespace
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_recover_playback(RgnNavigationEngine* engine,
                                       RgnReservations* table,
                                       const RgnReservationModelObservation* observations,
                                       uint64_t count,
                                       const RgnActionPredictionCallback* predictors,
                                       void* const* contexts,
                                       const RgnReservationRecoverySettings* settings,
                                       RgnReservationRecoveryBuffer* output) {
    return playbackReservations(
        false, engine, table, observations, count, predictors, contexts, nullptr, settings, output);
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_replan_playback(RgnNavigationEngine* engine,
                                      RgnReservations* table,
                                      const RgnReservationModelObservation* observations,
                                      uint64_t count,
                                      const RgnActionPredictionCallback* predictors,
                                      void* const* contexts,
                                      const RgnVec3* destinations,
                                      const RgnReservationRecoverySettings* settings,
                                      RgnReservationRecoveryBuffer* output) {
    return playbackReservations(true,
                                engine,
                                table,
                                observations,
                                count,
                                predictors,
                                contexts,
                                destinations,
                                settings,
                                output);
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_formation_playback(RgnNavigationEngine* engine,
                                         RgnReservations* table,
                                         const RgnReservationModelObservation* observations,
                                         uint64_t count,
                                         const RgnActionPredictionCallback* predictors,
                                         void* const* contexts,
                                         const RgnPluginTransform* frame,
                                         const RgnFormationSettings* formation,
                                         const RgnFormationSlot* slots,
                                         uint64_t slotCount,
                                         const RgnReservationRecoverySettings* recovery,
                                         RgnFormationInfo* placement,
                                         RgnFormationAssignment* assignments,
                                         uint64_t assignmentCapacity,
                                         RgnReservationRecoveryBuffer* output) {
    if (!validStructure(output, sizeof(RgnReservationRecoveryBuffer)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid playback formation output");
    return modelAdapter_navigate_formation(engine,
                                           table,
                                           observations,
                                           count,
                                           frame,
                                           formation,
                                           slots,
                                           slotCount,
                                           recovery,
                                           placement,
                                           assignments,
                                           assignmentCapacity,
                                           output->schedules,
                                           output->schedule_capacity,
                                           output->points,
                                           output->point_capacity,
                                           output->info,
                                           predictors,
                                           contexts);
}

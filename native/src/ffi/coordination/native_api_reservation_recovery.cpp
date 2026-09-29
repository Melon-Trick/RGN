#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/ffi/coordination/formations/native_api_formation_shared.h>
#include <beyond_the_stars/ffi/coordination/native_api_coordination_internal.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/coordination/native_api_reservation_shared.h>
#include <beyond_the_stars/ffi/engine/engine_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/framework/transport/copy_range.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/motion/actions/native_action_prediction.h>
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/coordination/navigation_formation.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>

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
template <class Observation>
BtsNavigationStatus reconcileReservations(bool replan,
                                          BtsNavigationEngine* engine,
                                          BtsReservations* table,
                                          const Observation* observations,
                                          uint64_t count,
                                          const BtsReservationRecoverySettings* settings,
                                          BtsReservationRecoverySchedule* schedules,
                                          uint64_t scheduleCapacity,
                                          BtsTimedPoint* points,
                                          uint64_t pointCapacity,
                                          BtsReservationRecoveryInfo* info,
                                          const BtsVec3* destinations = nullptr,
                                          const FormationInput* formation = nullptr,
                                          const BtsActionPredictionCallback* predictors = nullptr,
                                          void* const* contexts = nullptr) {
    const auto configuration = recoverySettings(settings);
    if (!engine || !engine->value || !table || !table->value || !observations || !count
        || !configuration || count > configuration->maximumAgents
        || ((predictors == nullptr) != (contexts == nullptr)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid reservation recovery input");
    BtsReservationRecoveryBuffer buffer = BTS_RESERVATION_RECOVERY_BUFFER_INIT;
    buffer.schedules = schedules;
    buffer.schedule_capacity = scheduleCapacity;
    buffer.points = points;
    buffer.point_capacity = pointCapacity;
    buffer.info = info;
    const auto storage = recoveryBufferStatus(&buffer, count, configuration->maximumPoints);
    if (storage != BTS_NAVIGATION_SUCCESS)
        return storage;
    return protect([&]() -> BtsNavigationStatus {
        const auto& config = *configuration;
        auto group = recoveryObservations(observations, static_cast<std::size_t>(count));
        if (!group)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid recovery movement observation");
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
        return BTS_NAVIGATION_SUCCESS;
    });
}

} // namespace

namespace {
template <class Observation>
BtsNavigationStatus BTS_NATIVE_CALL
modelAdapter_recover_reservations(BtsNavigationEngine* engine,
                                  BtsReservations* table,
                                  const Observation* observations,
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
template <class Observation>
BtsNavigationStatus BTS_NATIVE_CALL
modelAdapter_replan_reservations(BtsNavigationEngine* engine,
                                 BtsReservations* table,
                                 const Observation* observations,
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
template <class Observation>
BtsNavigationStatus BTS_NATIVE_CALL
modelAdapter_navigate_reservations(BtsNavigationEngine* engine,
                                   BtsReservations* table,
                                   const Observation* observations,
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
template <class Observation>
BtsNavigationStatus BTS_NATIVE_CALL
modelAdapter_navigate_formation(BtsNavigationEngine* engine,
                                BtsReservations* table,
                                const Observation* observations,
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
                                BtsReservationRecoveryInfo* info,
                                const BtsActionPredictionCallback* predictors = nullptr,
                                void* const* contexts = nullptr) {
    if (!frame || !validFormationSettings(formation)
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
                                 &input,
                                 predictors,
                                 contexts);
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

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_model_recover_reservations(BtsNavigationEngine* engine,
                                                 BtsReservations* table,
                                                 const BtsReservationModelObservation* observations,
                                                 uint64_t count,
                                                 const BtsReservationRecoverySettings* settings,
                                                 BtsReservationRecoverySchedule* schedules,
                                                 uint64_t scheduleCapacity,
                                                 BtsTimedPoint* points,
                                                 uint64_t pointCapacity,
                                                 BtsReservationRecoveryInfo* info) {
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

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_model_replan_reservations(BtsNavigationEngine* engine,
                                                BtsReservations* table,
                                                const BtsReservationModelObservation* observations,
                                                uint64_t count,
                                                const BtsReservationRecoverySettings* settings,
                                                BtsReservationRecoverySchedule* schedules,
                                                uint64_t scheduleCapacity,
                                                BtsTimedPoint* points,
                                                uint64_t pointCapacity,
                                                BtsReservationRecoveryInfo* info) {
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

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_model_navigate_reservations(
    BtsNavigationEngine* engine,
    BtsReservations* table,
    const BtsReservationModelObservation* observations,
    uint64_t count,
    const BtsVec3* destinations,
    const BtsReservationRecoverySettings* settings,
    BtsReservationRecoverySchedule* schedules,
    uint64_t scheduleCapacity,
    BtsTimedPoint* points,
    uint64_t pointCapacity,
    BtsReservationRecoveryInfo* info) {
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

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_model_navigate_formation(BtsNavigationEngine* engine,
                                               BtsReservations* table,
                                               const BtsReservationModelObservation* observations,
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
BtsNavigationStatus playbackReservations(bool replan,
                                         BtsNavigationEngine* engine,
                                         BtsReservations* table,
                                         const BtsReservationModelObservation* observations,
                                         uint64_t count,
                                         const BtsActionPredictionCallback* predictors,
                                         void* const* contexts,
                                         const BtsVec3* goals,
                                         const BtsReservationRecoverySettings* settings,
                                         BtsReservationRecoveryBuffer* output) {
    if (!validStructure(output, sizeof(BtsReservationRecoveryBuffer)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid playback recovery output");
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
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_recover_playback(BtsNavigationEngine* engine,
                                       BtsReservations* table,
                                       const BtsReservationModelObservation* observations,
                                       uint64_t count,
                                       const BtsActionPredictionCallback* predictors,
                                       void* const* contexts,
                                       const BtsReservationRecoverySettings* settings,
                                       BtsReservationRecoveryBuffer* output) {
    return playbackReservations(
        false, engine, table, observations, count, predictors, contexts, nullptr, settings, output);
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_replan_playback(BtsNavigationEngine* engine,
                                      BtsReservations* table,
                                      const BtsReservationModelObservation* observations,
                                      uint64_t count,
                                      const BtsActionPredictionCallback* predictors,
                                      void* const* contexts,
                                      const BtsVec3* destinations,
                                      const BtsReservationRecoverySettings* settings,
                                      BtsReservationRecoveryBuffer* output) {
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

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_formation_playback(BtsNavigationEngine* engine,
                                         BtsReservations* table,
                                         const BtsReservationModelObservation* observations,
                                         uint64_t count,
                                         const BtsActionPredictionCallback* predictors,
                                         void* const* contexts,
                                         const BtsPluginTransform* frame,
                                         const BtsFormationSettings* formation,
                                         const BtsFormationSlot* slots,
                                         uint64_t slotCount,
                                         const BtsReservationRecoverySettings* recovery,
                                         BtsFormationInfo* placement,
                                         BtsFormationAssignment* assignments,
                                         uint64_t assignmentCapacity,
                                         BtsReservationRecoveryBuffer* output) {
    if (!validStructure(output, sizeof(BtsReservationRecoveryBuffer)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid playback formation output");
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

#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/ffi/coordination/native_api_coordination_internal.h> // IWYU pragma: keep -- complete BtsReservations handle.
#include <beyond_the_stars/ffi/coordination/native_api_reservation_shared.h>
#include <beyond_the_stars/ffi/coordination/native_api_traffic_shared.h>
#include <beyond_the_stars/ffi/engine/engine_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/motion/actions/native_action_prediction.h>
#include <beyond_the_stars/native_api.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>

using namespace beyond_the_stars::ffi_detail;

namespace {
template <class Observation>
BtsNavigationStatus BTS_NATIVE_CALL
modelAdapter_reconsider_reservations(BtsNavigationEngine* engine,
                                     BtsReservations* table,
                                     const Observation* observations,
                                     std::uint64_t count,
                                     const BtsTrafficSettings* traffic,
                                     const BtsReservationRecoverySettings* recovery,
                                     BtsReservationRecoveryBuffer* current,
                                     BtsReservationRecoveryBuffer* candidate,
                                     BtsTrafficInfo* info,
                                     const BtsActionPredictionCallback* predictors = nullptr,
                                     void* const* contexts = nullptr) {
    const auto config = recoverySettings(recovery);
    const auto routing = trafficSettings(traffic);
    if (!engine || !engine->value || !table || !table->value || !observations || !count || !config
        || !routing || count > config->maximumAgents
        || ((predictors == nullptr) != (contexts == nullptr))
        || !validStructure(info, sizeof(BtsTrafficInfo)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid reserved traffic input");
    for (const auto* buffer : {current, candidate}) {
        const auto status = recoveryBufferStatus(buffer, count, config->maximumPoints);
        if (status != BTS_NAVIGATION_SUCCESS)
            return status;
    }
    return protect([&]() -> BtsNavigationStatus {
        auto group = recoveryObservations(observations, static_cast<std::size_t>(count));
        if (!group)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid reserved traffic observations");
        if (predictors)
            for (std::size_t i = 0; i < count; ++i)
                (*group)[i].actionPrediction = actionPredictor(predictors[i], contexts[i]);
        const auto result =
            engine->value->reconsiderReservations(*table->value, *group, *routing, *config);
        copyRecovery(result.current, *current);
        copyRecovery(result.candidate, *candidate);
        copyTraffic(result.traffic, *info);
        return BTS_NAVIGATION_SUCCESS;
    });
}
} // namespace
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_reconsider_reservations(BtsNavigationEngine* engine,
                                              BtsReservations* table,
                                              const BtsReservationRecoveryObservation* observations,
                                              std::uint64_t count,
                                              const BtsTrafficSettings* traffic,
                                              const BtsReservationRecoverySettings* recovery,
                                              BtsReservationRecoveryBuffer* current,
                                              BtsReservationRecoveryBuffer* candidate,
                                              BtsTrafficInfo* info) {
    return modelAdapter_reconsider_reservations(
        engine, table, observations, count, traffic, recovery, current, candidate, info);
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_model_reconsider_reservations(
    BtsNavigationEngine* engine,
    BtsReservations* table,
    const BtsReservationModelObservation* observations,
    std::uint64_t count,
    const BtsTrafficSettings* traffic,
    const BtsReservationRecoverySettings* recovery,
    BtsReservationRecoveryBuffer* current,
    BtsReservationRecoveryBuffer* candidate,
    BtsTrafficInfo* info) {
    return modelAdapter_reconsider_reservations(
        engine, table, observations, count, traffic, recovery, current, candidate, info);
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_traffic_playback(BtsNavigationEngine* engine,
                                       BtsReservations* table,
                                       const BtsReservationModelObservation* observations,
                                       uint64_t count,
                                       const BtsActionPredictionCallback* predictors,
                                       void* const* contexts,
                                       const BtsTrafficSettings* traffic,
                                       const BtsReservationRecoverySettings* recovery,
                                       BtsReservationRecoveryBuffer* current,
                                       BtsReservationRecoveryBuffer* candidate,
                                       BtsTrafficInfo* info) {
    return modelAdapter_reconsider_reservations(engine,
                                                table,
                                                observations,
                                                count,
                                                traffic,
                                                recovery,
                                                current,
                                                candidate,
                                                info,
                                                predictors,
                                                contexts);
}

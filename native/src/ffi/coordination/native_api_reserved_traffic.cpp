#include <rgn/engine/navigation_engine.h>
#include <rgn/ffi/coordination/native_api_coordination_internal.h> // IWYU pragma: keep -- complete RgnReservations handle.
#include <rgn/ffi/coordination/native_api_reservation_shared.h>
#include <rgn/ffi/coordination/native_api_traffic_shared.h>
#include <rgn/ffi/engine/engine_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/motion/actions/native_action_prediction.h>
#include <rgn/native_api.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>

using namespace rgn::ffi_detail;

namespace {
template <class Observation>
RgnNavigationStatus RGN_NATIVE_CALL
modelAdapter_reconsider_reservations(RgnNavigationEngine* engine,
                                     RgnReservations* table,
                                     const Observation* observations,
                                     std::uint64_t count,
                                     const RgnTrafficSettings* traffic,
                                     const RgnReservationRecoverySettings* recovery,
                                     RgnReservationRecoveryBuffer* current,
                                     RgnReservationRecoveryBuffer* candidate,
                                     RgnTrafficInfo* info,
                                     const RgnActionPredictionCallback* predictors = nullptr,
                                     void* const* contexts = nullptr) {
    const auto config = recoverySettings(recovery);
    const auto routing = trafficSettings(traffic);
    if (!engine || !engine->value || !table || !table->value || !observations || !count || !config
        || !routing || count > config->maximumAgents
        || ((predictors == nullptr) != (contexts == nullptr))
        || !validStructure(info, sizeof(RgnTrafficInfo)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid reserved traffic input");
    for (const auto* buffer : {current, candidate}) {
        const auto status = recoveryBufferStatus(buffer, count, config->maximumPoints);
        if (status != RGN_NAVIGATION_SUCCESS)
            return status;
    }
    return protect([&]() -> RgnNavigationStatus {
        auto group = recoveryObservations(observations, static_cast<std::size_t>(count));
        if (!group)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid reserved traffic observations");
        if (predictors)
            for (std::size_t i = 0; i < count; ++i)
                (*group)[i].actionPrediction = actionPredictor(predictors[i], contexts[i]);
        const auto result =
            engine->value->reconsiderReservations(*table->value, *group, *routing, *config);
        copyRecovery(result.current, *current);
        copyRecovery(result.candidate, *candidate);
        copyTraffic(result.traffic, *info);
        return RGN_NAVIGATION_SUCCESS;
    });
}
} // namespace
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_reconsider_reservations(RgnNavigationEngine* engine,
                                              RgnReservations* table,
                                              const RgnReservationRecoveryObservation* observations,
                                              std::uint64_t count,
                                              const RgnTrafficSettings* traffic,
                                              const RgnReservationRecoverySettings* recovery,
                                              RgnReservationRecoveryBuffer* current,
                                              RgnReservationRecoveryBuffer* candidate,
                                              RgnTrafficInfo* info) {
    return modelAdapter_reconsider_reservations(
        engine, table, observations, count, traffic, recovery, current, candidate, info);
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_engine_model_reconsider_reservations(
    RgnNavigationEngine* engine,
    RgnReservations* table,
    const RgnReservationModelObservation* observations,
    std::uint64_t count,
    const RgnTrafficSettings* traffic,
    const RgnReservationRecoverySettings* recovery,
    RgnReservationRecoveryBuffer* current,
    RgnReservationRecoveryBuffer* candidate,
    RgnTrafficInfo* info) {
    return modelAdapter_reconsider_reservations(
        engine, table, observations, count, traffic, recovery, current, candidate, info);
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_traffic_playback(RgnNavigationEngine* engine,
                                       RgnReservations* table,
                                       const RgnReservationModelObservation* observations,
                                       uint64_t count,
                                       const RgnActionPredictionCallback* predictors,
                                       void* const* contexts,
                                       const RgnTrafficSettings* traffic,
                                       const RgnReservationRecoverySettings* recovery,
                                       RgnReservationRecoveryBuffer* current,
                                       RgnReservationRecoveryBuffer* candidate,
                                       RgnTrafficInfo* info) {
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

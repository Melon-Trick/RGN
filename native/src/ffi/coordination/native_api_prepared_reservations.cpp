#include <rgn/ffi/coordination/native_api_coordination_internal.h> // IWYU pragma: keep
#include <rgn/ffi/coordination/native_api_prepared_shared.h>
#include <rgn/ffi/coordination/native_api_reservation_shared.h>
#include <rgn/ffi/coordination/native_api_traffic_shared.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/queries/policy_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/motion/control/navigation_reservation_recovery.h>
#include <rgn/motion/control/navigation_reserved_traffic.h>
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/world/geometry/trajectory_constraint.h>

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
RgnNavigationStatus RGN_NATIVE_CALL
rgn_reservations_publish_prepared(RgnReservations* table,
                                  const RgnPreparedReservation* agents,
                                  uint64_t count,
                                  const RgnReservationRecoverySettings* settings,
                                  RgnReservationRecoveryBuffer* output) {
    return withPreparedReservations(
        table, agents, count, settings, output, [](auto& reservations, auto group, const auto& config) {
            return publishMotionReservations(reservations, std::move(group), config);
        });
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_reservations_compare_prepared(const RgnReservations* table,
                                  const RgnPreparedTrafficAgent* agents,
                                  uint64_t count,
                                  const RgnNavigationQueryPolicy* traffic,
                                  const RgnTrafficSettings* settings,
                                  const RgnReservationRecoverySettings* recovery,
                                  RgnReservationRecoveryBuffer* current,
                                  RgnReservationRecoveryBuffer* candidate,
                                  RgnTrafficInfo* info) {
    const auto config = recoverySettings(recovery);
    const auto routing = trafficSettings(settings);
    if (!table || !table->value || !traffic || !traffic->value || !agents || !count || !config
        || !routing || count > config->maximumAgents || !validStructure(info, sizeof(*info)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid prepared traffic group");
    for (auto* buffer : {current, candidate}) {
        const auto status = recoveryBufferStatus(buffer, count, config->maximumPoints);
        if (status != RGN_NAVIGATION_SUCCESS)
            return status;
    }
    return protect([&]() -> RgnNavigationStatus {
        std::vector<NavigationPreparedTrafficAgent> group(static_cast<std::size_t>(count));
        std::size_t currentPoints{}, candidatePoints{};
        for (std::size_t i = 0; i < count; ++i) {
            const auto& source = agents[i];
            auto& target = group[i];
            if (!source.current || !source.candidate || !source.current_stamps
                || !source.candidate_stamps || source.reserved || source.current->point_count < 2
                || source.candidate->point_count < 2
                || source.current_stamp_count != source.current->point_count - 1
                || source.candidate_stamp_count != source.candidate->point_count - 1)
                return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid prepared traffic provenance");
            auto status = decodePreparedReservation(
                *table, *source.current, *config, currentPoints, target.current);
            if (status != RGN_NAVIGATION_SUCCESS)
                return status;
            status = decodePreparedReservation(
                *table, *source.candidate, *config, candidatePoints, target.candidate);
            if (status != RGN_NAVIGATION_SUCCESS)
                return status;
            const auto stamps = [](const RgnTrajectoryConstraintStamp* input, uint64_t size) {
                std::vector<TrajectoryConstraintStamp> output;
                output.reserve(static_cast<std::size_t>(size));
                for (std::size_t j = 0; j < size; ++j)
                    output.push_back({NavDomain::fromValue(input[j].domain),
                                      input[j].source,
                                      input[j].revision});
                return output;
            };
            target.currentStamps = stamps(source.current_stamps, source.current_stamp_count);
            target.candidateStamps = stamps(source.candidate_stamps, source.candidate_stamp_count);
            target.maximumSpeed = source.maximum_speed;
            target.currentDestination = convert(source.current_destination);
            target.candidateDestination = convert(source.candidate_destination);
        }
        const auto result = comparePreparedReservedTraffic(
            *table->value, group, *traffic->value, *routing, *config);
        copyRecovery(result.current, *current);
        copyRecovery(result.candidate, *candidate);
        copyTraffic(result.traffic, *info);
        return RGN_NAVIGATION_SUCCESS;
    });
}

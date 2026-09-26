#include <beyond_the_stars/ffi/native_api_coordination_internal.h> // IWYU pragma: keep
#include <beyond_the_stars/ffi/native_api_internal.h>
#include <beyond_the_stars/ffi/native_api_prepared_shared.h>
#include <beyond_the_stars/ffi/native_api_reservation_shared.h>
#include <beyond_the_stars/ffi/native_api_traffic_shared.h>
#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>
#include <beyond_the_stars/motion/control/navigation_reserved_traffic.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <utility>
#include <vector>
using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;
BtsNavigationStatus BTS_NATIVE_CALL
bts_reservations_publish_prepared(BtsReservations* table,
                                  const BtsPreparedReservation* agents,
                                  uint64_t count,
                                  const BtsReservationRecoverySettings* settings,
                                  BtsReservationRecoveryBuffer* output) {
    const auto config = recoverySettings(settings);
    if (!table || !table->value || !agents || !count || !config || count > config->maximumAgents)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid prepared group");
    const auto storage = recoveryBufferStatus(output, count, config->maximumPoints);
    if (storage != BTS_NAVIGATION_SUCCESS)
        return storage;
    return protect([&]() -> BtsNavigationStatus {
        std::vector<NavigationPreparedReservation> group(static_cast<std::size_t>(count));
        std::size_t total{};
        for (std::size_t i = 0; i < count; ++i) {
            const auto status =
                decodePreparedReservation(*table, agents[i], *config, total, group[i]);
            if (status != BTS_NAVIGATION_SUCCESS)
                return status;
        }
        const auto result = publishMotionReservations(*table->value, std::move(group), *config);
        copyRecovery(result, *output);
        return BTS_NAVIGATION_SUCCESS;
    });
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_reservations_compare_prepared(const BtsReservations* table,
                                  const BtsPreparedTrafficAgent* agents,
                                  uint64_t count,
                                  const BtsNavigationQueryPolicy* traffic,
                                  const BtsTrafficSettings* settings,
                                  const BtsReservationRecoverySettings* recovery,
                                  BtsReservationRecoveryBuffer* current,
                                  BtsReservationRecoveryBuffer* candidate,
                                  BtsTrafficInfo* info) {
    const auto config = recoverySettings(recovery);
    const auto routing = trafficSettings(settings);
    if (!table || !table->value || !traffic || !traffic->value || !agents || !count || !config
        || !routing || count > config->maximumAgents || !validStructure(info, sizeof(*info)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid prepared traffic group");
    for (auto* buffer : {current, candidate}) {
        const auto status = recoveryBufferStatus(buffer, count, config->maximumPoints);
        if (status != BTS_NAVIGATION_SUCCESS)
            return status;
    }
    return protect([&]() -> BtsNavigationStatus {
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
                return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid prepared traffic provenance");
            auto status = decodePreparedReservation(
                *table, *source.current, *config, currentPoints, target.current);
            if (status != BTS_NAVIGATION_SUCCESS)
                return status;
            status = decodePreparedReservation(
                *table, *source.candidate, *config, candidatePoints, target.candidate);
            if (status != BTS_NAVIGATION_SUCCESS)
                return status;
            const auto stamps = [](const BtsTrajectoryConstraintStamp* input, uint64_t size) {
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
        return BTS_NAVIGATION_SUCCESS;
    });
}

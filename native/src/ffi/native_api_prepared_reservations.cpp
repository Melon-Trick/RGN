#include <beyond_the_stars/ffi/native_api_coordination_internal.h> // IWYU pragma: keep
#include <beyond_the_stars/ffi/native_api_driven_shared.h>
#include <beyond_the_stars/ffi/native_api_internal.h>
#include <beyond_the_stars/ffi/native_api_reservation_shared.h>
#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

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
        std::vector<NavigationPreparedReservation> group;
        group.reserve(static_cast<std::size_t>(count));
        std::size_t total{};
        for (std::size_t i = 0; i < count; ++i) {
            const auto& source = agents[i];
            if (!source.schedule || !source.points || source.point_count < 2
                || !validStructure(source.observed, movementStateSize)
                || !validStructure(&source.schedule->terminal, movementStateSize)
                || source.can_wait > 1 || source.reserved != 0 || source.schedule->point_offset != 0
                || source.point_count != source.schedule->point_count)
                return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid prepared forecast");
            if (source.point_count > config->maximumPoints - total
                || source.schedule->steps > config->maximumSteps)
                return fail(BTS_NAVIGATION_BUDGET_EXCEEDED, "prepared forecast budget");
            NavigationPreparedReservation prepared;
            prepared.execution = reservationExecution(*table, source.body);
            prepared.observed = convertMovementState(*source.observed);
            prepared.canWait = source.can_wait != 0;
            prepared.schedule.status = PathStatus::success;
            prepared.schedule.terminal = convertMovementState(source.schedule->terminal);
            prepared.schedule.steps = static_cast<std::size_t>(source.schedule->steps);
            prepared.schedule.points.reserve(static_cast<std::size_t>(source.point_count));
            for (std::size_t j = 0; j < source.point_count; ++j) {
                if (source.points[j].reserved != 0)
                    return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid timed point padding");
                prepared.schedule.points.push_back(
                    {convert(source.points[j].position), source.points[j].seconds});
            }
            total += prepared.schedule.points.size();
            group.push_back(std::move(prepared));
        }
        const auto result = publishMotionReservations(*table->value, std::move(group), *config);
        copyRecovery(result, *output);
        return BTS_NAVIGATION_SUCCESS;
    });
}

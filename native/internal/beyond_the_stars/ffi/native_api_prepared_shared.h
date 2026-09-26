#pragma once
#include <beyond_the_stars/ffi/native_api_reservation_shared.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
namespace beyond_the_stars::ffi_detail {
inline BtsNavigationStatus
decodePreparedReservation(const BtsReservations& table,
                          const BtsPreparedReservation& source,
                          const NavigationReservationRecoverySettings& config,
                          std::size_t& total,
                          NavigationPreparedReservation& prepared) {
    if (!source.schedule || !source.points || source.point_count < 2
        || !validStructure(source.observed, movementStateSize)
        || !validStructure(&source.schedule->terminal, movementStateSize) || source.can_wait > 1
        || source.reserved != 0 || source.schedule->point_offset != 0
        || source.point_count != source.schedule->point_count)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid prepared forecast");
    if (source.point_count > config.maximumPoints - total
        || source.schedule->steps > config.maximumSteps)
        return fail(BTS_NAVIGATION_BUDGET_EXCEEDED, "prepared forecast budget");
    prepared = {};
    prepared.execution = reservationExecution(table, source.body);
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
    return BTS_NAVIGATION_SUCCESS;
}
} // namespace beyond_the_stars::ffi_detail

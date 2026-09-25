#include <beyond_the_stars/motion/actions/navigation_action_trajectory.h>
#include <beyond_the_stars/motion/actions/navigation_reserved_action.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_reservation_execution.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>

#include <cmath>

namespace beyond_the_stars {
NavigationReservedAction executeReservedAction(const NavigationActionTrajectory& trajectory,
                                               float elapsedSeconds,
                                               const NavigationReservationExecution& execution,
                                               const MovementState& observed,
                                               float deltaTime) {
    NavigationReservedAction result;
    if (!execution.valid() || !observed.valid() || !std::isfinite(deltaTime) || deltaTime <= 0
        || !std::isfinite(elapsedSeconds) || elapsedSeconds < 0
        || elapsedSeconds >= trajectory.duration())
        return result;
    const double seconds = execution.table->info().seconds;
    const double end = seconds + static_cast<double>(deltaTime);
    if (!std::isfinite(end) || end <= seconds)
        return result;
    // Reject a stale/missing owner before sampling host code.
    const auto owner = execution.table->sample(execution.revision, execution.identity, seconds);
    result.reservation = NavigationReservationConflict{owner.status};
    if (owner.status != ReservationStatus::success)
        return result;
    const auto next = advanceActionTrajectory(trajectory, elapsedSeconds, deltaTime);
    if (!next) {
        result.reservation = NavigationReservationConflict{ReservationStatus::invalidRequest};
        return result;
    }
    result.reservation =
        execution.table->checkStep(execution.revision,
                                   execution.identity,
                                   execution.radius,
                                   {observed.position + execution.centerOffset, seconds},
                                   {next->state.position + execution.centerOffset, end});
    if (result.reservation.status == ReservationStatus::success)
        result.step = next;
    return result;
}
} // namespace beyond_the_stars

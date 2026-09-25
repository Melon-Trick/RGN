package fr.vriege.beyondthestar.navigation.coordination;

import fr.vriege.beyondthestar.navigation.movement.MovementState;
import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
import java.util.Objects;

/** Complete pure forecast for atomic admission. Occupancy certification does not certify terrain or physics.
 * @param execution owner and enclosing sphere
 * @param observed current body observation
 * @param schedule successful forecast including terminal dwell
 * @param canWait host permission to defer departure; native code also requires rest
 */
public record PreparedReservation(
        ReservationExecution execution, MovementState observed, MotionSchedule schedule, boolean canWait) {
    /** Validates payloads; native code checks timing, budgets and terminal rest before admission. */
    public PreparedReservation {
        Objects.requireNonNull(execution, "execution");
        Objects.requireNonNull(observed, "observed");
        Objects.requireNonNull(schedule, "schedule");
        if (schedule.status() != PathResultStatus.SUCCESS || schedule.terminal() == null)
            throw new IllegalArgumentException("a complete successful forecast is required");
    }
    /** Defines a forecast without permitting a departure wait.
     * @param execution reservation owner
     * @param observed current observation
     * @param schedule complete forecast
     * @return immutable forecast */
    public static PreparedReservation of(
            ReservationExecution execution, MovementState observed, MotionSchedule schedule) {
        return new PreparedReservation(execution, observed, schedule, false);
    }
    /** Selects whether the host can hold the observed pose before execution.
     * @param value permission; false for actions that cannot pause
     * @return configured copy */
    public PreparedReservation waiting(boolean value) {
        return new PreparedReservation(execution, observed, schedule, value);
    }
}

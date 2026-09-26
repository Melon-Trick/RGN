package fr.vriege.beyondthestar.navigation.coordination;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryConstraintStamp;
import java.util.List;
import java.util.Objects;

/** Two host-certified schedules from identical observations and body bindings.
 * The native comparator checks occupancy, not the host's terrain or action physics.
 * @param current current forecast
 * @param candidate alternative forecast, with the same destination
 * @param currentStamps one provenance per current edge, including final hold
 * @param candidateStamps one provenance per candidate edge, including final hold
 * @param maximumSpeed converts traffic distance costs to seconds
 * @param currentDestination requested goal, independently of final arrival tolerance
 * @param candidateDestination alternative requested goal, must equal the current goal
 */
public record PreparedTrafficAgent(
        PreparedReservation current,
        PreparedReservation candidate,
        List<TrajectoryConstraintStamp> currentStamps,
        List<TrajectoryConstraintStamp> candidateStamps,
        float maximumSpeed,
        Vec3 currentDestination,
        Vec3 candidateDestination) {
    /** Copies immutable edge metadata and validates payload sizes. Native code checks admission. */
    public PreparedTrafficAgent {
        Objects.requireNonNull(currentDestination);
        Objects.requireNonNull(candidateDestination);
        Objects.requireNonNull(current);
        Objects.requireNonNull(candidate);
        currentStamps = List.copyOf(currentStamps);
        candidateStamps = List.copyOf(candidateStamps);
        if (currentStamps.size() != current.schedule().points().size() - 1
                || candidateStamps.size() != candidate.schedule().points().size() - 1
                || !Float.isFinite(maximumSpeed)
                || maximumSpeed <= 0)
            throw new IllegalArgumentException("invalid prepared traffic provenance or speed");
    }
}

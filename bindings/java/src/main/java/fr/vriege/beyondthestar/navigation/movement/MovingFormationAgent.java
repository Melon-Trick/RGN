package fr.vriege.beyondthestar.navigation.movement;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.AgentProfile;
import fr.vriege.beyondthestar.navigation.trajectory.RetainedTrajectoryConstraint;
import java.util.Objects;

/** Individually certified group member. Retained terrain must outlive the synchronous call.
 *
 * @param id reservation identity and stable slot order
 *
 * @param profile individual domain permissions and physical limits
 *
 * @param observed initial observation at rest
 *
 * @param terrain individual retained domain/body oracle
 *
 * @param clearanceRadius extra radius expected by the oracle (Ground may already be inset)
 *
 * @param reservationRadius conservative occupied sphere including tracking margin
 * @param reservationOffset fixed world-space sphere displacement from the navigation anchor */
public record MovingFormationAgent(
        long id,
        AgentProfile profile,
        MovementState observed,
        RetainedTrajectoryConstraint terrain,
        float clearanceRadius,
        float reservationRadius,
        Vec3 reservationOffset) {
    /** Preserves zero-offset member construction.
     * @param id identity
     * @param profile capabilities
     * @param observed initial state
     * @param terrain support
     * @param clearanceRadius support radius
     * @param reservationRadius occupied radius */
    public MovingFormationAgent(
            long id,
            AgentProfile profile,
            MovementState observed,
            RetainedTrajectoryConstraint terrain,
            float clearanceRadius,
            float reservationRadius) {
        this(id, profile, observed, terrain, clearanceRadius, reservationRadius, Vec3.ZERO);
    }

    /** Validates the transport fields; native execution checks effective capabilities. */
    public MovingFormationAgent {
        Objects.requireNonNull(profile);
        Objects.requireNonNull(observed);
        Objects.requireNonNull(terrain);
        Objects.requireNonNull(reservationOffset);
        if (id == 0
                || !Float.isFinite(clearanceRadius)
                || clearanceRadius < 0
                || !Float.isFinite(reservationRadius)
                || reservationRadius < 0) throw new IllegalArgumentException("invalid moving formation member");
    }
}

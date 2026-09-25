package fr.vriege.beyondthestar.navigation.coordination;

import fr.vriege.beyondthestar.geometry.Vec3;
import java.util.Objects;

/** Shared reservation binding; advance the table clock before each simulation frame.
 * Controller and action-trajectory executors check their full linear tick against this binding.
 * It does not retime routes, compose action phases, or physically stop a body after rejection.
 * @param table retained native reservation table
 * @param revision authoritative world generation
 * @param identity reservation owner
 * @param radius conservative enclosing body sphere radius
 * @param centerOffset fixed world offset from navigation anchor to sphere centre
 */
public record ReservationExecution(Reservations table, long revision, long identity, float radius, Vec3 centerOffset) {
    /** Validates this immutable binding. */
    public ReservationExecution {
        Objects.requireNonNull(table);
        Objects.requireNonNull(centerOffset);
        if (revision == 0 || identity == 0 || !Float.isFinite(radius) || radius < 0)
            throw new IllegalArgumentException("invalid reservation execution binding");
    }
    /** Selects an existing reservation, initially with a point body.
     * @param table reservation source
     * @param revision world generation
     * @param identity owner
     * @return immutable configuration
     */
    public static ReservationExecution of(Reservations table, long revision, long identity) {
        return new ReservationExecution(table, revision, identity, 0, new Vec3(0, 0, 0));
    }
    /** Defines the host's enclosing sphere; must contain the agent body.
     * @param value sphere radius
     * @param offset fixed world offset from navigation anchor
     * @return configured copy
     */
    public ReservationExecution body(float value, Vec3 offset) {
        return new ReservationExecution(table, revision, identity, value, offset);
    }
}

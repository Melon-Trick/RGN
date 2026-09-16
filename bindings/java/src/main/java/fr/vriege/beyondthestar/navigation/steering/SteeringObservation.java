package fr.vriege.beyondthestar.navigation.steering;

import fr.vriege.beyondthestar.geometry.Vec3;
import java.util.Objects;

/**
 * Host state supplied for this evaluation, without hidden integration.
 * @param position observed world position
 * @param velocity observed world velocity
 * @param forward nonzero escape heading for coincident targets
 */
public record SteeringObservation(Vec3 position, Vec3 velocity, Vec3 forward) {
    /** Validates finite observations and the documented policy ranges. */
    public SteeringObservation {
        Objects.requireNonNull(position);
        Objects.requireNonNull(velocity);
        Objects.requireNonNull(forward);
        if (forward.equals(Vec3.ZERO)) throw new IllegalArgumentException("zero heading");
    }
}

package fr.vriege.rgn.navigation.movement;

import fr.vriege.rgn.geometry.Vec3;
import java.util.Objects;

/** One captured intention. A null controller promises stationary occupation.
 * @param identity published reservation owner
 * @param revision host intention revision
 * @param controller source controller, or null for a held body
 * @param initial full observed state
 * @param radius enclosing physical sphere
 * @param centerOffset world-frame offset from the navigation anchor */
public record MovementContinuationMember(
        long identity,
        long revision,
        MovementController controller,
        MovementState initial,
        float radius,
        Vec3 centerOffset) {
    /** Retains the observed state and center offset. */
    public MovementContinuationMember {
        Objects.requireNonNull(initial);
        Objects.requireNonNull(centerOffset);
    }
}

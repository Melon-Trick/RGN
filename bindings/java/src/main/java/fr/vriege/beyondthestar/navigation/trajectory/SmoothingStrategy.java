package fr.vriege.beyondthestar.navigation.trajectory;

import fr.vriege.beyondthestar.geometry.Vec3;
import java.util.List;

/** Host knot optimizer. Native fitting retains source topology and certifies the proposed curve.
 * Implementations must support concurrent calls and must not mutate the navigation world.
 */
@FunctionalInterface
public interface SmoothingStrategy {
    /** Proposes a new position for each source knot, preserving count and exact endpoints.
     * @param context immutable source and geometric preferences
     * @return finite positions, within maximumKnotOffset of their corresponding source knots
     */
    List<Vec3> propose(SmoothingContext context);
}

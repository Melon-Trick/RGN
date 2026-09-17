package fr.vriege.beyondthestar.navigation.trajectory;

import fr.vriege.beyondthestar.geometry.Vec3;
import java.util.List;
import java.util.Objects;

/** Spatial proposal context, copied from one borrowed native invocation.
 * @param source original fitting knots in constraint coordinates
 * @param stamp constraint identity
 * @param agentRadius certified body clearance
 * @param settings preferences without the host callback
 */
public record SmoothingContext(
        List<Vec3> source, TrajectoryConstraintStamp stamp, float agentRadius, SmoothingConfig settings) {
    /** Owns the source points and validates context references. */
    public SmoothingContext {
        source = List.copyOf(source);
        Objects.requireNonNull(stamp, "stamp");
        Objects.requireNonNull(settings, "settings");
    }
}

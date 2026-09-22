package fr.vriege.beyondthestar.navigation.coordination;

import fr.vriege.beyondthestar.geometry.Vec3;
import java.util.Objects;

/** Linear space-time waypoint; equal consecutive positions reserve a wait.
 * @param position sphere center in the common fixed world frame
 * @param seconds absolute simulation time */
public record TimedPoint(Vec3 position, double seconds) {
    /** Validates and retains the supplied record components. */
    public TimedPoint {
        Objects.requireNonNull(position);
        if (!Double.isFinite(seconds) || seconds < 0) throw new IllegalArgumentException("invalid time");
    }
}

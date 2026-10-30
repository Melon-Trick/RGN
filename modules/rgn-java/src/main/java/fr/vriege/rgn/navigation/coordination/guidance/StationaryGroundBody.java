package fr.vriege.rgn.navigation.coordination.guidance;

import fr.vriege.rgn.geometry.Vec3;
import java.util.Objects;

/** Immutable conservative physical observation. Nonzero motion is refused natively.
 * @param position anchor position
 * @param velocity observed velocity, never assumed zero for an unknown body
 * @param acceleration observed acceleration
 * @param centerOffset physical center relative to the anchor
 * @param radius nonnegative sphere enclosing every body orientation */
public record StationaryGroundBody(Vec3 position, Vec3 velocity, Vec3 acceleration, Vec3 centerOffset, float radius) {
    /** Requires complete observations; geometric validity is checked by native code. */
    public StationaryGroundBody {
        Objects.requireNonNull(position);
        Objects.requireNonNull(velocity);
        Objects.requireNonNull(acceleration);
        Objects.requireNonNull(centerOffset);
    }
}

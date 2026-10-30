package fr.vriege.rgn.navigation.coordination.arrival;

import fr.vriege.rgn.geometry.Vec3;
import java.util.Objects;

/** Proposed execution region; the original public region must be retained by its owner.
 * @param position proposed region center
 * @param tolerance execution region radius
 */
public record ArrivalSubset(Vec3 position, float tolerance) {
    /** Stores the immutable value; numeric admissibility remains native.
     * @param position proposed region center
     * @param tolerance execution region radius
     */
    public ArrivalSubset {
        Objects.requireNonNull(position);
    }
}

package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.geometry.Vec3;
import java.util.Objects;

/** Candidate connected to the query origin by a complete native route.
 * @param position sampled destination
 * @param pathLength actual route length, not straight-line distance */
public record ReachablePoint(Vec3 position, float pathLength) {
    /** Validates the destination value.
     * @param position sampled destination
     * @param pathLength actual route length */
    public ReachablePoint {
        Objects.requireNonNull(position, "position");
    }
}

package fr.vriege.beyondthestar.navigation.trajectory;
/** Soft decisions independent of permissions and collision clearance.
 * @param extraClearance additional desired room beyond the body radius
 * @param clearanceWeight penalty for narrow passages
 * @param slopeWeight cost per vertical world unit
 * @param actionWeight additional cost per explicit traversal action
 */
public record RoutePreferences(float extraClearance, float clearanceWeight, float slopeWeight, float actionWeight) {
    /** Validates finite nonnegative preferences. */
    public RoutePreferences {
        if (!Float.isFinite(extraClearance)
                || extraClearance < 0
                || !Float.isFinite(clearanceWeight)
                || clearanceWeight < 0
                || !Float.isFinite(slopeWeight)
                || slopeWeight < 0
                || !Float.isFinite(actionWeight)
                || actionWeight < 0) throw new IllegalArgumentException("invalid route preferences");
    }
    /** Returns the shared default policy.
     * @return neutral distance-based preferences */
    public static RoutePreferences defaults() {
        return new RoutePreferences(0, 0, 0, 0);
    }
}

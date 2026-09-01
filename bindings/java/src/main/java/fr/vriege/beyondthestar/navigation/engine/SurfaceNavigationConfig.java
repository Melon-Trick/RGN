package fr.vriege.beyondthestar.navigation.engine;

/**
 * Surface welding, orientation and defensive build budgets.
 *
 * @param maximumProjectionDistance maximum endpoint projection distance
 * @param edgeWeldTolerance maximum distance for welding coincident vertices
 * @param maximumNormalAngleDegrees maximum traversable normal change in degrees
 * @param normalChangeCost additional cost applied to orientation changes
 * @param maximumTriangles hard input triangle budget
 * @param maximumEdges hard generated edge budget
 */
public record SurfaceNavigationConfig(
        float maximumProjectionDistance,
        float edgeWeldTolerance,
        float maximumNormalAngleDegrees,
        float normalChangeCost,
        long maximumTriangles,
        long maximumEdges) {
    /** Validates finite values and positive defensive budgets. */
    public SurfaceNavigationConfig {
        if (!Float.isFinite(maximumProjectionDistance)
                || !Float.isFinite(edgeWeldTolerance)
                || !Float.isFinite(maximumNormalAngleDegrees)
                || !Float.isFinite(normalChangeCost)
                || maximumProjectionDistance < 0.0F
                || edgeWeldTolerance < 0.0F
                || maximumNormalAngleDegrees < 0.0F
                || maximumNormalAngleDegrees > 180.0F
                || normalChangeCost < 0.0F
                || maximumTriangles <= 0
                || maximumEdges <= 0) {
            throw new IllegalArgumentException("invalid surface navigation settings");
        }
    }

    /**
     * Returns balanced general-purpose surface defaults.
     *
     * @return immutable default configuration
     */
    public static SurfaceNavigationConfig defaults() {
        return new SurfaceNavigationConfig(1.0F, 1.0e-4F, 100.0F, 0.25F, 100_000, 500_000);
    }
}

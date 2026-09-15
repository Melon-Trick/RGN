package fr.vriege.beyondthestar.navigation.engine;

import java.util.Objects;

/** Callback-local configuration. The owning API validates and publishes after the callback returns. */
public final class NavigationSurfaceSetup {
    private float maximumProjectionDistance;
    private float edgeWeldTolerance;
    private float maximumNormalAngleDegrees;
    private float normalChangeCost;
    private long maximumTriangles;
    private long maximumEdges;

    NavigationSurfaceSetup() {
        settings(SurfaceNavigationConfig.defaults());
    }

    /** Starts from a complete existing policy; subsequent setters override only selected fields.
     * @param value existing validated policy
     * @return this configuration
     */
    public NavigationSurfaceSetup settings(SurfaceNavigationConfig value) {
        Objects.requireNonNull(value, "value");
        maximumProjectionDistance = value.maximumProjectionDistance();
        edgeWeldTolerance = value.edgeWeldTolerance();
        maximumNormalAngleDegrees = value.maximumNormalAngleDegrees();
        normalChangeCost = value.normalChangeCost();
        maximumTriangles = value.maximumTriangles();
        maximumEdges = value.maximumEdges();
        return this;
    }

    /** Sets maximumProjectionDistance; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationSurfaceSetup maximumProjectionDistance(float value) {
        maximumProjectionDistance = value;
        return this;
    }

    /** Sets edgeWeldTolerance; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationSurfaceSetup edgeWeldTolerance(float value) {
        edgeWeldTolerance = value;
        return this;
    }

    /** Sets maximumNormalAngleDegrees; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationSurfaceSetup maximumNormalAngleDegrees(float value) {
        maximumNormalAngleDegrees = value;
        return this;
    }

    /** Sets normalChangeCost; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationSurfaceSetup normalChangeCost(float value) {
        normalChangeCost = value;
        return this;
    }

    /** Sets maximumTriangles; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationSurfaceSetup maximumTriangles(long value) {
        maximumTriangles = value;
        return this;
    }

    /** Sets maximumEdges; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationSurfaceSetup maximumEdges(long value) {
        maximumEdges = value;
        return this;
    }

    SurfaceNavigationConfig snapshot() {
        return new SurfaceNavigationConfig(
                maximumProjectionDistance,
                edgeWeldTolerance,
                maximumNormalAngleDegrees,
                normalChangeCost,
                maximumTriangles,
                maximumEdges);
    }
}

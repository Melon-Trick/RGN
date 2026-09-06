package fr.vriege.beyondthestar.navigation.trajectory;

import fr.vriege.beyondthestar.internal.NavigationDefaults;
import java.util.Objects;

/**
 * Native policy for certifying and following an Engine's active Ground segment.
 * No fitting or corridor inference is performed in Java.
 *
 * @param fitting curve policy; its radius is EXTRA clearance beyond the agent dimensions baked into Ground
 * @param maximumSteeringRefinements maximum look-ahead reductions when the direct steering chord is unsafe
 * @param maximumSurfaceDeviation extra vertical allowance beyond the recorded raster resolution, in world units
 * @param maximumCorridorTriangles maximum detailed corridor triangles accepted for certification;
 *     also bounds cross-snapshot pair checks to three times this value
 */
public record MotionPlanConfig(
        TrajectoryConfig fitting,
        long maximumSteeringRefinements,
        float maximumSurfaceDeviation,
        long maximumCorridorTriangles) {
    /** Validates the native policy and requires a non-null fitting configuration. */
    public MotionPlanConfig {
        Objects.requireNonNull(fitting, "fitting");
        if (maximumSteeringRefinements <= 0
                || maximumCorridorTriangles <= 0
                || !Float.isFinite(maximumSurfaceDeviation)
                || maximumSurfaceDeviation < 0.0F) {
            throw new IllegalArgumentException("invalid motion-plan limits");
        }
    }

    /**
     * Returns the schema-generated native policy.
     * @return canonical motion-plan defaults
     */
    public static MotionPlanConfig defaults() {
        return new MotionPlanConfig(
                TrajectoryConfig.defaults(),
                NavigationDefaults.Trajectory.Ground.MAXIMUM_STEERING_REFINEMENTS,
                NavigationDefaults.Trajectory.Ground.MAXIMUM_SURFACE_DEVIATION,
                NavigationDefaults.Trajectory.Ground.MAXIMUM_CORRIDOR_TRIANGLES);
    }

    /**
     * Replaces curve-fitting policy, preserving all other limits.
     * @param value native fitting policy
     * @return modified immutable configuration
     */
    public MotionPlanConfig withFitting(TrajectoryConfig value) {
        return new MotionPlanConfig(
                value, maximumSteeringRefinements, maximumSurfaceDeviation, maximumCorridorTriangles);
    }

    /**
     * Replaces the steering-refinement budget.
     * @param value positive maximum number of look-ahead reductions
     * @return modified immutable configuration
     */
    public MotionPlanConfig withMaximumSteeringRefinements(long value) {
        return new MotionPlanConfig(fitting, value, maximumSurfaceDeviation, maximumCorridorTriangles);
    }

    /**
     * Replaces the additional vertical surface allowance.
     * @param value finite nonnegative allowance in world units
     * @return modified immutable configuration
     */
    public MotionPlanConfig withMaximumSurfaceDeviation(float value) {
        return new MotionPlanConfig(fitting, maximumSteeringRefinements, value, maximumCorridorTriangles);
    }

    /**
     * Replaces the corridor certification budget; exceeding it retains an explicit discrete fallback.
     * @param value positive maximum number of detailed triangles
     * @return modified immutable configuration
     */
    public MotionPlanConfig withMaximumCorridorTriangles(long value) {
        return new MotionPlanConfig(fitting, maximumSteeringRefinements, maximumSurfaceDeviation, value);
    }
}

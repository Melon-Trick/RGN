package fr.vriege.beyondthestar.navigation.trajectory;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;

/**
 * Controls conversion of a discrete path into a continuous, collision-validated trajectory.
 *
 * @param agentRadius clearance radius used while validating curve samples
 * @param tangentScale scales fitted endpoint/control tangents
 * @param maximumChordLength longest allowed distance between validation samples
 * @param maximumCurveDeviation greatest accepted curve-to-chord deviation before subdivision
 * @param maximumSamples hard sample-count allocation/work budget
 * @param maximumRepairIterations maximum attempts to repair a clearance-violating curve
 */
public record TrajectoryConfig(
        float agentRadius,
        float tangentScale,
        float maximumChordLength,
        float maximumCurveDeviation,
        long maximumSamples,
        long maximumRepairIterations) {
    /**
     * Validates curve resolution, sample and repair budgets.
     *
     * @throws IllegalArgumentException if a required limit is nonpositive or another is negative
     */
    public TrajectoryConfig {
        if (!Float.isFinite(agentRadius)
                || !Float.isFinite(tangentScale)
                || !Float.isFinite(maximumChordLength)
                || !Float.isFinite(maximumCurveDeviation)
                || agentRadius < 0.0F
                || tangentScale < 0.0F
                || tangentScale > 2.0F
                || maximumChordLength <= 0.0F
                || maximumCurveDeviation <= 0.0F
                || maximumSamples < 2
                || maximumRepairIterations <= 0) {
            throw new IllegalArgumentException("invalid trajectory limits");
        }
    }

    /**
     * Returns balanced fitting defaults suitable for an initial integration.
     *
     * @return zero-radius, unit tangent scale, 0.5 chord, 0.025 deviation, 65,536 sample and 12
     *     repair-iteration limits
     */
    public static TrajectoryConfig defaults() {
        return new TrajectoryConfig(
                NavigationDefaults.Trajectory.Fitting.AGENT_RADIUS,
                NavigationDefaults.Trajectory.Fitting.TANGENT_SCALE,
                NavigationDefaults.Trajectory.Fitting.MAXIMUM_CHORD_LENGTH,
                NavigationDefaults.Trajectory.Fitting.MAXIMUM_CURVE_DEVIATION,
                NavigationDefaults.Trajectory.Fitting.MAXIMUM_SAMPLES,
                NavigationDefaults.Trajectory.Fitting.MAXIMUM_REPAIR_ITERATIONS);
    }
}

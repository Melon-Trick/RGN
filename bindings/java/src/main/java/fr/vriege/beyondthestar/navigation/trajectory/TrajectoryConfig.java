package fr.vriege.beyondthestar.navigation.trajectory;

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
                || maximumChordLength <= 0.0F
                || maximumCurveDeviation < 0.0F
                || maximumSamples <= 0
                || maximumRepairIterations < 0) {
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
        return new TrajectoryConfig(0.0F, 1.0F, 0.5F, 0.025F, 65_536L, 12L);
    }
}

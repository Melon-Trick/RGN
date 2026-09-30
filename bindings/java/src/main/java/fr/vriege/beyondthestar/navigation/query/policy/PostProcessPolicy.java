package fr.vriege.beyondthestar.navigation.query.policy;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;

/**
 * Constraint-preserving path shortcut and corridor extraction policy.
 *
 * @param shortcutPath whether line-of-sight shortcutting is enabled
 * @param costTolerance accepted relative cost increase during shortcutting
 * @param corridorSampleSpacing spacing of optional corridor samples
 * @param maximumCorridorCells selected-cell budget; zero preserves legacy extraction
 */
public record PostProcessPolicy(
        boolean shortcutPath, float costTolerance, float corridorSampleSpacing, long maximumCorridorCells) {
    /**
     * Keeps legacy corridor extraction when no budget is requested.
     * @param shortcutPath whether shortcutting is enabled
     * @param costTolerance accepted relative cost increase
     * @param corridorSampleSpacing spacing of optional corridor samples
     */
    public PostProcessPolicy(boolean shortcutPath, float costTolerance, float corridorSampleSpacing) {
        this(shortcutPath, costTolerance, corridorSampleSpacing, 0);
    }
    /** Validates finite, nonnegative post-processing limits. */
    public PostProcessPolicy {
        if (!Float.isFinite(costTolerance)
                || costTolerance < 0.0F
                || !Float.isFinite(corridorSampleSpacing)
                || corridorSampleSpacing < 0.0F
                || maximumCorridorCells < 0) {
            throw new IllegalArgumentException("invalid path post-processing policy");
        }
    }

    /**
     * Requests owned surface or volume cells with a hard count limit.
     * @param maximumCells nonnegative cell budget; zero preserves legacy extraction
     * @return updated immutable policy
     */
    public PostProcessPolicy withMaximumCorridorCells(long maximumCells) {
        return new PostProcessPolicy(shortcutPath, costTolerance, corridorSampleSpacing, maximumCells);
    }

    /**
     * Creates the balanced post-processing policy.
     *
     * @return the generated balanced post-processing policy
     */
    public static PostProcessPolicy defaults() {
        return new PostProcessPolicy(
                NavigationDefaults.Pathfinding.PostProcess.SHORTCUT_PATH,
                NavigationDefaults.Pathfinding.PostProcess.COST_TOLERANCE,
                NavigationDefaults.Pathfinding.PostProcess.CORRIDOR_SAMPLE_SPACING,
                NavigationDefaults.Pathfinding.PostProcess.MAXIMUM_CORRIDOR_CELLS);
    }
}

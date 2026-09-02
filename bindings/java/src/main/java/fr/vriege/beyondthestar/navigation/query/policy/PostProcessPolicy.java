package fr.vriege.beyondthestar.navigation.query.policy;

import fr.vriege.beyondthestar.internal.NavigationDefaults;

/**
 * Constraint-preserving path shortcut and corridor extraction policy.
 *
 * @param shortcutPath whether line-of-sight shortcutting is enabled
 * @param costTolerance accepted relative cost increase during shortcutting
 * @param corridorSampleSpacing spacing of optional corridor samples
 */
public record PostProcessPolicy(boolean shortcutPath, float costTolerance, float corridorSampleSpacing) {
    /** Validates finite, nonnegative post-processing limits. */
    public PostProcessPolicy {
        if (!Float.isFinite(costTolerance)
                || costTolerance < 0.0F
                || !Float.isFinite(corridorSampleSpacing)
                || corridorSampleSpacing < 0.0F) {
            throw new IllegalArgumentException("invalid path post-processing policy");
        }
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
                NavigationDefaults.Pathfinding.PostProcess.CORRIDOR_SAMPLE_SPACING);
    }
}

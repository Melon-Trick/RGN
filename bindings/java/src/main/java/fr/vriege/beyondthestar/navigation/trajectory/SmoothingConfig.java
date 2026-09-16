package fr.vriege.beyondthestar.navigation.trajectory;

import fr.vriege.beyondthestar.internal.NavigationDefaults;
import java.util.Objects;

/** Soft geometric preferences; physical clearance remains mandatory.
 * @param mode fitting mode
 * @param maximumKnotOffset maximum optimizer displacement from each retained source knot
 * @param preferredClearance desired extra clearance, not a hard passage exclusion
 * @param curvatureWeight weight of turning energy
 * @param clearanceWeight weight of clearance deficit
 * @param iterations bounded optimization sweeps, from 1 to 64
 */
public record SmoothingConfig(
        SmoothingMode mode,
        float maximumKnotOffset,
        float preferredClearance,
        float curvatureWeight,
        float clearanceWeight,
        int iterations) {
    /** Validates all preferences before they cross the ABI. */
    public SmoothingConfig {
        Objects.requireNonNull(mode, "mode");
        if (!Float.isFinite(maximumKnotOffset)
                || maximumKnotOffset <= 0
                || !Float.isFinite(preferredClearance)
                || preferredClearance < 0
                || !Float.isFinite(curvatureWeight)
                || curvatureWeight < 0
                || !Float.isFinite(clearanceWeight)
                || clearanceWeight < 0
                || iterations < 1
                || iterations > 64) throw new IllegalArgumentException("invalid smoothing preferences");
    }
    /** Returns the shared default policy.
     * @return rounded fitting with optional comfort defaults */
    public static SmoothingConfig defaults() {
        return new SmoothingConfig(
                SmoothingMode.fromNative(NavigationDefaults.Trajectory.Smoothing.MODE),
                NavigationDefaults.Trajectory.Smoothing.MAXIMUM_KNOT_OFFSET,
                NavigationDefaults.Trajectory.Smoothing.PREFERRED_CLEARANCE,
                NavigationDefaults.Trajectory.Smoothing.CURVATURE_WEIGHT,
                NavigationDefaults.Trajectory.Smoothing.CLEARANCE_WEIGHT,
                Math.toIntExact(NavigationDefaults.Trajectory.Smoothing.ITERATIONS));
    }
}

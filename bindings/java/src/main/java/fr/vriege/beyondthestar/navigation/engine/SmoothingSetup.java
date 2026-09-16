package fr.vriege.beyondthestar.navigation.engine;

import fr.vriege.beyondthestar.navigation.trajectory.SmoothingConfig;
import fr.vriege.beyondthestar.navigation.trajectory.SmoothingMode;

/** Callback-local smoothing preferences, validated by the owning agent call. */
public final class SmoothingSetup {
    private SmoothingMode mode;
    private float maximumKnotOffset;
    private float preferredClearance;
    private float curvatureWeight;
    private float clearanceWeight;
    private int iterations;

    SmoothingSetup(SmoothingConfig value) {
        mode = value.mode();
        maximumKnotOffset = value.maximumKnotOffset();
        preferredClearance = value.preferredClearance();
        curvatureWeight = value.curvatureWeight();
        clearanceWeight = value.clearanceWeight();
        iterations = value.iterations();
    }
    /** Sets mode.
     * @param value preference
     * @return this configuration
     */
    public SmoothingSetup mode(SmoothingMode value) {
        mode = value;
        return this;
    }
    /** Sets maximumKnotOffset.
     * @param value preference
     * @return this configuration
     */
    public SmoothingSetup maximumKnotOffset(float value) {
        maximumKnotOffset = value;
        return this;
    }
    /** Sets preferredClearance.
     * @param value preference
     * @return this configuration
     */
    public SmoothingSetup preferredClearance(float value) {
        preferredClearance = value;
        return this;
    }
    /** Sets curvatureWeight.
     * @param value preference
     * @return this configuration
     */
    public SmoothingSetup curvatureWeight(float value) {
        curvatureWeight = value;
        return this;
    }
    /** Sets clearanceWeight.
     * @param value preference
     * @return this configuration
     */
    public SmoothingSetup clearanceWeight(float value) {
        clearanceWeight = value;
        return this;
    }
    /** Sets iterations.
     * @param value preference
     * @return this configuration
     */
    public SmoothingSetup iterations(int value) {
        iterations = value;
        return this;
    }

    SmoothingConfig snapshot() {
        return new SmoothingConfig(
                mode, maximumKnotOffset, preferredClearance, curvatureWeight, clearanceWeight, iterations);
    }
}

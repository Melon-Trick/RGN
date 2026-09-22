package fr.vriege.beyondthestar.navigation.engine;

import fr.vriege.beyondthestar.navigation.trajectory.SmoothingConfig;
import fr.vriege.beyondthestar.navigation.trajectory.SmoothingCurve;
import fr.vriege.beyondthestar.navigation.trajectory.SmoothingMode;
import fr.vriege.beyondthestar.navigation.trajectory.SmoothingOptimizer;
import fr.vriege.beyondthestar.navigation.trajectory.SmoothingStrategy;

/** Callback-local smoothing preferences, validated by the owning agent call. */
public final class SmoothingSetup {
    private SmoothingMode mode;
    private float maximumKnotOffset;
    private float preferredClearance;
    private float curvatureWeight;
    private float clearanceWeight;
    private int iterations;
    private SmoothingStrategy strategy;

    SmoothingSetup(SmoothingConfig value) {
        mode = value.mode();
        maximumKnotOffset = value.maximumKnotOffset();
        preferredClearance = value.preferredClearance();
        curvatureWeight = value.curvatureWeight();
        clearanceWeight = value.clearanceWeight();
        iterations = value.iterations();
        strategy = value.strategy();
    }
    /** Sets mode.
     * @param value preference
     * @return this configuration
     */
    public SmoothingSetup mode(SmoothingMode value) {
        mode = value;
        return this;
    }
    /** Selects the curve while retaining its optimizer.
     * @param value curve algorithm
     * @return this configuration
     */
    public SmoothingSetup curve(SmoothingCurve value) {
        mode = SmoothingMode.compose(value, mode.optimizer());
        return this;
    }
    /** Selects knot optimization while retaining the curve.
     * @param value optimization algorithm
     * @return this configuration
     */
    public SmoothingSetup optimizer(SmoothingOptimizer value) {
        mode = SmoothingMode.compose(mode.curve(), value);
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

    /** Sets the optional host optimizer; the native fitter still certifies the curve.
     * @param value strategy, or null to restore built-in optimization
     * @return this configuration
     */
    public SmoothingSetup strategy(SmoothingStrategy value) {
        strategy = value;
        return this;
    }

    SmoothingConfig snapshot() {
        return new SmoothingConfig(
                mode, maximumKnotOffset, preferredClearance, curvatureWeight, clearanceWeight, iterations, strategy);
    }
}

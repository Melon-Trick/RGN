package fr.vriege.beyondthestar.navigation.trajectory;

/** Native motion policy; action boundaries are never smoothed across. */
public enum SmoothingMode {
    /** Preserve straight segments. */
    LINEAR(0, SmoothingCurve.POLYLINE, SmoothingOptimizer.NONE),
    /** Uniform cubic Hermite fitting. */
    CUBIC_HERMITE(1, SmoothingCurve.CUBIC_HERMITE, SmoothingOptimizer.NONE),
    /** Directional search followed by Hermite fitting. */
    COORDINATE_SEARCH_HERMITE(2, SmoothingCurve.CUBIC_HERMITE, SmoothingOptimizer.COORDINATE_SEARCH),
    /** Centripetal Catmull-Rom fitting. */
    CENTRIPETAL_CATMULL_ROM(3, SmoothingCurve.CENTRIPETAL_CATMULL_ROM, SmoothingOptimizer.NONE),
    /** Gradient descent followed by Hermite fitting. */
    GRADIENT_DESCENT_HERMITE(4, SmoothingCurve.CUBIC_HERMITE, SmoothingOptimizer.GRADIENT_DESCENT),
    /** Gradient descent followed by centripetal Catmull-Rom fitting. */
    GRADIENT_DESCENT_CATMULL_ROM(5, SmoothingCurve.CENTRIPETAL_CATMULL_ROM, SmoothingOptimizer.GRADIENT_DESCENT),
    /** Directional search followed by centripetal Catmull-Rom fitting. */
    COORDINATE_SEARCH_CATMULL_ROM(6, SmoothingCurve.CENTRIPETAL_CATMULL_ROM, SmoothingOptimizer.COORDINATE_SEARCH),
    /** Directional search with straight spans. */
    COORDINATE_SEARCH_POLYLINE(7, SmoothingCurve.POLYLINE, SmoothingOptimizer.COORDINATE_SEARCH),
    /** Gradient descent with straight spans. */
    GRADIENT_DESCENT_POLYLINE(8, SmoothingCurve.POLYLINE, SmoothingOptimizer.GRADIENT_DESCENT),
    /** Natural cubic interpolation. */
    NATURAL_CUBIC_SPLINE(9, SmoothingCurve.NATURAL_CUBIC_SPLINE, SmoothingOptimizer.NONE),
    /** Directional search followed by natural cubic interpolation. */
    COORDINATE_SEARCH_NATURAL_SPLINE(10, SmoothingCurve.NATURAL_CUBIC_SPLINE, SmoothingOptimizer.COORDINATE_SEARCH),
    /** Gradient descent followed by natural cubic interpolation. */
    GRADIENT_DESCENT_NATURAL_SPLINE(11, SmoothingCurve.NATURAL_CUBIC_SPLINE, SmoothingOptimizer.GRADIENT_DESCENT);

    /** Compatibility alias for the former name. */
    public static final SmoothingMode ROUNDED = CUBIC_HERMITE;
    /** Compatibility alias for the former name. */
    public static final SmoothingMode COMFORT = COORDINATE_SEARCH_HERMITE;

    private final SmoothingCurve curve;
    private final SmoothingOptimizer optimizer;
    /** Returns the geometric curve algorithm.
     * @return curve algorithm */
    public SmoothingCurve curve() {
        return curve;
    }
    /** Returns the knot optimization algorithm.
     * @return optimizer */
    public SmoothingOptimizer optimizer() {
        return optimizer;
    }
    /** Composes independent stages into a stable ABI identifier.
     * @param curve curve algorithm
     * @param optimizer knot optimizer
     * @return pipeline identifier
     */
    public static SmoothingMode compose(SmoothingCurve curve, SmoothingOptimizer optimizer) {
        for (var mode : values()) if (mode.curve == curve && mode.optimizer == optimizer) return mode;
        throw new IllegalArgumentException("invalid smoothing pipeline");
    }

    private final int nativeValue;

    SmoothingMode(int nativeValue, SmoothingCurve curve, SmoothingOptimizer optimizer) {
        this.curve = curve;
        this.optimizer = optimizer;
        this.nativeValue = nativeValue;
    }
    /** Returns the stable C identifier independently of declaration order.
     * @return native smoothing identifier
     */
    public int nativeValue() {
        return nativeValue;
    }
    /** Decodes a native or persisted mode.
     * @param value stable identifier
     * @return known smoothing mode
     */
    public static SmoothingMode fromNative(int value) {
        for (var mode : values()) if (mode.nativeValue == value) return mode;
        throw new IllegalArgumentException("unknown smoothing mode: " + value);
    }
}

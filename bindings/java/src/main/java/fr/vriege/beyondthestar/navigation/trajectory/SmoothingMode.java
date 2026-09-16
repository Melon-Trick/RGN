package fr.vriege.beyondthestar.navigation.trajectory;

/** Native motion policy; action boundaries are never smoothed across. */
public enum SmoothingMode {
    /** Preserve straight segments and their corners. */
    LINEAR(0),
    /** Collision-certified cubic fitting. */
    ROUNDED(1),
    /** Bounded knot optimization for clearance and gradual turns before cubic fitting. */
    COMFORT(2);

    private final int nativeValue;

    SmoothingMode(int nativeValue) {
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

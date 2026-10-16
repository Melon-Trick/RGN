package fr.vriege.rgn.navigation.coordination.arrival;

/** Native geometric proposal family; routing and execution remain with the caller. */
public enum ArrivalLayoutAlgorithm {
    /** Geometry-ordered tangent grid using user body bounds and waypoint precision. */
    TANGENT_GRID(0);

    private final int nativeValue;

    ArrivalLayoutAlgorithm(int nativeValue) {
        this.nativeValue = nativeValue;
    }

    /**
     * Identifies this algorithm at the native boundary.
     * @return stable native algorithm identity
     */
    public int nativeValue() {
        return nativeValue;
    }
}

package fr.vriege.rgn.navigation.coordination.arrival;

/** Native complete-cohort preparation family; neither choice certifies motion or arrival. */
public enum ArrivalPlacementAlgorithm {
    /** Preserves the geometry-ordered individual grid proposals. */
    TANGENT_GRID(0),
    /** Regular perimeter and minimum sum of squared approach distances within common-goal groups. */
    MINIMUM_COST_PERIMETER(1);
    private final int nativeValue;

    ArrivalPlacementAlgorithm(int value) {
        nativeValue = value;
    }
    /** Stable native strategy identity.
     * @return native identity */
    public int nativeValue() {
        return nativeValue;
    }
}
